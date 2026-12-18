#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX 100

typedef struct{
    char filename[MAX];
}Parameters;

struct node{
    int data;
    struct node *next;
};

typedef struct node Node;

bool isEmpty(Node *head){
    return head==NULL;
}

bool push(Node **head, int data){
    Node *newnode = malloc(sizeof(Node));

    if(newnode == NULL){
        return false;
    }

    newnode->data = data;
    newnode->next = *head;

    *head = newnode;

    return true;
}

int pop(Node **head){
    Node *tmp = *head;

    *head = tmp->next;
    int data = tmp->data;
    free(tmp);

    return data;
}


Parameters decodeParameters(int argc, char *argv[]){
    Parameters p;

    if(argc!=2){
        fprintf(stderr,"Errore: parametri errati.\n");
        exit(EXIT_FAILURE);
    }

    strcpy(p.filename,argv[1]);

    if(strcmp(p.filename + strlen(p.filename)-4,".txt")!=0){
        fprintf(stderr,"Errore l'estensione del file deve essere .txt.\n");
        exit(EXIT_FAILURE);
    }

    return p;

}




Node* readFile(char *filename){
    FILE *f = fopen(filename,"r");
    Node *head = NULL;

    if(f==NULL){
        fprintf(stderr,"Errore: file non trovato.\n");
        exit(EXIT_FAILURE);
    }
    int value;
    while(fscanf(f,"%d",&value)!=EOF){
        push(&head,value);
    }

    fclose(f);
    return head;
}

void printStack(Node *head){
    Node *aux = head;

    while(aux){
        printf("%d\n",aux->data);
        aux = aux->next;
    }
}

double getMean(Node **head){
    double mean=0;
    int count =0;

    while(!isEmpty(*head)){
        int val = pop(head);
        mean +=val;
        count++;
    }

    mean =  mean/count;

    return mean;
}


void* fillP(char* filename, Node **head, double m){
    FILE *f = fopen(filename,"r");

    if(f==NULL){
        fprintf(stderr,"Errore: file non trovato.\n");
        exit(EXIT_FAILURE);
    }

    int value;
    if(fscanf(f,"%d",&value)==EOF){
        fprintf(stderr,"Errore: il file e' vuoto.\n");
        exit(EXIT_FAILURE);
    }
    push(head,value);

    while(fscanf(f,"%d",&value)!=EOF){
        if(value>m){
            push(head,value);
        }else{
            int y=pop(head);
            push(head,(value+y)/2);

        }
    }
    fclose(f);

}

int len(Node *P){
    Node *aux = P;

    int len=0;
    while(aux){
        aux = aux->next;
        len++;
    }
    return len;
}


int* transferP(Node **P, int N){
    int *A = malloc(N*sizeof(int));

    for(int i=0; i<N; i++){
        A[i]=pop(P);
    }

    return A;
}

void printArray(int *A, int N){
    for(int i=0; i<N; i++){
        printf("%d\n",A[i]);
    }
}

void insertionSort(int *A, int N){
    for(int i=0; i<N; i++){
        int value = A[i];
        int j = i-1;

        while(j>=0 && A[j]>value){
            A[j+1] = A[j];
            j--;
        }

        A[j+1] = value;
    }
}

int main(int argc,char *argv[]){
    Parameters p = decodeParameters(argc,argv);
    printf("==========PUNTO A==========\n");
    printf("Nome del file: %s",p.filename);
    printf("==========PUNTO B==========\n");
    printf("Coontenuto della Pila:\n");

    Node *P = readFile(p.filename);
    printStack(P);
    printf("==========PUNTO C==========\n");
    double m = getMean(&P);
    printf("Media dei valori in P: %0.2f\n",m);
    printf("==========PUNTO D==========\n");
    printf("Coontenuto della Pila:\n");

    fillP(p.filename,&P,m);
    printStack(P);

    printf("==========PUNTO E========== \n");
    int N = len(P);

    int *A = transferP(&P,N);
    insertionSort(A,N);
    printArray(A,N);





}
