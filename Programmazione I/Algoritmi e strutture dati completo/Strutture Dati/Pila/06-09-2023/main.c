#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>


typedef struct{
    char *inputFileName;
    int n;
}Parametri;

struct node{
    float data;
    struct node *next;
};

typedef struct node Node;

bool isEmpty(Node *head){
    return head == NULL;
}

bool push(Node **head, float data){
    Node *newnode = malloc(sizeof(Node));
    if(newnode==NULL){
        return false;
    }

    newnode->data = data;
    newnode->next = *head;

    *head=newnode;

    return true;

}

float pop(Node **head){

    Node *tmp = *head;
    float data = tmp->data;

    *head = tmp->next;
    free(tmp);
    return data;
}



Parametri decodeParameters(int argc, char *argv[]){
    Parametri p;

    if(argc != 3){
        fprintf(stderr,"Errore: parametri inseriti non validi.\n");
        exit(EXIT_FAILURE);
    }

    char *endptr;

    p.n=(int) strtol(argv[1],&endptr,0);

    if(p.n <5 || p.n >20){
        fprintf(stderr,"Errore: n deve essere compreso tra 5 e 20\n");
        exit(EXIT_FAILURE);
    }

    p.inputFileName = argv[2];

    if(strcmp(p.inputFileName + strlen(p.inputFileName)-4,".dat")!=0){
        fprintf(stderr,"Errore: il file deve avere l'estensione .dat\n");
        exit(EXIT_FAILURE);
    }


    return p;
}

FILE *openfile(const char *filename, const char *modes){
    FILE *f = fopen(filename,modes);

    if(f==NULL){
        fprintf(stderr,"Errore file non trovato.\n");
        exit(-1);
    }

    return f;
}

int count(FILE *f){
    int num;
    int count = 0;

    while(fscanf(f,"%d",&num) == 1){
        count++;
    }

    return count;
}

int *readInput(FILE *f, int count){
    int num;
    rewind(f);

    int *array = malloc(count * sizeof(int));
    if (array == NULL) {
        fclose(f);
        fprintf(stderr, "Errore di allocazione memoria.\n");
        exit(EXIT_FAILURE);
    }

    for(int i=0; i<count; i++){
        fscanf(f,"%d",&num);
        array[i]=num;
    }

    return array;
}

void printArray(int *array,int dim){
    for(int i=0; i<dim; i++){
        printf("%d\n",array[i]);
    }
}

Node* createStack(int *array, int dim, int n){
    Node *head = NULL;

    for(int i=0; i<dim; i++){
        if(array[i] % n==0){
            push(&head,array[i]);
        }else{
            if(!isEmpty(head)){
                float x = pop(&head);
                float art = (x+array[i])/2;
                push(&head,art);
            }

        }
    }

    return head;
}

void printNode(Node *head){
    Node *aux = head;

    while(aux){
        printf("%0.2f\n",aux->data);
        aux = aux->next;
    }
}


void findMinMaxMean(Node *head, float *min, float *max, float *mean){
    if(isEmpty(head)){
        fprintf(stderr,"Errore: La pila e' vuota.\n");
       return;
    }

    *min = head->data;
    *max=*min;
    float sum =*min;
    int count = 1;

    Node*aux = head;
    aux = aux->next;

    while(aux){
        int value = aux->data;
        sum += value;
        count++;

        if(value < *min){
            *min=value;
        }else if(value > *max){
            *max=value;
        }
        aux = aux->next;
    }

    *mean = sum/count;

}









int main(int argc, char *argv[]){
    Parametri p = decodeParameters(argc,argv);
    printf("Punto A - Parametri inseriti: n=%d,\ninputFileName=%s\n",p.n,p.inputFileName);

    FILE *f = openfile(p.inputFileName,"r");
    int dim = count(f);
    int *array =readInput(f,dim);

    printf("Punto B - Contenuto di A:\n");
    printArray(array,dim);

    printf("Punto C - Contenuto di S:\n");
    Node *head = createStack(array,dim,p.n);
    printNode(head);

    float min,max,mean;

    findMinMaxMean(head, &min, &max, &mean);

    printf("\nPunto D:\n");
    printf("Valore minimo: %.2f\n", min);
    printf("Valore massimo: %.2f\n", max);
    printf("Valore medio: %.2f\n", mean);

    free(array);

    return 0;


}