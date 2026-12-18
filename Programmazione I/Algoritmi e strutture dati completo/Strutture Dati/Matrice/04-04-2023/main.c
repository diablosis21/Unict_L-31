#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

typedef struct{
    char *input_file;
    int n;
    int m;
}Parameters;

Parameters decodeParameters(int argc,char *argv[]){
    Parameters p;

    if(argc!=4){
        fprintf(stderr,"Errore: parametri errati.\n");
        exit(EXIT_FAILURE);
    }

    char *endptr;

    p.n = (int) strtol(argv[1],&endptr,10);

    if(*endptr){
        fprintf(stderr,"Errore: il parametro n deve essere un intero.\n");
        exit(EXIT_FAILURE);
    }

    p.m = (int) strtol(argv[2],&endptr,10);

    if(p.n<3 || p.n>7 || p.m<3 || p.m>7){
        fprintf(stderr,"Errore i parametri n e m deve essere compreso tra 3 e 7.\n");
        exit(EXIT_FAILURE);
    }

    p.input_file = argv[3];

    if(strcmp(p.input_file+strlen(p.input_file)-4,".txt")!=0){
        fprintf(stderr,"Errore: L'estensione deve essere di tipo txt.\n");
        exit(EXIT_FAILURE);
    }

    return p;

}

FILE* openFile(const char *filename,const char *modes){
    FILE *f= fopen(filename,modes);

    if(f==NULL){
        fprintf(stderr,"Errore: impossibile aprire il file.\n");
        exit(EXIT_FAILURE);
    }

    return f;
}


double** readFile(FILE *f, int n, int m){
    double **X = (double**) malloc(n * sizeof(double*));
    for(int i=0; i<n; i++){
        X[i] = (double*) malloc(m * sizeof(double));
        for(int j=0; j<m; j++){
            fscanf(f,"%lf,",&X[i][j]);
        }
    }

    return X;
}

void printMatrix(double **X, int n, int m){
    for(int i=0; i<n; i++){
        for(int j=0; j<m; j++){
            printf("%5.2f",X[i][j]);
        }
        printf("\n");
    }
}

int *getArray(double **X,int n, int m){
    int *Y = calloc(n,sizeof(int));

    
    for(int i=0; i<n; i++){
        double q =0;
        double min = X[i][0];
        double max = min;

        for(int j=0; j<m; j++){
            q+= X[i][j];
            if(X[i][j]<min){
                min = X[i][j];
            }
            if(X[i][j]>max){
                max = X[i][j];
            }
        }

        q = q/m;

        float a = q - (max-min) * 0.3;
        float b = q + (max-min) * 0.3;

        Y[i]=0;

        for(int j=0; j<m; j++){
            if(X[i][j]>a && X[i][j]<b){
                Y[i]+=1;
            }
        }


    }

    return Y;
}

void printArray(int *Y, int n){
    for(int i=0; i<n; i++){
        printf("%d ",Y[i]);
    }
}


void insertionSort(int *Y, int n){
    for(int i=1; i<n; i++){
        int j= i-1;
        int val = Y[i];

        while(j>=0 && Y[j]>val){
            Y[j+1] = Y[j];
            j--;
        }

        Y[j+1] = val;
    }
}


int *getCumulative(int *Y, int n){
    int *Z = (int*) malloc(n * sizeof(int));
    Z[0]=Y[0];
    for(int i=1; i<n; i++){
        Z[i]= Z[i-1] + Y[i];
    }

    return Z;
}



int main(int argc,char *argv[]){
    Parameters p= decodeParameters(argc,argv);
    printf("======Stampa Parametri======\n");
    printf("n = %d\nm = %d\nfilename = %s\n",p.n,p.m,p.input_file);

    FILE *f = openFile(p.input_file,"r");
    double **X = readFile(f,p.n,p.m);
    printMatrix(X,p.n,p.m);

    int *Y = getArray(X,p.n,p.m);
    printf("======Stampa Y======\n");
    printArray(Y,p.n);
    printf("\n======Stampa Y ordinato======\n");
    insertionSort(Y,p.n);
    printArray(Y,p.n);

    int *Z = getCumulative(Y,p.n);
    printf("\n======Stampa Z======\n");
    printArray(Z,p.n);
    



}