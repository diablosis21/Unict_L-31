#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <assert.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>

#define QUEUE_CAPACITY 5

typedef struct
{
    uint8_t *square;
    unsigned int magic_sum;
    bool is_poison;

}queue_item_t;

typedef struct 
{
    queue_item_t items[QUEUE_CAPACITY];

    unsigned int head;
    unsigned int tail;
    unsigned int count;

    pthread_mutex_t mutex;
    pthread_cond_t not_empty;
    pthread_cond_t not_full;

}safe_queue_t;

typedef struct 
{
    uint8_t *square;
    unsigned int magic_sum;

}record_t;

typedef struct 
{
    safe_queue_t queue;
    record_t rec;

    bool has_item;
    bool done;

    pthread_mutex_t rec_mutex;
    pthread_cond_t rec_ready;
    pthread_cond_t rec_free;

    unsigned int M;
    unsigned int N;

    unsigned int active_readers;
    pthread_mutex_t readers_mutex;


}shared_context_t;

typedef struct
{
    unsigned int id;
    const char *filename;
    shared_context_t *shared;

}reader_arg_t;

void exit_with_sys_err(const char *s)
{
    perror(s);
    exit(EXIT_FAILURE);
}

void exit_with_err(const char *s, int e)
{
    fprintf(stderr, "%s: %s\n", s ,strerror(e));
    exit(EXIT_FAILURE);
}

void queue_init(safe_queue_t *q)
{
    assert(q != NULL);
    int err;

    q->head = 0;
    q->tail = 0;
    q->count = 0;

    if((err = pthread_mutex_init(&q->mutex, NULL)))
        exit_with_err("mutex_init mutex", err);

    if((err = pthread_cond_init(&q->not_empty, NULL)))
        exit_with_err("cond_init not_empty", err);

    if((err = pthread_cond_init(&q->not_full, NULL)))
        exit_with_err("cond_init not_full", err);

}

void queue_destroy(safe_queue_t *q)
{
    assert(q != NULL);
    int err;

    if((err = pthread_mutex_destroy(&q->mutex)))
        exit_with_err("mutex_destroy mutex", err);

    if((err = pthread_cond_destroy(&q->not_empty)))
        exit_with_err("cond_destroy not_empty", err);

    if((err = pthread_cond_destroy(&q->not_full)))
        exit_with_err("cond_destroy not_full", err);
}

void queue_push(safe_queue_t *q, queue_item_t item)
{
    assert(q != NULL);
    int err;

    if((err = pthread_mutex_lock(&q->mutex)))
        exit_with_err("mutex_lock mutex",err);

    while(q->count == QUEUE_CAPACITY)
    {
        if((err = pthread_cond_wait(&q->not_full,&q->mutex)))
            exit_with_err("cond_wait not_full", err);

    }

    q->items[q->tail] = item;
    q->tail = (q->tail + 1) % QUEUE_CAPACITY;
    q->count++;

    if((err = pthread_cond_signal(&q->not_empty)))
        exit_with_err("cond_signal not_empty", err);

    if((err = pthread_mutex_unlock(&q->mutex)))
        exit_with_err("mutex_unlock mutex",err);

}


void queue_pop(safe_queue_t *q, queue_item_t *item)
{
    assert(q != NULL);
    int err;

    if((err = pthread_mutex_lock(&q->mutex)))
        exit_with_err("mutex_lock mutex",err);

    while(q->count == 0)
    {
        if((err = pthread_cond_wait(&q->not_empty,&q->mutex)))
            exit_with_err("cond_wait not_empty", err);
    }

    *item = q->items[q->head];
    q->head = (q->head + 1) % QUEUE_CAPACITY;
    q->count--;

    if((err = pthread_cond_signal(&q->not_full)))
        exit_with_err("cond_signal not_full", err);


    if((err = pthread_mutex_unlock(&q->mutex)))
        exit_with_err("mutex_unlock mutex",err);
}

