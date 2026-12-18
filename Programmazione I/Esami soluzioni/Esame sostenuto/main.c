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
    return head == NULL;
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

float getMean(Stack **P, int N){

    float mean = 0;
    int count = 0;;

    for(int i=0; i<N; i++){
        count += pop(P);
    }
    mean +=count;
    mean /=N;

    return mean;
}

void fillP(Stack **P, float m, const char *filename){

    FILE *f = fopen(filename,"r");

    if(f==NULL){
        fprintf(stderr,"Errore: impossibile aprire il file.\n");
        exit(EXIT_FAILURE);
    }

    int x;

    if (fscanf(f, "%d", &x) == EOF) {
        fprintf(stderr, "Errore: il file è vuoto.\n");
        exit(EXIT_FAILURE);
    }
    push(P,x);

    while(fscanf(f,"%d",&x)!=EOF){
        if(x>m){
            push(P,x);
        }else{
            int y = pop(P);
            push(P,(x+y)/2);
        }
    }

    fclose(f);


}

int* transferP(Stack **P, int dim){
    int *Y = malloc(dim * sizeof(int));
    int i=0;

    while(!isEmpty(*P)){
        Y[i++]=pop(P);
    }

    return Y;
}

void printArray(int *Y, int dim){
    for(int i=0; i<dim; i++){
        printf("%d\n",Y[i]);
    }
}



void sort(int *Y, int N){
    for(int pass =0; pass<N-1; pass++){
        for(int i=0; i<N-1-pass; i++){
            if(Y[i]>Y[i+1]){
                int hold = Y[i];
                Y[i] = Y[i+1];
                Y[i+1] = hold;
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

    float m = getMean(&P,n);
    
    printf("==========PUNTO C==========\n");
    printf("Media dei valori in P: %0.2f\n",m);

    printf("==========PUNTO D==========\n");
    printf("Contenuto della pila:\n");

    
    fillP(&P,m,p.input_file);
    printList(P);

    printf("==========PUNTO E==========\n");
    int dim = len(P);
    int *Y = transferP(&P,dim);
    sort(Y,dim);
    printArray(Y,dim);

    

}