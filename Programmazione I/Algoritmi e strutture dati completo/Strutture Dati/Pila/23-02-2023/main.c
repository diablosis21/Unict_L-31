#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>

unsigned int get_random() {
    static unsigned int m_w = 424242;
    static unsigned int m_z = 242424;
    m_z = 36969 * (m_z & 65535) + (m_z >> 16);
    m_w = 18000 * (m_w & 65535) + (m_w >> 16);
    return (m_z << 16) + m_w;
}

typedef struct{
    char *alfabeto;
    int n;
    char *file_output;
}Parametri;


struct node{
    char value[20];
    struct node *next;
};

typedef struct node Node;

bool isEmpty(Node *head){
    return head == NULL;
}


bool push(Node **head, char *value){
    Node *newnode = malloc(sizeof(Node));
    if(newnode == NULL){
        return false;
    }

    strcpy(newnode->value,value);
    if(isEmpty(*head)){
        newnode->next = NULL;
        *head = newnode;
        return true;
    }

    newnode->next = *head;
    *head = newnode;

    return true;

}

char* pop(Node**head){
    if(isEmpty(*head)){
        return NULL;
    }

    Node*tmp = *head;
    *head = tmp->next;

    char *out = tmp->value;
    char *copy = calloc(strlen(out),sizeof(char));
    strcpy(copy,out);
    free(tmp);
    return copy;

}

Parametri decodeParameters(int argc, char *argv[]){
    Parametri p;

    if(argc!=4){
        fprintf(stderr,"Errore: parametri errati.\n");
        exit(EXIT_FAILURE);
    }

    p.alfabeto=argv[1];

    if(strlen(p.alfabeto)<5 || strlen(p.alfabeto)>15){
        fprintf(stderr,"Errore: la stringa deve avere lunghezza compresa tra 5 e 15.\n");
        exit(EXIT_FAILURE);
    }

    char *endptr;

    p.n = (int) strtol(argv[2],&endptr,0);

    if(*endptr){
        fprintf(stderr,"Errore: n deve essere un numero.\n");
        exit(EXIT_FAILURE);
    }

    if(p.n<5||p.n>20){
        fprintf(stderr,"Errore: n deve essere compreso tra 5 e 20.\n");
        exit(EXIT_FAILURE);
    }

    p.alfabeto = argv[3];
}

int* readInput(int n, int L){
    int *W = calloc(n,sizeof(int));

    int x;

    for(int i=0; i<n; i++){
        scanf("%d",&x);
        if(x<1){
            x=1;
        }

        if(x>L){
            x = L;
        }

        W[i]=x;
    }

    return W;
}


char *sampleString(char *alphabet, int h){
    char *out=calloc(h,sizeof(char));
    int len = strlen(alphabet);

    for(int i=0; i<h; i++){
        out[i]= alphabet[get_random() % len];
    }
    out[h]= 0;

    return out;
}

char **getStringArray(int *W, char *alphabet, int n){
    char **Q = calloc(n,sizeof(char*));

    for(int i=0; i<n; i++){
        Q[i]=sampleString(alphabet,W[i]);
    }

    return Q;
}

Node** getStack(char** Q, int n){
    Node **head = malloc(sizeof(Node*));

    push(head,Q[0]);

    for(int i=0; i<n; i++){
        char *to_insert;
        if(strlen(Q[i])%2!=0){
            char *top = pop(head);
            char *to_insert = calloc(strlen(Q[i])+strlen(top)+1,sizeof(char));
            strcat(to_insert,top);
            strcat(to_insert,Q[i]);
           
        }else{
            to_insert = Q[i];
        }
        
        push(head,to_insert);
    }

    return head;
}


void writeTowriteStackToFile(Node *head,char *fileoutput){
    Node *aux = head;

    FILE *f = fopen(fileoutput,"w");

    if(f==NULL){
        fprintf(stderr,"Errore: impossibile aprire il file.\n");
        exit(EXIT_FAILURE);
    }

    while(aux){
        fprintf(f,"%s\n",aux->value);
        aux=aux->next;
    }

    fclose(f);
}



int main(int argc,char*argv[]){
    Parametri  p = decodeParameters(argc,argv);
    int *W = readInput(p.n,strlen(p.alfabeto));
    char **Q= getStringArray(W,p.alfabeto,p.n);
    Node **head=getStack(Q,p.n);
    writeTowriteStackToFile(*head,p.file_output);
}
