#include <stdio.h>
#define DIM 5

void printArray(int *A, size_t dim){
    for(int i =0; i<dim; i++){
        printf("%d",A[i]);
    }
}

void selectionSort(int *A, size_t dim){
    for(int pass = 0; pass<dim-1; pass++){
        int idx_min = pass;
        for(int i = pass+1; i<dim; i++){
            if(A[i] < A[idx_min]){
                idx_min = i;
            }
        }

        int hold = A[pass];
        A[pass] = A[idx_min];
        A[idx_min] = hold;
    }
}

int main(void){

    int A[DIM] = {7,3,4,8,2};
    printf("\n--Array non ordinato--\n");
    printArray(A,DIM);

    printf("\n\n--Array ordinato con Selection sort--\n");
    selectionSort(A,DIM);
    printArray(A,DIM);

}