void *reader_thread(void *arg)
{
    assert(arg != NULL);
    reader_arg_t *r_arg = (reader_arg_t *) arg;
    shared_context_t *shared = r_arg->shared;
    unsigned int r_id = r_arg->id;
    const char * r_filename = r_arg->filename;

    
    printf("[READER-%u] file '%s'\n", r_id, r_filename);

    int fd = open(r_filename, O_RDONLY);

    if(fd == -1)
        exit_with_sys_err("Errore apertura file con open");

    struct stat sb;

    if(fstat(fd,&sb) == -1)
        exit_with_sys_err("Errore recupero metadati con fstat");


    size_t square_bytes = shared->M * shared->M;

    if(sb.st_size <=0 || sb.st_size % square_bytes !=0)
    {
        printf("File vuoto o troncato, impossibile usare mmap.\n");
        close(fd);
        exit(EXIT_FAILURE);
    }

    const uint8_t *map = mmap(NULL,sb.st_size,PROT_READ,MAP_PRIVATE,fd,0);
    if(map == MAP_FAILED)
        exit_with_sys_err("mmap");
    
    close(fd);

    size_t num_squares = sb.st_size / square_bytes;

    for(size_t s=0; s<num_squares; s++)
    {
        const uint8_t *curr = map + s * square_bytes;

        uint8_t *sq = malloc(square_bytes);
        if(sq == NULL)
            exit_with_sys_err("malloc");

        memcpy(sq, curr, square_bytes);
        printf("[READER-%u] quadrato candidato n.%zu:\n", r_id, s + 1);

        for(unsigned int r=0; r<shared->M; r++)
        {
            printf("( ");
            for(unsigned int c=0; c<shared->M; c++)
            {
                printf("%3u%s" , sq[r * shared->M + c], c < shared->M - 1 ? ", " : "");
  
            }
            
            printf(" )\n");
        }

        queue_item_t item =
        {
            .square = sq,
            .magic_sum = 0,
            .is_poison = false
        };

        queue_push(&shared->queue,item);

    }

    if(munmap((void*) map, sb.st_size) == -1)
        exit_with_sys_err("munmap");

    printf("[READER-%u] terminazione con %zu quadrati letti\n", r_id, num_squares);

    int err;
    if((err = pthread_mutex_lock(&shared->readers_mutex)))
        exit_with_err("pthread_mutex_lock readers_mutex", err);


    shared->active_readers--;
    bool is_last = (shared->active_readers == 0);

    if((err = pthread_mutex_unlock(&shared->readers_mutex)))
        exit_with_err("pthread_mutex_unlock readers_mutex", err);


    if(is_last)
    {
        queue_item_t poison =
        {
            .square = NULL,
            .magic_sum = 0,
            .is_poison = true
        };

        queue_push(&shared->queue, poison);
    }
    
    return NULL;
}

void *verifier_thread(void *arg)
{
    assert(arg != NULL);
    shared_context_t *shared = (shared_context_t *) arg;

    queue_item_t item;
    int err;

    while(true)
    {
       
        queue_pop(&shared->queue,&item);

        if(item.is_poison)
            break;

        printf("[VERIF] verifico quadrato: \n");
        for(unsigned int r=0; r<shared->M; r++)
        {
            printf("( ");
            for(unsigned int c=0; c<shared->M; c++)
            {
                printf("%3u%s" , item.square[r * shared->M + c], c < shared->M - 1 ? ", " : "");
            }
            printf(" )\n");
        }

        
        unsigned int target_sum = 0;

        bool is_semi_magic = true;

        for(unsigned int r=0; r<shared->M; r++)
        {
            unsigned int row_sum = 0;
            unsigned int col_sum = 0; 

            for(unsigned int c=0; c<shared->M; c++)
            {
                row_sum +=  item.square[r * shared->M + c];
    
                col_sum += item.square[c * shared->M + r];
            }

            if(r==0)
                target_sum = row_sum;

            if(target_sum != row_sum || target_sum !=col_sum)
            {
                is_semi_magic = false;
                break;
            }
        }

        if(!is_semi_magic)
        {
            free(item.square);
            continue;
        }
        
        item.magic_sum = target_sum;
        printf("[VERIF] trovato quadrato semi-magico!\n");
        
        if((err = pthread_mutex_lock(&shared->rec_mutex)))
        exit_with_err("mutex_lock rec_mutex",err);

        while(shared->has_item)
        {
            if((err = pthread_cond_wait(&shared->rec_free, &shared->rec_mutex)))
                exit_with_err("cond_wait rec_free",err);
        }

        shared->rec.square = item.square;
        shared->rec.magic_sum = item.magic_sum;
        shared->has_item = true;
           

        if((err = pthread_cond_signal(&shared->rec_ready)))
            exit_with_err("cond_signal rec_ready",err);

        if((err = pthread_mutex_unlock(&shared->rec_mutex)))
            exit_with_err("mutex_unlock rec_mutex",err);
        
    }

    if((err = pthread_mutex_lock(&shared->rec_mutex)))
        exit_with_err("mutex_lock", err);

    while(shared->has_item)
    {
        if((err = pthread_cond_wait(&shared->rec_free, &shared->rec_mutex)))
            exit_with_err("cond_wait rec_free",err);
    }

    shared->done = true;

    if((err = pthread_cond_signal(&shared->rec_ready)))
        exit_with_err("cond_signal rec_ready",err);


    if((err = pthread_mutex_unlock(&shared->rec_mutex)))
        exit_with_err("mutex_unlock rec_mutex",err);


    return NULL;
}


