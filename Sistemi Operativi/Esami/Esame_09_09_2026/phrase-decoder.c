#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <pthread.h>
#include <assert.h>
#include <stdlib.h>
#include <ctype.h>

#define MAX_LINE 256

typedef enum
{
    EMPTY = 0,
    TO_PROCESS = 1,
    DONE = 2

}slot_state_t;


typedef struct
{
    char phrase[MAX_LINE];
    unsigned int id;
    unsigned int phrase_num;
    slot_state_t state;

    pthread_mutex_t mutex;
    pthread_cond_t empty;
    pthread_cond_t process;
    pthread_cond_t done;

    bool finish;

}slot_t;

typedef struct
{
    slot_t slot[4];
    unsigned int active_readers;
    pthread_mutex_t readers_mutex;
    
}shared_context_t;

typedef struct 
{
    unsigned int stage;
    shared_context_t *shared;

}transformer_arg_t;

typedef struct 
{
    unsigned int id;
    shared_context_t *shared;
    char *filename;

}reader_arg_t;



void exit_with_sys_err(char *s)
{
    perror(s);
    exit(EXIT_FAILURE);
}

void exit_with_err(char *s, int e)
{
    fprintf(stderr,"%s: %s\n", s, strerror(e));
    exit(EXIT_FAILURE);
}

void LOWER_BACK(char *s)
{
    for(unsigned int i=0; s[i] != '\0'; i++)
    {
        if(s[i] >= 'a' && s[i] <= 'z')
        {
            if(s[i] == 'a')
                s[i] = 'z';
            else
                s[i] = s[i] - 1;
                
        }
    }
}

void LEET(char *s)
{
    for(unsigned int i=0; s[i] != '\0'; i++)
    {
        switch(s[i])
        {
            case '0' : s[i] = 'o'; break;
            case '1' : s[i] = 'i'; break;
            case '3' : s[i] = 'e'; break;
            case '7' : s[i] = 't'; break;
            case '@' : s[i] = 'a'; break;
            case '$' : s[i] = 's'; break;
            default: break;
        }
            
    }
}

void UPPER_FWD(char *s)
{
    for(unsigned int i=0; s[i] != '\0'; i++)
    {
        if(s[i] >= 'A' && s[i] <= 'Z')
        {
            if(s[i] == 'Z')
                s[i] = 'A';
            else
                s[i] = s[i] + 1;
                
        }
    }
}

void TITLE_CASE(char *s)
{
    for(unsigned int i=0; s[i] != '\0'; i++)
    {
        if(i==0 || s[i-1] == ' ')
            s[i] =  toupper((unsigned char) s[i]);
        else
            s[i] =  tolower((unsigned char) s[i]);
       
    }
}

void slot_init(slot_t *slot)
{
    assert(slot != NULL);
    int err;

    slot->state = EMPTY;
    slot->phrase[0] = '\0';
    slot->id = 0;
    slot->phrase_num = 0;
    slot->finish = false;



    if((err = pthread_mutex_init(&slot->mutex, NULL)))
        exit_with_err("mutex_init mutex", err);

    if((err = pthread_cond_init(&slot->empty, NULL)))
        exit_with_err("cond_init empty", err);

    if((err = pthread_cond_init(&slot->process, NULL)))
        exit_with_err("cond_init process", err);

    if((err = pthread_cond_init(&slot->done, NULL)))
        exit_with_err("cond_init done", err);

}

void slot_destroy(slot_t *slot)
{
    assert(slot != NULL);
    int err;

  
    if((err = pthread_mutex_destroy(&slot->mutex)))
        exit_with_err("mutex_destroy mutex", err);

    if((err = pthread_cond_destroy(&slot->empty)))
        exit_with_err("cond_destroy empty", err);

    if((err = pthread_cond_destroy(&slot->process)))
        exit_with_err("cond_destroy process", err);

    if((err = pthread_cond_destroy(&slot->done)))
        exit_with_err("cond_destroy done", err);

}

void *transformer_thread(void *arg)
{
    assert(arg != NULL);
    int err;
    transformer_arg_t *t_arg = (transformer_arg_t*) arg;
    shared_context_t *shared = t_arg->shared;
    unsigned int stage = t_arg->stage;
    slot_t *s = &shared->slot[stage];

    unsigned int served = 0;
    char before[MAX_LINE];
    
    while(true)
    {
        if((err = pthread_mutex_lock(&s->mutex)))
            exit_with_err("mutex_lock s->mutex",err);
        
        while(s->state != TO_PROCESS && !s->finish)
        {
            if((err = pthread_cond_wait(&s->process, &s->mutex)))
                exit_with_err("cond_wait process", err);
        }

        if(s->state != TO_PROCESS && s->finish)
        {
            pthread_mutex_unlock(&s->mutex);
            break;
        }

        strcpy(before,s->phrase);
        switch(stage)
        {
            case 0:
                LOWER_BACK(s->phrase);
                printf("[LOWER-BACK] frase n.%u di READER-%u: '%s' -> '%s'\n",s->phrase_num, s->id, before, s->phrase);
                break;

            case 1:
                LEET(s->phrase);
                printf("[LEET] frase n.%u di READER-%u: '%s' -> '%s'\n",s->phrase_num, s->id, before, s->phrase);
                break;

            case 2:
                UPPER_FWD(s->phrase);
                printf("[UPPER-FWD] frase n.%u di READER-%u: '%s' -> '%s'\n",s->phrase_num, s->id, before, s->phrase);
                break;

            case 3:
                TITLE_CASE(s->phrase);
                printf("[TITLE-CASE] frase n.%u di READER-%u: '%s' -> '%s'\n",s->phrase_num, s->id, before, s->phrase);
                break;

            default:
                break;
        }

        served++;
        s->state = DONE;

        if((err = pthread_cond_signal(&s->done)))
            exit_with_err("cond_signal s->done",err);


        if((err = pthread_mutex_unlock(&s->mutex)))
            exit_with_err("mutex_unlock s->mutex",err);
    }

    switch(stage)
    {
        case 0:
            printf("[LOWER-BACK] terminazione con %u richieste servite\n",served);
            break;

        case 1:
            printf("[LEET] terminazione con %u richieste servite\n",served);
            break;

        case 2:
            printf("[UPPER-FWD] terminazione con %u richieste servite\n",served);
            break;

        case 3:
            printf("[TITLE-CASE] terminazione con %u richieste servite\n",served);
            break;

        default:
            break;
    }

    return NULL;
}

