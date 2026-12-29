#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include <assert.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>

#define MAX_CAPACITY 10

typedef struct
{
    int16_t record[8];
    unsigned int file_id;
    unsigned int num_record;

}queue_item_t;

typedef struct
{
    uint32_t dichiarati;
    unsigned int totali;
    unsigned int equisomma;
    unsigned int non_equisomma;

}file_stats_t;

typedef struct
{
    queue_item_t items[MAX_CAPACITY];
    unsigned int head;
    unsigned int tail;
    unsigned int count;

    bool done;

    pthread_mutex_t mutex;
    sem_t empty_slots;   
    sem_t full_slots;
}safe_queue_t;

typedef struct
{
    safe_queue_t queue;
    file_stats_t *stats;

    unsigned int M;
    unsigned int N;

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
    fprintf(stderr," %s: %s\n", s, strerror(e));
    exit(EXIT_FAILURE);
}

void queue_init(safe_queue_t *q)
{
    assert(q != NULL);
    int err;

    q->head = 0;
    q->tail = 0;
    q->done = false;
    q->count = 0;

    if((err = pthread_mutex_init(&q->mutex,NULL)))
        exit_with_err("mutex_init mutex", err);

    if(sem_init(&q->empty_slots, 0, MAX_CAPACITY))
        exit_with_sys_err("sem_init empty_slots");
    
    if(sem_init(&q->full_slots, 0, 0))
        exit_with_sys_err("sem_init full_slots");
}

void queue_destroy(safe_queue_t *q)
{
    assert(q != NULL);
    int err;

    if((err = pthread_mutex_destroy(&q->mutex)))
        exit_with_err("mutex_destroy mutex", err);

    if(sem_destroy(&q->empty_slots))
        exit_with_sys_err("sem_destroy empty_slots");
    
    if(sem_destroy(&q->full_slots))
        exit_with_sys_err("sem_destroy full_slots");
}

void queue_push(safe_queue_t *q, queue_item_t item)
{
    assert(q != NULL);
    int err;

    if(sem_wait(&q->empty_slots))
        exit_with_sys_err("sem_wait empty_slots");

    if((err = pthread_mutex_lock(&q->mutex)))
        exit_with_err("mutex_lock mutex", err);

    q->items[q->tail] = item;
    q->tail = (q->tail + 1) % MAX_CAPACITY;
    q->count++;

    if((err = pthread_mutex_unlock(&q->mutex)))
        exit_with_err("mutex_unlock mutex", err);

    if(sem_post(&q->full_slots))
        exit_with_sys_err("sem_post full_slots");

}

bool queue_pop(safe_queue_t *q, queue_item_t *item)
{
    assert(q != NULL);
    assert(item != NULL);
    
    int err;

    if(sem_wait(&q->full_slots))
        exit_with_sys_err("sem_wait full_slots");

    if((err = pthread_mutex_lock(&q->mutex)))
        exit_with_err("mutex_lock mutex", err);

    if(q->done && q->count == 0)
    {
        if((err = pthread_mutex_unlock(&q->mutex)))
            exit_with_err("mutex_unlock mutex", err);

        return false;
    }

    *item = q->items[q->head];
    q->head = (q->head + 1) % MAX_CAPACITY;
    q->count--;

    if((err = pthread_mutex_unlock(&q->mutex)))
        exit_with_err("mutex_unlock mutex", err);

    if(sem_post(&q->empty_slots))
        exit_with_sys_err("sem_post empty_slots");

    return true;
}

void queue_done(safe_queue_t *q, unsigned int M)
{
    assert(q != NULL);
    int err;

    if((err = pthread_mutex_lock(&q->mutex)))
        exit_with_err("mutex_lock mutex", err);

    q->done = true;

    if((err = pthread_mutex_unlock(&q->mutex)))
        exit_with_err("mutex_unlock mutex", err);

    for(unsigned int i=0; i<M; i++)
    {
        if(sem_post(&q->full_slots))
            exit_with_sys_err("sem_post full_slots");
    }
}