int main(int argc, char *argv[])
{
    if(argc < 3)
    {
        fprintf(stderr,"Errore: riga richiesta %s <M-square-size> <bin-file-1> ...  <bin-file-N>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    unsigned int M = atoi(argv[1]);
    if(M<3 || M>16)
    {
        fprintf(stderr,"Errore: M deve essere compreso nell intervallo 3≤ M ≤16\n");
        exit(EXIT_FAILURE);
    }

    unsigned int N = argc -2;
    

    int err;
    unsigned int count = 0;

    shared_context_t shared;
    memset(&shared, 0, sizeof(shared));

    record_t rec;
    memset(&rec, 0, sizeof(rec));
    
    shared.M = M;
    shared.N = N;
    shared.active_readers = N;
    shared.has_item = false;
    shared.done = false;

    queue_init(&shared.queue);

    if((err = pthread_mutex_init(&shared.rec_mutex,NULL)))
        exit_with_err("mutex_init rec_mutex",err);

    if((err = pthread_mutex_init(&shared.readers_mutex,NULL)))
        exit_with_err("mutex_init readers_mutex",err);

    if((err = pthread_cond_init(&shared.rec_ready,NULL)))
        exit_with_err("cond_init rec_ready",err);

    if((err = pthread_cond_init(&shared.rec_free,NULL)))
        exit_with_err("cond_init rec_free",err);

    
   pthread_t reader[N];
   reader_arg_t reader_arg[N];
   
   for(unsigned int i=0; i<N; i++)
   {
        reader_arg[i].id = i + 1;
        reader_arg[i].filename = argv[i + 2];
        reader_arg[i].shared = &shared;

        if((err = pthread_create(&reader[i],NULL,reader_thread,&reader_arg[i])))
            exit_with_err("pthread_create reader",err);
   }
   
   pthread_t verifier;

   if((err = pthread_create(&verifier,NULL,verifier_thread,&shared)))
        exit_with_err("pthread_create verifier",err);
        
        
    while(true)
    {
        if((err = pthread_mutex_lock(&shared.rec_mutex)))
            exit_with_err("mutex_lock", err);

        while(!shared.has_item && !shared.done)
        {
            if((err = pthread_cond_wait(&shared.rec_ready, &shared.rec_mutex)))
                exit_with_err("cond wait shared.rec_ready",err);
        }

        if(!shared.has_item && shared.done)
        {
            if((err = pthread_mutex_unlock(&shared.rec_mutex)))
                exit_with_err("mutex_unlock", err);
            break;
        }
        else
        {
            rec.square = shared.rec.square;
            rec.magic_sum = shared.rec.magic_sum;
            shared.has_item = false;
            count++;

            if((err = pthread_cond_signal(&shared.rec_free)))
                exit_with_err("cond signal shared.rec_free",err);
        }

        if((err = pthread_mutex_unlock(&shared.rec_mutex)))
                exit_with_err("mutex_unlock", err);

        printf("[MAIN] quadrato semi-magico trovato:\n");

        for(unsigned int r=0; r<M; r++)
        {
            printf("( ");
            for(unsigned int c=0; c<M; c++)
            {
                printf("%3u%s", rec.square[r * M + c], c<M-1 ? ", " : "");
            }
            printf(")\n");
        }
        printf("totale semi-magico %u\n", rec.magic_sum);

        free(rec.square);
    }

    for(unsigned int i=0; i<N; i++)
    {
        if((err = pthread_join(reader[i],NULL)))
            exit_with_err("pthread_join reader",err);
    }

   if((err = pthread_join(verifier,NULL)))
        exit_with_err("pthread_join verifier",err);

    printf("[MAIN] terminazione con %u quadrati semi-magici trovati \n",count);


    queue_destroy(&shared.queue);

    if((err = pthread_mutex_destroy(&shared.rec_mutex)))
        exit_with_err("mutex_destroy rec_mutex", err);

    if((err = pthread_cond_destroy(&shared.rec_free)))
        exit_with_err("cond_destroy rec_free", err);

    if((err = pthread_cond_destroy(&shared.rec_ready)))
        exit_with_err("cond_destroy rec_ready", err);

     if((err = pthread_mutex_destroy(&shared.readers_mutex)))
        exit_with_err("mutex_destroy readers_mutex", err);

    return 0;
}