void *reader_thread(void *arg)
{
    assert(arg != NULL);
    int err;
    reader_arg_t *r_arg = (reader_arg_t *) arg;
    shared_context_t *shared = r_arg->shared;
    unsigned int r_id = r_arg->id;
    unsigned count_phrase = 0;

    FILE *f = fopen(r_arg->filename,"r");
    if(f == NULL)
        exit_with_sys_err("fopen");

    printf("[READER-%u] apertura del file '%s'\n", r_id, r_arg->filename);

    char line[MAX_LINE];
    while(fgets(line,sizeof(line),f) != NULL)
    {
        line[strcspn(line, "\n")] = '\0';
        count_phrase++;
        printf("[READER-%u] frase n.%u: '%s'\n", r_id, count_phrase, line);

        for(unsigned stage=0; stage<4; stage++)
        {
            slot_t *s = &shared->slot[stage];

            if((err = pthread_mutex_lock(&s->mutex)))
                exit_with_err("mutex_lock mutex",err);

            while(s->state != EMPTY)
            {
                if((err = pthread_cond_wait(&s->empty, &s->mutex)))
                    exit_with_err("cond_wait empty",err);
            }

            strcpy(s->phrase, line);
            s->id = r_id;
            s->phrase_num = count_phrase;
            s->state = TO_PROCESS;

            if((err = pthread_cond_signal(&s->process)))
                exit_with_err("cond_signal process",err);

            while(s->state != DONE)
            {
                if((err = pthread_cond_wait(&s->done, &s->mutex)))
                    exit_with_err("cond_wait done",err);
            }

            strcpy(line, s->phrase);
            s->state = EMPTY;

            if((err = pthread_cond_signal(&s->empty)))
                exit_with_err("cond_signal empty",err);

            if((err = pthread_mutex_unlock(&s->mutex)))
                exit_with_err("mutex_unlock mutex",err);
        }

        printf("[READER-%u] frase n.%u decodificata in: '%s'\n", r_id, count_phrase, line);
    }

    fclose(f);

    if((err = pthread_mutex_lock(&shared->readers_mutex)))
        exit_with_err("mutex_lock readers_mutex",err);

    shared->active_readers--;

    bool is_last = (shared->active_readers == 0);
    
    if((err = pthread_mutex_unlock(&shared->readers_mutex)))
        exit_with_err("mutex_unlock readers_mutex",err);

    if(is_last)
    {
        for(unsigned i=0; i<4; i++)
        {
            if((err = pthread_mutex_lock(&shared->slot[i].mutex)))
                exit_with_err("mutex_lock slot.mutex",err);

            shared->slot[i].finish = true;

            if((err = pthread_cond_signal(&shared->slot[i].process)))
                exit_with_err("cond_signal slot.process",err);
            
            if((err = pthread_mutex_unlock(&shared->slot[i].mutex)))
                exit_with_err("mutex_unlock slot.mutex",err);
        }
    }

    printf("[READER-%u] terminazione con %u frasi decodificate\n", r_id, count_phrase);

    return NULL;
}


int main(int argc, char *argv[])
{
    if(argc < 2)
    {
        fprintf(stderr, "Errore: parametri richiesti -> %s <file-1> ... <file-N>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    unsigned int N = argc - 1;

    int err;

    shared_context_t shared;
    memset(&shared, 0, sizeof(shared));

    shared.active_readers = N;

    for(unsigned int i=0; i<4; i++)
    {
        slot_init(&shared.slot[i]);
    }

    if((err = pthread_mutex_init(&shared.readers_mutex,NULL)))
        exit_with_err("mutex_init shared.readers_mutex",err);

    pthread_t transformer[4];
    transformer_arg_t t_arg[4];
    
    for(unsigned int i=0; i<4;i++)
    {
        t_arg[i].stage = i;
        t_arg[i].shared = &shared;

        if((err = pthread_create(&transformer[i], NULL, transformer_thread, &t_arg[i])))
            exit_with_err("pthread_create transformer", err);
    }


    pthread_t readers[N];
    reader_arg_t r_arg[N];
    
    for(unsigned int i=0; i<N; i++)
    {
        r_arg[i].id = i+1;
        r_arg[i].filename = argv[i+1];
        r_arg[i].shared = &shared;

        if((err = pthread_create(&readers[i], NULL, reader_thread, &r_arg[i])))
            exit_with_err("pthread_create readers", err);
    }


    for(unsigned int i=0; i<N;i++)
    {
        if((err = pthread_join(readers[i],NULL)))
            exit_with_err("pthread_join readers", err);
    }

    for(unsigned int i=0; i<4;i++)
    {
        if((err = pthread_join(transformer[i],NULL)))
            exit_with_err("pthread_join transformer", err);
    }

    for(unsigned int i=0; i<4; i++)
    {
        slot_destroy(&shared.slot[i]);
    }
    
    if((err = pthread_mutex_destroy(&shared.readers_mutex)))
        exit_with_err("mutex_destroy shared.readers_mutex",err);


    return 0;
}