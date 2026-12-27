#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <assert.h>

#define MAX_CAPACITY 10

typedef struct
{
    uint8_t record[15];
    uint8_t cheksum;
    unsigned int record_num;
    unsigned int file_id;
}queue_item_t;

typedef struct
{
    uint32_t dichiarati;
    uint32_t integri;
    uint32_t corrotti;

}file_stat_t;

typedef struct
{
    queue_item_t item[MAX_CAPACITY];

    unsigned int head;
    unsigned int tail;
    unsigned int count;

    pthread_mutex_t mutex;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;

    bool done;

}safe_queue_t;


typedef struct
{
    safe_queue_t queue;
    file_stat_t *stats;

    unsigned int N;
    unsigned int M;

    char **filename;
    pthread_mutex_t stats_mutex;

}shared_context_t;

typedef struct
{
    unsigned int id;
    shared_context_t *shared;

}reader_arg_t;

typedef struct
{
    unsigned int id;
    shared_context_t *shared;

}verifier_arg_t;

void exit_with_sys_err(const char *s)
{
    perror(s);
    exit(EXIT_FAILURE);
}

void exit_with_err(const char *s, int e)
{
    fprintf(stderr, "%s: %s", s, strerror(e));
    exit(EXIT_FAILURE);
}

void queue_init(safe_queue_t *q)
{
    assert(q!= NULL);
    int err;

    q->head = 0;
    q->tail = 0;
    q->count = 0;
    q->done = false;

    if((err = pthread_mutex_init(&q->mutex, NULL)))
        exit_with_err("mutex_init q->mutex", err);

    if((err = pthread_cond_init(&q->not_empty, NULL)))
        exit_with_err("cond_init q->not_empty", err);

    if((err = pthread_cond_init(&q->not_full, NULL)))
        exit_with_err("cond_init q->not_full", err);

}

void queue_destroy(safe_queue_t *q)
{
    assert(q!= NULL);
    int err;

    if((err = pthread_mutex_destroy(&q->mutex)))
        exit_with_err("mutex_destroy q->mutex", err);

    if((err = pthread_cond_destroy(&q->not_empty)))
        exit_with_err("cond_destroy q->not_empty", err);

    if((err = pthread_cond_destroy(&q->not_full)))
        exit_with_err("cond_destroy q->not_full", err);

}

void queue_push(safe_queue_t *q, queue_item_t item)
{
    assert(q != NULL);
    int err;

    if((err = pthread_mutex_lock(&q->mutex)))
        exit_with_err("mutex_lock q->mutex", err);

    while(q->count == MAX_CAPACITY)
    {
        if((err = pthread_cond_wait(&q->not_full, &q->mutex)))
            exit_with_err("cond_wait q->not_full", err);
    }

    q->item[q->tail] = item;
    q->tail = (q->tail + 1) % MAX_CAPACITY;
    q->count++;

    
    if((err = pthread_cond_signal(&q->not_empty)))
        exit_with_err("cond_siganal q->not_empty", err);
    
    
    if((err = pthread_mutex_unlock(&q->mutex)))
        exit_with_err("mutex_unlock q->mutex", err);
}

bool queue_pop(safe_queue_t *q, queue_item_t *item)
{
    assert(q != NULL);
    assert(item != NULL);
    
    int err;

    if((err = pthread_mutex_lock(&q->mutex)))
        exit_with_err("mutex_lock q->mutex", err);

    while(q->count == 0 && !q->done)
    {
        if((err = pthread_cond_wait(&q->not_empty, &q->mutex)))
            exit_with_err("cond_wait q->not_full", err);
    }

    if(q->count == 0 && q->done)
    {
        if ((err = pthread_mutex_unlock(&q->mutex)))
            exit_with_err("mutex_unlock q->mutex", err);

        return false;
    }
        

    *item = q->item[q->head];
    q->head = (q->head + 1) % MAX_CAPACITY;
    q->count --;


    if((err = pthread_cond_signal(&q->not_full)))
        exit_with_err("cond_signal q->not_full", err);
    

    if((err = pthread_mutex_unlock(&q->mutex)))
            exit_with_err("mutex_unlock q->mutex", err);

    return true;
}

void queue_done(safe_queue_t *q)
{
    assert(q != NULL);
    int err;

    if((err = pthread_mutex_lock(&q->mutex)))
        exit_with_err("mutex_lock q->mutex", err);

    q->done = true;

    if((err = pthread_cond_broadcast(&q->not_empty)))
        exit_with_err("cond_broadcast q->not_empty", err);

    if((err = pthread_mutex_unlock(&q->mutex)))
        exit_with_err("mutex_unlock q->mutex", err);
}

void *reader_thread(void *arg)
{
    assert(arg != NULL);
    reader_arg_t *r_arg = (reader_arg_t *) arg;
    shared_context_t *shared = r_arg->shared;
    unsigned int r_id = r_arg->id;
    unsigned int count = 0;

    int fd = open(shared->filename[r_id], O_RDONLY);
    
    if(fd == -1)
        exit_with_sys_err("open");

    uint32_t dichiarati;

    ssize_t bytes = read(fd, &dichiarati, sizeof(dichiarati));

    if (bytes < 0)
        exit_with_sys_err("read header");

    if(bytes != sizeof(dichiarati))
    {
        fprintf(stderr,"Header incompleto nel file %s\n", shared->filename[r_id]);
        exit(EXIT_FAILURE);
    }

    shared->stats[r_id].dichiarati = dichiarati;
    printf("[READER-%u] file '%s': %u record dichiarati integri\n",
           r_id + 1, shared->filename[r_id], dichiarati);

    uint8_t buffer[16];

    while((bytes = read(fd, buffer, sizeof(buffer))) == 16)
    {
        queue_item_t item;
        memcpy(item.record, buffer, 15);
        item.cheksum = buffer[15];
        item.file_id = r_id;
        unsigned int offset = count * sizeof(buffer) + sizeof(uint32_t);
        item.record_num = ++count;

        printf("[READER-%u] record candidato n.%u (offset %u)\n",
            r_id + 1, item.record_num, offset);
        queue_push(&shared->queue, item);
    }

    if (bytes < 0)
        exit_with_sys_err("read record");

    if (bytes != 0)
    {
        fprintf(stderr, "Record incompleto nel file %s\n", shared->filename[r_id]);
        exit(EXIT_FAILURE);
    }

    if (close(fd) == -1)
        exit_with_sys_err("close");

    printf("[READER-%u] terminazione con %u record letti\n", r_id+1, count);

    return NULL;
}

