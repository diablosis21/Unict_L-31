#include <stdio.h>
#define DIM 5

void printArray(int *A, size_t dim){
    for(int i =0; i<dim; i++){
        printf("%d",A[i]);
    }
}

void insectionSort(int *A, size_t dim){         //Esempio primo passo
    for(int i = 1; i<dim; i++){                 // A[i]={7,'3',4,8,2}
        int val = A[i];                         //val = A[i] = 3;
        int j = i-1;                            // j=0;
        while(j >=0 && A[j] > val){             // j=0 && 7>3;
            A[j+1] = A[j];                      //{7,3,4,8,2} -> {7,7,4,8,2}
            j--;                                // per uscire dal while e aggiornare l'indice j=0-1 -> j=-1
        }                                        
        A[j+1] = val;                           //j[-1+1]= j[0]=3 ->{3,7,4,8,2};
    }
}

int main(void){

    int A[DIM] = {7,3,4,8,2};
    printf("\n--Array non ordinato--\n");
    printArray(A,DIM);

    printf("\n\n--Array ordinato con Insection sort--\n");
    insectionSort(A,DIM);
    printArray(A,DIM);

}