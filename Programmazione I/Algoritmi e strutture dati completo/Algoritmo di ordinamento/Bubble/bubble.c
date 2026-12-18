#include <stdio.h>
#define DIM 5


void printArray(int *A, size_t dim){
    for(int i =0; i<dim; i++){
        printf("%d",A[i]);
    }
}

void bubbleSort(int *A, size_t dim){
    for(int pass = 0; pass<dim-1; pass++){
        for(int i = 0; i<dim-1-pass; i++){

            if(A[i] > A[i+1]){
                int hold = A[i];
                A[i] = A[i+1];
                A[i+1] = hold;
            }
        }
    }
}

int main(void){

    int A[DIM] = {7,3,4,8,2};
    printf("\n--Array non ordinato--\n");
    printArray(A,DIM);

    printf("\n\n--Array ordinato con bubble sort--\n");
    bubbleSort(A,DIM);
    printArray(A,DIM);

}