void *reader_thread(void *arg)
{
    assert(arg != NULL);
    reader_arg_t *r_arg = (reader_arg_t *) arg;
    shared_context_t *shared = r_arg->shared;
    unsigned int r_id = r_arg->id;

    int fd = open(shared->filename[r_id], O_RDONLY);

    if(fd == -1)
        exit_with_sys_err("open");

    struct stat st; 

    if(fstat(fd, &st) == -1)
        exit_with_sys_err("fstat");

    if(st.st_size < 4)
    {
        fprintf(stderr,"Header incompleto nel file %s\n", shared->filename[r_id]);
        close(fd);
        exit(EXIT_FAILURE);
    }
        
    if((st.st_size - 4) % 16 !=0)
    {
        fprintf(stderr,"File %s incompleto\n", shared->filename[r_id]);
        close(fd);
        exit(EXIT_FAILURE);
    }

    size_t file_size = (size_t) st.st_size; //st.st_size -> off_t

    uint8_t *map = mmap(NULL, file_size, PROT_READ, MAP_PRIVATE, fd, 0);

    if(map == MAP_FAILED)
        exit_with_sys_err("mmap");

    if(close(fd) == -1)
        exit_with_sys_err("close");

    unsigned int total_vector = (unsigned int)((file_size - 4) / 16);
    shared->stats[r_id].totali = total_vector;

    uint32_t dichiarati;

    memcpy(&dichiarati, map, sizeof(dichiarati));
    shared->stats[r_id].dichiarati = dichiarati;

    printf("[READER-%u] file '%s': %u vettori totali, %u dichiarati equisomma\n", r_id + 1, shared->filename[r_id], total_vector, dichiarati);
    
    queue_item_t item;
    unsigned int letti = 0;

    for(unsigned int i=0; i<total_vector; i++)
    {
        size_t offset = 4 + (size_t)i * 16;

        memcpy(item.record, map+offset, sizeof(item.record));
        item.num_record = i;
        item.file_id = r_id;
        

        printf("[READER-%u] vettore candidato n.%u (offset %zu)\n", r_id + 1, i+1 , offset);
        queue_push(&shared->queue,item);
        letti++;
    }

    if(munmap(map,file_size) == -1)
        exit_with_sys_err("munmap");

    printf("[READER-%u] terminazione con %u vettori letti\n", r_id + 1, letti);

    return NULL;
}

void *verifier_thread(void *arg)
{
    verifier_arg_t *v_arg = (verifier_arg_t *) arg;
    shared_context_t *shared = v_arg->shared;
    unsigned int v_id = v_arg->id;
    int err;

    queue_item_t item;
    unsigned int verificati=0;
    
    while(queue_pop(&shared->queue, &item))
    {
        int somma_pari = 0;
        int somma_dispari = 0;

        unsigned int num_elements = sizeof(item.record) / sizeof(item.record[0]);

        for(unsigned int i=0; i<num_elements; i++)
        {
            if(i%2 == 0)
                somma_pari +=item.record[i];
            else
                somma_dispari +=item.record[i];
        }

        if((err = pthread_mutex_lock(&shared->stats_mutex)))
            exit_with_err("mutex_lock stats_lock", err);

        if(somma_pari == somma_dispari)
            shared->stats[item.file_id].equisomma++;
        else
            shared->stats[item.file_id].non_equisomma++;

        if((err = pthread_mutex_unlock(&shared->stats_mutex)))
            exit_with_err("mutex_unlock stats_lock", err);

        verificati++;

        flockfile(stdout);
        printf("[VERIF-%u] vettore n.%u del file '%s': (", v_id+1, item.num_record+1, shared->filename[item.file_id]);
        for(unsigned int i=0; i<num_elements; i++)
        {
            printf("%d%s",item.record[i], i<num_elements-1 ? ", " : ") ");
        }
        printf("somma pari %d, somma dispari %d -> %s", somma_pari, somma_dispari,
             somma_pari == somma_dispari ? "equisomma\n" : "non equisomma\n");

        funlockfile(stdout);
    }

    printf("[VERIF-%u] terminazione con %u vettori verificati\n", v_id+1, verificati);

    return NULL;
}

