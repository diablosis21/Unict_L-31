#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <stdbool.h>

struct parametri {
    char* input_filename;
    char* output_filename;
};

struct parametri decodeParameters(int argc, char *argv[]) {
    struct parametri p;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s input_filename.csv\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    p.input_filename = argv[1];

    if (strcmp(p.input_filename + strlen(p.input_filename) - 4, ".csv") != 0) {
        fprintf(stderr, "Error: file must have .csv extension.\n");
        exit(EXIT_FAILURE);
    }

    return p;
}

void printParameters(struct parametri p) {
    printf("input_filename = %s\n", p.input_filename);
    puts("\n");
}

FILE *openFile(const char *filename, const char* modes) {
    FILE *fp = fopen(filename, modes);
    if (fp == NULL) {
        fprintf(stderr, "Error: cannot open file %s.\n", filename);
        exit(EXIT_FAILURE);
    }
    return fp;
}

void readHeader(FILE *fp, int* n, int* m) {
    fscanf(fp, "%d,%d", n, m);
}

short ***readFile(FILE *fp, int n, int m) {
    short ***X = (short***) malloc(n * sizeof(short **));
    for (int i = 0; i < n; i++) {
        X[i] = (short**) malloc(m * sizeof(short*));
        for (int j = 0; j < m; j++) {
            X[i][j] = malloc(sizeof(short));
            fscanf(fp, "%hu,", X[i][j]);
        }
    }
    return X;
}

void printMatrix(FILE *fp, short ***X, int n, int m, char* c) {
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < m; j++) {
            if (X[i][j])
                fprintf(fp, "%4d", *X[i][j]);
            else
                fprintf(fp, "%4s",c);
        }
        fprintf(fp,"\n");
    }
}

short* getArray(short ***X, int n, int m) {
    short *Y = (short*) calloc(n, sizeof(short));
    for (int i = 0; i < n; i++) { //righe
        bool init = false;
        for (int j=0; j<m; j++) {
            if(X[i][j]) {
                if(!init) {
                    Y[i]=*X[i][j];
                    init = true;
                }
                if(Y[i]<*X[i][j])
                    Y[i]=*X[i][j];
            }
        }
    }
    return Y;
}

void printArray(short *array, int n) {
    for(int i=0; i<n; i++) {
        printf("%2d ", array[i]);
    }
    puts("\n");
}

void bubblesort(short v[], int n){
    int i, k;
    int temp;
    for (i = 0; i < n - 1; i++)
    {
        for (k = 0; k < n - 1 - i; k++)
        {
            if (v[k] < v[k + 1])
            {
                temp = v[k];
                v[k] = v[k + 1];
                v[k + 1] = temp;
            }
        }
    }
}

void processX(short ***X, short *Y, int n, int m) {
    
    for(int i=0; i<n; i++) {
        double val = ((double)Y[i])/2+1;
        for (int j=0; j<m; j++) {
            if(X[i][j] && *X[i][j]>val) {
                X[i][j] = NULL;
            }
        }
    }
}

int main(int argc, char *argv[]) {
    struct parametri p = decodeParameters(argc, argv);
    
    printf("======A Stampa Parametri======\n");
    printParameters(p);

    int n, m;

    FILE *fp = openFile(p.input_filename,"r");

    readHeader(fp, &n, &m);

    printf("======B Valori n e m======\nn=%d m=%d\n\n", n, m);
    
    short ***X = readFile(fp, n, m);
    fclose(fp);
    printf("======B Matrice X======\n");
    printMatrix(stdout, X, n, m, "");

    short *Y = getArray(X, n, m);
    printf("======C Array Y======\n");
    printArray(Y, n);

    bubblesort(Y, n);
    printf("======C Array Y Ordinato======\n");
    printArray(Y, n);

    processX(X, Y, n, m);
    printf("======D Matrice X modificata======\n");
    printMatrix(stdout, X, n, m, "*");

    printf("======E Stampa su standard error======\n");

    printMatrix(stderr, X, n, m, "-");
}
