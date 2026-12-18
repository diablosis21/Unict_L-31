#include <stdio.h>
#include <string.h>
#include <stdlib.h>


unsigned int get_random() {
    static unsigned int m_w = 123456;  
    static unsigned int m_z = 789123;  

    m_z = 36969 * (m_z & 65535) + (m_z >> 16);
    m_w = 18000 * (m_w & 65535) + (m_w >> 16);

    return (m_z << 16) + m_w;  
}



typedef struct{
    int N;
    char w;
}Parametri;

struct node{
    char data[20];
    struct node *next;
};

typedef struct node Node;

void insertHead(Node **head, char *string){
    if(*head==NULL){
        *head=malloc(sizeof(Node));
       strcpy((*head)->data,string);
        (*head)->next=NULL;
    }else{
        Node *newnode=malloc(sizeof(Node));
        strcpy(newnode->data,string);
        newnode->next= *head;
        *head=newnode;
    }
}

void insertString(Node **head, char *string){
    if(*head==NULL){
        insertHead(head,string);
        return;    
    }

    Node *prev= NULL;
    Node *ptr= *head;

    while(ptr&& strcmp(ptr->data,string)<0){
        prev = ptr;
        ptr = ptr->next;
    }

    if(prev==NULL){
        insertHead(head,string);
        return;           
    }

    Node *newnode=malloc(sizeof(Node));
    strcpy(newnode->data,string);
    prev->next=newnode;
    newnode->next=ptr;
}

void printList(Node *head){
    Node *current = head;

    while(current){
        printf("%s\n",current->data);
        current=current->next;
    }
}

Parametri readInput(int argc,char *argv[]){
    Parametri p;

    if(argc !=3){
        fprintf(stderr,"Errore inserimento Parametri.\n");
        exit(EXIT_FAILURE);
    }

    p.N = atoi(argv[1]);

    if(p.N < 10 || p.N >20){
        fprintf(stderr,"Errore N intero deve essere compreso tra 10 e 20");
        exit(EXIT_FAILURE);
    }

    if(strlen(argv[2]) != 1){
        fprintf(stderr, "Il terzo parametro deve essere un carattere singolo\n");
        exit(-1);
    }

    p.w=argv[2][0];

    return p;
}

char* genString(int len,const char range[2]){
    char *s=calloc(len,sizeof(char));

    for(int i=0; i<len; i++){
        s[i]=get_random() % (range[1]-range[0]+1)+range[0];
    }

    return s;
}

Node *genList(int N){
    Node *head =malloc(sizeof(Node));
    head = NULL;

    char range[2]={'a','z'};
    char *tmp = NULL;

    for(int i=0; i<N; i++){
        int L= get_random() % (15-5+1)+5;
        tmp = genString(L,range);
        insertString(&head,tmp);

        free(tmp);
    }

    return head;
}

void printOcc(Node *head, char w){
    Node *tmp=head;
    int count = 0;

    while(tmp){
        char *s= tmp->data;

        for(int i=0; i<strlen(s); i++){
            if(s[i]==w){
                count++;
            }
        }

        tmp=tmp->next;
    }

    printf("\nIl numero di occorenze di %c e': %d\n",w,count);
}

int main(int argc,char *argv[]){
    Parametri p=readInput(argc,argv);
    Node *head=genList(p.N);
    printList(head);
    printOcc(head,p.w);
}