void *verifier_thread(void *arg)
{
    assert(arg != NULL);
    verifier_arg_t *v_arg = (verifier_arg_t *) arg;
    shared_context_t *shared = v_arg->shared;
    unsigned int v_id = v_arg->id;
    unsigned count = 0;
    int err;

    queue_item_t item;

    while(queue_pop(&shared->queue, &item))
    {
        count++;
        uint8_t cheksum = item.cheksum;

        uint8_t calcolato = 0;

        for(unsigned int i=0; i<sizeof(item.record); i++)
        {
            calcolato ^= item.record[i];
        }
        
        if((err = pthread_mutex_lock(&shared->stats_mutex)))
            exit_with_err("mutex_lock", err);
         
        if(cheksum == calcolato)
            shared->stats[item.file_id].integri++; 
        else
            shared->stats[item.file_id].corrotti++;

        
        if((err = pthread_mutex_unlock(&shared->stats_mutex)))
            exit_with_err("mutex_unlock", err);
        
        printf("[VERIF-%u] record n.%u del file '%s': checksum dichiarato %u, calcolato %u -> %s\n",
            v_id+1, item.record_num, shared->filename[item.file_id], cheksum, calcolato, cheksum == calcolato ? "integro" : "corrotto");
    }

    printf("[VERIF-%u] terminazione con %u record verificati\n", v_id+1, count);

    return NULL;
}

int main(int argc, char *argv[])
{
    if(argc < 3)
    {
        fprintf(stderr,"Errore: parametri richiesti -> %s <M-verifiers> <file-bin-1> ... <file-bin-N>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    unsigned N = argc - 2;

    int m = atoi(argv[1]);
    int err;

    if(m <= 0)
    {
        fprintf(stderr,"M deve essere un valore >0 \n");
        exit(EXIT_FAILURE);
    }

    unsigned int M = m;

    shared_context_t shared;
    queue_init(&shared.queue);

    shared.N = N;
    shared.M = M;

    shared.stats = calloc(N, sizeof(file_stat_t));
    if(!shared.stats)
        exit_with_sys_err("calloc");

    shared.filename = malloc(N * sizeof(char *));
    if(!shared.filename)
        exit_with_sys_err("malloc");

    if((err = pthread_mutex_init(&shared.stats_mutex, NULL)))
        exit_with_err("mutex_init stats_mutex",err);

    printf("[MAIN] creazione di %u thread lettori e %u thread verificatori\n", N, M);

    pthread_t reader[N];
    reader_arg_t reader_arg[N];

    for(unsigned int i=0; i<N; i++)
    {
        shared.filename[i] = argv[i+2];
        reader_arg[i].shared = &shared;
        reader_arg[i].id = i;

        if((err = pthread_create(&reader[i], NULL, reader_thread, &reader_arg[i])))
            exit_with_err("pthread_create reader", err);
    }

    pthread_t verifier[M];
    verifier_arg_t verifier_arg[M];

    for(unsigned int i=0; i<M; i++)
    {
        verifier_arg[i].shared = &shared;
        verifier_arg[i].id = i;

        if((err = pthread_create(&verifier[i], NULL, verifier_thread, &verifier_arg[i])))
            exit_with_err("pthread_create verifier", err);
    }

    for(unsigned int i=0; i<N; i++)
    {
        if((err = pthread_join(reader[i], NULL)))
            exit_with_err("pthread_join reader", err);
    }

    queue_done(&shared.queue);

    for(unsigned int i=0; i<M; i++)
    {
        if((err = pthread_join(verifier[i], NULL)))
            exit_with_err("pthread_join verifier", err);
    }

    unsigned int superate = 0;

    for(unsigned int i=0; i<N; i++)
    {
        printf("[MAIN] file '%s': %u integri e %u corrotti su %u record -> verifica automatica ",
             shared.filename[i], shared.stats[i].integri, shared.stats[i].corrotti, 
             shared.stats[i].integri  + shared.stats[i].corrotti);
        
        if(shared.stats[i].dichiarati ==  shared.stats[i].integri)
        {
            printf("superata (dichiarati %u)\n", shared.stats[i].dichiarati);
            superate++;
        }
        else
        {
            printf("fallita (dichiarati %u, rilevati %u)\n", shared.stats[i].dichiarati, shared.stats[i].integri);
        }
    }

    printf("[MAIN] verifiche superate: %u/%u\n", superate, N);
    printf("[MAIN] terminazione\n");

    queue_destroy(&shared.queue);

    if((err = pthread_mutex_destroy(&shared.stats_mutex)))
        exit_with_err("mutex_destroy stats_mutex",err);

    free(shared.stats);
    free(shared.filename);

    return 0;
}