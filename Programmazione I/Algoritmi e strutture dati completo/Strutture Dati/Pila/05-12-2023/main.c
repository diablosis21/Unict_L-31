#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

unsigned int get_random() {
    static unsigned int m_w = 424242;
    static unsigned int m_z = 242424;
    m_z = 36969 * (m_z & 65535) + (m_z >> 16);
    m_w = 18000 * (m_w & 65535) + (m_w >> 16);
    return (m_z << 16) + m_w;
}

typedef struct{
    char *simboli;
    int n;
    char *output_file;
}Parametri;


struct node{
    char value[20];
    struct node *next;
};

typedef struct node Node;

bool isEmpty(Node *head){
    return head==NULL;
}


bool push(Node** head, char *value){
    Node *newnode = malloc(sizeof(Node));

    if(newnode==NULL){
        return false;
    }

    strcpy(newnode->value, value);

    if(isEmpty(*head)){
        newnode->next=NULL;
        *head=newnode;
    }

    newnode->next = *head;
    *head=newnode;
    return true;
}

char* pop(Node **head){
    if(isEmpty(*head)){
        return false;
    }

    Node *tmp=*head;
    *head=tmp->next;

    char *out = tmp->value;
    char *copy=calloc(strlen(out),sizeof(char));
    strcpy(copy,out);
    free(tmp);

    return copy;
}



Parametri decodeParameters(int argc, char *argv[]){

    Parametri p;

    if(argc!=4){
        fprintf(stderr,"Errore inserimento Parametri.\n");
        exit(EXIT_FAILURE);
    }

    p.simboli = argv[1];

    char *endptr;

    p.n = (int) strtol(argv[2],&endptr,0);

    p.output_file = argv[3];

    if(strlen(p.simboli)<10 || strlen(p.simboli)>20){
        fprintf(stderr,"Errore: la stringa deve avere una lunghezzza compresa tra 10 e 20 caratteri.\n");
        exit(EXIT_FAILURE);
    }

    if(*endptr){
        fprintf(stderr,"Errore n deve essere un intero.\n");
        exit(EXIT_FAILURE);
    }

    if(p.n < 8 || p.n > 18){
        fprintf(stderr,"Errore: n deve essere compreso tra 8 e 18.\n");
        exit(EXIT_FAILURE);
    }

    return p;
}

int fact(int x){
    int y=1; 
    for(int i=1; i<=x; i++){
        y*=i;
    }

    return y;
}



int *readInput(int n){
    int *W = calloc(n,sizeof(char));

    int x;

    for(int i=0; i<n; i++){
        scanf("%d",&x);
        W[i]=fact(x);
    }

    return W;
}


void printArray(int W[], int n){
    for(int i=0; i<n; i++){
    printf("%5d",W[i]);
    }
}


char* sampleString(char *simboli, int h){
    char *out=calloc(h+1,sizeof(char));
    int L = strlen(simboli);
    for(int i=0; i<h; i++){
        out[i]=simboli[get_random() % L];
    }

    out[h]=0;

    return out;

}

char** getStringArray(int *W,int n, char* simboli){
    char **Q = calloc(n,sizeof(char));
    int L = strlen(simboli);
    for(int i=0; i<n; i++){
        Q[i]=sampleString(simboli, W[i]%L);
    }

    return Q;
}

void printString(char **Q,int n){
    for(int i=0; i<n; i++){
        printf("%s\n",Q[i]);
    }
}

char *common(char *a, char *b){
    char *out = calloc(strlen(a),sizeof(char));
    int h = 0;
    for(int i=0; i<strlen(a); i++){
        for(int j=0; j<strlen(b); j++){
            if(a[i]==b[j]){
                out[h++]=a[i];
            }
        }
    }

    return out;
}

Node *getStack(char **Q, int n){
    Node **head = malloc(sizeof(Node*));

    push(head,Q[0]);
    for(int i=1; i<n; i++){
        char *to_insert;
    if(strlen(Q[i])%2==0){
        to_insert = Q[i]
    }else{
        char *top = pop(head);
        to_insert =common(Q[i],top);
    }

    }
}

void stampaStack(Node **head) {
    Node *aux = *head;

    while(aux) {
        printf("%s\n", aux->value);
        aux = aux->next;
    }
}

void writeStackToFile(Node **head, char* output) {
    FILE *f = fopen(output, "w");
    if(f==NULL) {
        fprintf(stderr, "Errore nell'apertura del file %s.\n", output);
        exit(-1);
    }

    Node *aux = *head;

    while(aux) {
        fprintf(f, "%s\n", aux->value);
        aux = aux->next;
    }
    fclose(f);
}


int main(int argc, char *argv[]){
    Parametri p = decodeParameters(argc,argv);
    printf("Punto A - Parametri: simboli = %s, output=%s, n = %d \n",p.simboli,p.output_file,p.n);
    int *W = readInput(p.n);
    printf("\nPunto B - Contenuto di W:\n");
    printArray(W,p.n);

    char **Q = getStringArray(W,p.n,p.simboli);    
    printf("\nPunto C - Contenuto di Q:\n");
    printString(Q,p.n);


    Node **head = getStack(Q, p.n);
    printf("\n\nPunto D - Contenuto della pila:\n");
    stampaStack(head);

    writeStackToFile(head, p.output_file);

}





