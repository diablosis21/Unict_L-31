#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

typedef struct{
    char in_filename[50];
    char out_filename[50];
    char c;
}Parameters;

struct listnode{
    char data;
    struct listnode *next;
};

typedef struct listnode Listnode;

bool insertHead(Listnode **head, char data){
    Listnode  *newnode = malloc(sizeof(Listnode));

    if(newnode==NULL){
        return false;
    }

    newnode->data = data;
    newnode->next = *head;

    *head = newnode;

    return true;

}

bool insertTail(Listnode **head,char data){
    if(*head==NULL){
        return insertHead(head,data);
    }

    Listnode *currentPtr = *head;

    while(currentPtr->next != NULL){
        currentPtr = currentPtr->next;

    }

    Listnode *newnode = malloc(sizeof(Listnode));

    if(newnode==NULL){
        return false;
    }

    newnode->data = data;
    newnode->next = NULL;

    currentPtr->next = newnode;

    return true;
}


bool deleteHead(Listnode **head){
    if(*head==NULL){
        return false;
    }

    Listnode *out = *head;
    *head = (*head)->next;

    free(out);
    return true;
}

bool deleteNode(Listnode **head, Listnode *node){

    if(*head == NULL){
        return false;
    }

    if(*head == node){
        deleteHead(head);
    }

    Listnode *currentPtr = *head;
    Listnode *prevPtr = NULL;

    while(currentPtr && currentPtr!=node){
        prevPtr = currentPtr;
        currentPtr = currentPtr->next;

    }

    if(currentPtr == NULL){
        return false;
    }

    prevPtr->next = currentPtr->next;
    free(currentPtr);

    return true;

}


void printList(Listnode *head){
    Listnode *aux = head;

    while(aux){
        printf("%c",aux->data);
        aux = aux->next;
    }
}


Parameters decodeParameters(int argc, char *argv[]){
    Parameters p;

    if(argc!=4){
        fprintf(stderr,"Errore: parametri errati.\n");
        exit(EXIT_FAILURE);
    }

    strcpy(p.in_filename,argv[1]);
    strcpy(p.out_filename,argv[2]);
    p.c = argv[3][0];

    return p;
}

Listnode* readFile(char *filename){

    Listnode *head = NULL;

    FILE *f = fopen(filename,"r");

    if(f==NULL){
        fprintf(stderr,"Errore: file non trovato.\n");
        exit(EXIT_FAILURE);
    }

    char alfabeto;
    while(fscanf(f,"%c\n",&alfabeto)!=EOF){
        insertTail(&head,alfabeto);
    }

    fclose(f);

    return head;
}


int countOccurrences(Listnode *L, char c){
    int o = 0;

    Listnode *aux = L;

    while(aux){
        if(aux->data == c){
            o++;
        }

        aux = aux->next;
    }

    return o;
}


void processL(Listnode **L, int o){
    Listnode *aux = *L;

    while(aux){
        int p = countOccurrences(*L,aux->data);

        if(p>=o){
            deleteNode(L,aux);
            aux = *L;
        }else{
            aux = aux->next;
        }
    }
}

void writeToFile(char *filename, Listnode *head){
    FILE *f = fopen(filename,"w");

    Listnode *aux = head;

    while(aux){
        fprintf(f,"%c",aux->data);
        aux = aux->next;
    }
}

int main(int argc,char *argv[]){
    Parameters p = decodeParameters(argc,argv);
    printf("==========PUNTO A==========\n");
    printf("Nome del file di input: %s\nNome del file ouput: %s\n",p.in_filename,p.out_filename);
    printf("Valore di c: %c\n",p.c);

    printf("==========PUNTO B==========\n");
    
    Listnode *L = readFile(p.in_filename);
    printList(L);
    printf("\n==========PUNTO C==========\n");
    int o = countOccurrences(L,p.c);
    printf("Occorrenze di A in L: %d\n",o);
    printf("==========PUNTO D==========\n");
    printf("Contenuto della lista:\n");
    processL(&L,o);
    printList(L);
    writeToFile(p.out_filename,L);

}