int main(int argc, char *argv[])
{
    if(argc < 3)
    {
        fprintf(stderr, "Errore: parametri richiesti -> %s <M-verifiers> <file-bin-1> ... <file-bin-N>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int err;

    int m = atoi(argv[1]);

    if(m <=0)
    {
        fprintf(stderr,"M deve essere un parametro positivo\n");
        exit(EXIT_FAILURE);
    }

    unsigned int N = argc - 2;
    unsigned int M = (unsigned int) m;

    shared_context_t shared;

    queue_init(&shared.queue);

    shared.M = M;
    shared.N = N;

    shared.filename = malloc(N * sizeof(char*));

    if(shared.filename == NULL)
        exit_with_sys_err("malloc");

    shared.stats = calloc(N, sizeof(file_stats_t));

    if(shared.stats == NULL)
        exit_with_sys_err("calloc");

    if((err = pthread_mutex_init(&shared.stats_mutex, NULL)))
        exit_with_err("mutex_init stats_mutex",err);

    
    pthread_t reader[N];
    reader_arg_t r_arg[N];

    for(unsigned int i=0; i<N; i++)
    {
        r_arg[i].id = i;
        r_arg[i].shared = &shared;
        shared.filename[i] = argv[i+2];

        if((err = pthread_create(&reader[i],NULL,reader_thread,&r_arg[i])))
            exit_with_err("pthread create reader",err);

    }

    pthread_t verifier[M];
    verifier_arg_t v_arg[M];

    for(unsigned int i=0; i<M; i++)
    {
        v_arg[i].id = i;
        v_arg[i].shared = &shared;
        
        if((err = pthread_create(&verifier[i],NULL,verifier_thread,&v_arg[i])))
            exit_with_err("pthread create verifier",err);
    }

    for(unsigned int i=0; i<N; i++)
    {
        if((err = pthread_join(reader[i],NULL)))
            exit_with_err("pthread join reader",err);
    }

    queue_done(&shared.queue, M);

    for(unsigned int i=0; i<M; i++)
    {
        if((err = pthread_join(verifier[i],NULL)))
            exit_with_err("pthread join verifier",err);
    }


    unsigned int superate = 0;
    unsigned int totale = 0;

    for(unsigned int i=0; i<N; i++)
    {
        double media = 0.0;

        if (shared.stats[i].totali > 0) // Evita divisione per zero (0/0 -> NaN)
            media = ((double)shared.stats[i].equisomma / shared.stats[i].totali) * 100.0; 

        printf("[MAIN] file '%s': %u equisomma e %u non equisomma su %u vettori (%.1f%%) -> verifica automatica ", 
        shared.filename[i], shared.stats[i].equisomma, shared.stats[i].non_equisomma, shared.stats[i].totali, media);
        totale++;

        if(shared.stats[i].dichiarati == shared.stats[i].equisomma)
        {
            printf("superata (dichiarati %u)\n", shared.stats[i].dichiarati);
            superate++;
        }
        else
            printf("fallita (dichiarati %u, rilevati %u)\n", shared.stats[i].dichiarati, shared.stats[i].equisomma);
    }

    printf("[MAIN] verifiche superate: %u/%u\n",superate,totale);
    printf("[MAIN] terminazione\n");

    free(shared.filename);
    free(shared.stats);

    if((err = pthread_mutex_destroy(&shared.stats_mutex)))
        exit_with_err("mutex_destroy stats_mutex",err);

    queue_destroy(&shared.queue);

    return 0;
}