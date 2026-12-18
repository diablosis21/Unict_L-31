#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

unsigned int get_random() {
    static unsigned int m_w = 424242;
    static unsigned int m_z = 242424;
    m_z = 36969 * (m_z & 65535) + (m_z >> 16);
    m_w = 18000 * (m_w & 65535) + (m_w >> 16);
    return (m_z << 16) + m_w;
}

typedef struct{
    char *input;
    char *output;
    int n;
    char *alfabeto;
}Parametri;


struct queuenode{
    char *data;
    struct queuenode *next;
};

typedef struct queuenode Queuenode;

bool isEmpty(Queuenode *head){
    return head == NULL;
}

bool Enqueue(Queuenode **head, Queuenode **tail, char *data){
    Queuenode *newnode = malloc(sizeof(newnode));

    if(newnode==NULL){
        return false;
    }

    newnode->data = data;
    newnode ->next = NULL;

    if(isEmpty(*head)){
        *head = newnode;
    }else{
        (*tail)->next = newnode;
    }

    *tail = newnode;

    return true;
}

char* Dequeue(Queuenode **head, Queuenode **tail){
    if(isEmpty(*head)){
        return false;
    }

    char *data = (*head)->data;
    Queuenode *tmp = *head;
    *head = (*head)->next;

    if(*head==NULL){
        *tail = NULL;
    }

    free(tmp);
    return data;
}


Parametri decodeParameters(int argc, char *argv[]){
    Parametri p; 

    if(argc != 4){
        fprintf(stderr,"Errore: parametri errati.\n");
        exit(EXIT_FAILURE);
    }

    p.input = argv[1];
    char *endptr;

    p.n = (int) strtol(argv[2],&endptr,10);

    if(p.n<3||p.n>12){
        fprintf(stderr,"Errore: n deve essere un intero compreso tra 3 e 12");
        exit(EXIT_FAILURE);
    }

    p.output = argv[3];

    FILE * f = fopen(p.input,"r");

    if(f==NULL){
        fprintf(stderr,"Errore: file non trovato.\n");
        exit(EXIT_FAILURE);
    }


    p.alfabeto = calloc(255,sizeof(char));

    fscanf(f,"%s",p.alfabeto);
    size_t len = strlen(p.alfabeto);

    if(strlen(p.alfabeto)<8||strlen(p.alfabeto)>12){
        fprintf(stderr,"Errore: la stringa deve essere di lunghezza compresa tra 8 e 12.\n");
        exit(EXIT_FAILURE);
    }

    fclose(f);

    return p;
    
}

void fibonacci(int *A, int n){
    if(n>=1){
        A[0] = 0;
    }

    if(n>=2){
        A[1] = 1;
    }

    for(int i=2; i<n; i++){
        A[i] = A[i-1]+A[i-2];
    }
}
void printA(int *A, int n){
    for(int i=0; i<n; i++){
        printf("%d ",A[i]);
    }
}

void sampleString(char *alfabeto, int lenght, char *B){
    size_t alfalung = strlen(alfabeto);

    for(int i=0; i<lenght; i++){
        B[i] = alfabeto[get_random() % alfalung];
    }

    B[lenght]='\0';
}

char** getStringArray(char *alfabeto, int n, int *A){
    char **B = (char**) malloc(n * sizeof(char*));
    for(int i=0; i<n; i++){
        B[i] = (char *) malloc(A[i]+1 * sizeof(char));
        sampleString(alfabeto,A[i],B[i]);
    }

    return B;

}

void printB(char**B, int n){
    for(int i=0; i<n; i++){
        printf("%s\n", B[i]);
    }
}

Queuenode* getQueue(char **B, int n, Queuenode **head, Queuenode **tail){
   for(int i=0; i<n; i++){
    if(i==0){
        Enqueue(head,tail,B[i]);
    }else{
        if(strlen(B[i]) %2 ==0){
            char *str = Dequeue(head,tail);
                char *newstr = calloc(strlen(str) + strlen(B[i]), sizeof(char));
                strcat(newstr,B[i]);
                strcat(newstr,str);
                Enqueue(head,tail,newstr);
                free(str);
                free(newstr);
            } else {
                Enqueue (head, tail, B[i]);
            }
        }
    }

    return *head;
}

void printList(Queuenode *head){
    Queuenode *aux = head;

    while(aux){
        printf("%s\n",aux->data);
        aux = aux->next;
    }
}

int main(int argc, char *argv[]){
    Parametri p = decodeParameters(argc,argv);
    printf("========================A========================\n");
    printf("Parameters: inputFile=%s, n=%d, outputFile=%s\n",p.input,p.n,p.output);
    printf("Input string: %s\n",p.alfabeto);

    printf("========================B========================\n");
    int A[p.n];
    fibonacci(A,p.n);
    printf("Fibonacci array: ");
    printA(A,p.n);
    printf("\n========================C========================\n");
    char **B = getStringArray(p.alfabeto,p.n,A);

    printf("String array B:\n\n");
    
    printB(B,p.n);

    Queuenode * head = NULL;
    Queuenode * tail = NULL;

    Queuenode * Q = getQueue(B,p.n,&head, &tail);
    printList(Q);



    

}

