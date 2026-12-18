#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

typedef struct{
    char *input_file;
}Parametri;


struct stack{
    int data;
    struct stack *next;
};

typedef struct stack Stack;

bool isEmpty(Stack *head){
    return head ==NULL;
}

bool push(Stack **head, int data){
    Stack *newnode = malloc(sizeof(Stack));

    if(newnode==NULL){
        return false;
    }

    newnode->data = data;
    newnode->next = *head;

    *head = newnode;

    return true;
}

int pop(Stack **head){

    if(isEmpty(*head)){
        return -1;
    }
    
    Stack *aux = *head;
    *head = (*head)->next;
    int data = aux->data;

    free(aux);
    return data;
}

Parametri decodeParameters(int argc, char *argv[]){
    Parametri p;

    if(argc != 2){
        fprintf(stderr,"Errore: Parametri errati.\n");
        exit(EXIT_FAILURE);
    }

    p.input_file = argv[1];

    if(strcmp(p.input_file + strlen(p.input_file)-4,".txt")!=0){
        fprintf(stderr,"Errore: il file deve avere l'estensione di tipo .txt\n");
        exit(EXIT_FAILURE);
    }

    return p;
}

Stack *readFile(const char* filename){

    Stack *P = NULL;
    FILE *f = fopen(filename,"r");

    if(f==NULL){
        fprintf(stderr,"Errore: impossibile aprire il file.\n");
        exit(EXIT_FAILURE);
    }

    int dato;
    while(fscanf(f,"%d",&dato)!=EOF){
        push(&P,dato);
    }

    fclose(f);

    return P;
}

void printList(Stack *head){
    Stack *aux = head;

    while(aux){
        printf("%d\n",aux->data);
        aux = aux->next;
    }

}

int len(Stack *head){
    Stack *aux = head;
    int l=0;

    while(aux){
        aux = aux->next;
        l++;
    }

    return l;
}

float getMean(Stack *head, int N){
    Stack *aux = head;

    float mean = 0;
    int count = 0;;

    for(int i=0; i<N; i++){
        count += pop(&aux);
    }

    float somma = count;
    mean = somma/N;

    return mean;
}

Stack* fillP(float m, const char *filename){

    Stack *S = NULL;
    
    FILE *f = fopen(filename,"r");

    if(f==NULL){
        fprintf(stderr,"Errore: impossibile aprire il file.\n");
        exit(EXIT_FAILURE);
    }

    int rapporto=0;
    int x;

    while(fscanf(f,"%d",&x)!=EOF){
        push(&S,x);
        if(x>m){
            push(&S,x);
        }else{
            int y = pop(&S);
            push(&S,(x+y)/2);
        }
    }

    fclose(f);

    return S;

}

int* transferP(){}



void sort(int *A, int N){
    for(int pass =0; pass<N-1; pass++){
        for(int i=0; i<N-1-pass; i++){
            if(A[i]>A[i+1]){
                int hold = A[i];
                A[i] = A [i+1];
                A[i+1] = hold;
            }
        }
    }
}

int main(int argc, char *argv[]){
    Parametri p = decodeParameters(argc,argv);
    printf("==========PUNTO A==========\n");
    printf("Nome del file: %s\n",p.input_file);

    printf("==========PUNTO B==========\n");
    printf("Contenuto della pila:\n");

    Stack *P = readFile(p.input_file);
    printList(P);

    int n = len(P);

    float m = getMean(P,n);
    
    printf("==========PUNTO C==========\n");
    printf("Media dei valori in P: %0.2f\n",m);

    printf("==========PUNTO D==========\n");
    printf("Contenuto della pila:\n");
    
   
    Stack *S = fillP(m,p.input_file);
    printList(S);


}