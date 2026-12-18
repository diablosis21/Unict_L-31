#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define MAX 255

unsigned int get_random() {
    static unsigned int m_w = 123456;
    static unsigned int m_z = 789123;
    m_z = 36969 * (m_z & 65535) + (m_z >> 16);
    m_w = 18000 * (m_w & 65535) + (m_w >> 16);
    return (m_z << 16) + m_w;
}

typedef struct{
    char *output_file;
    int n;
}Parametri;

struct record{
    int nconto;
    char nome[255];
    char cognome[MAX];
    double saldo;
};

typedef struct record Record;

struct node{
    Record data;
    struct node *next;
};

typedef struct node Node;


Node* createNode(Record data){
    Node *newnode = malloc(sizeof(Node));

    if (newnode == NULL) {
        fprintf(stderr, "Errore di allocazione della memoria");
    }

    newnode->data = data;
    newnode->next = NULL;

    return newnode;
}

void insertRecord(Node **head, Record data){
    Node *newnode = createNode(data);

    if(*head == NULL){
        *head = newnode;
    }else{
        Node *current = *head;

        while(current->next !=NULL){
            current = current->next;
        }

        current->next = newnode;
    }
}

void printRecord(Record r){
    printf("%d %s %s %0.2f",r.nconto,r.nome,r.cognome,r.saldo);
}

void printRecords(Node *head){
    Node *aux = head;

    while(aux){
        Record r = aux->data;
        printRecord(r);
        aux = aux->next;
    }
}

int len(Node *head){
    Node *current = head;
    int l = 0;

    while(current){
        current = current->next;
        l++;
    }

    return l;
}


Parametri decodeParameters(int argc, char *argv[]){

    Parametri p;

    if(argc !=3){
        fprintf(stderr,"Errore: i parametri non sono corretti.\n");
        exit(EXIT_FAILURE);
    }

    p.output_file = argv[1];

    if(strcmp(p.output_file + strlen(p.output_file)-4,".bin")!=0){
        fprintf(stderr,"Errore: il file deve avere l'estensione .bin\n");
        exit(EXIT_FAILURE);
    }

    char *endptr;

    p.n = strtol(argv[2],&endptr,0);

    if(p.n <3 || p.n>5){
        fprintf(stderr,"Errore: n deve essere compreso tra 3 e 5.\n");
        exit(EXIT_FAILURE);
    }

    return p;
}

Record *getArray(Node *head){
    Record *X = calloc(len(head),sizeof(Record));

    Node *ptr = head;

    int i=0;

    while(ptr){
        X[i++]= ptr->data;
        ptr = ptr->next;
    }

    return X;
}

Record readRecord(){
    Record r;

    scanf("%d %s %s %lf",&r.nconto,&r.nome,&r.cognome,&r.saldo);

    return r;
}

void loadRecords(Node **head){

    bool end = false;

    while(!end){
        Record r = readRecord();
        if(feof(stdin)){
            end = true;
            break;
        }

        insertRecord(head,r);
    }
}


void sort(Record *X, int n){
    double m=0;
    for(int i=0; i<n; i++){
        m += X[i].saldo;
    }

    for(int pass = 0; pass <n-1; pass++){
        int idx_min = pass;
        for(int i=pass+1; i<n; i++){
            if((X[i].saldo-m)*(X[i].saldo-m) < (X[idx_min].saldo-m)*(X[idx_min].saldo-m)){
                Record tmp = X[pass];
                X[pass] = X[idx_min];
                X[idx_min] = tmp;
            }
        }
    }
}

void saveToFile(Record *X, int n, char *filename){
    FILE *cptr =  fopen(filename,"wb");

    if(cptr==NULL){
        fprintf(stderr,"Errore: impossibile aprire il file.\n");
        exit(EXIT_FAILURE);
    }

    for(int i=0; i<n; i++){
        fwrite(&X[i], sizeof(Record), 1, filename);
    }

    fclose(cptr);
}

int *getRandomOrder(int n){
    int *order = calloc(n,sizeof(int));

    for(int i=0; i<n; i++){
        int j = get_random()%n;
        int temp = order[i];
        order[i] = order[j];
        order[j] = temp;
    }

    return order;
}


void showFileContent(char *filename, int n){
    FILE *cfPtr = fopen(filename,"rb");

    if(cfPtr==NULL){
        fprintf(stderr,"Errore: impossibile aprire il file.\n");
        exit(EXIT_FAILURE);
    }

    int *order = getRandomOrder(n);

    for(int i=0; i<n; i++) {
        fseek(cfPtr, order[i]*sizeof(Record), SEEK_SET);
        Record r;
        size_t result = fread(&r, sizeof(Record), 1, cfPtr);
        if(result!=0)
        printRecord(r);
    }

    fclose(cfPtr);

}


int main(int argc, char *argv[]){
    Parametri p = decodeParameters(argc,argv);
    printf("PUNTO A - valori dei parametri presi in input: \nfilename = %s\nn = %d",p.output_file,p.n);

    Node* L = NULL;

    loadRecords(&L);

    printf("\nPUNTO B - Contenuto di L:\n");
    printRecords(L);

    Record* X = getArray(L);

    sort(X, listlen(L));
    printf("\nPUNTO C - Contenuto di X dopo l'ordinamento:\n");
    printArray(X, listlen(L));

    saveToFile(X, p.output_file, listlen(L));
    printf("\nPUNTO D - Contenuto del file binario in ordine casuale:\n");
    showFileContent(p.output_file, p.n);
}