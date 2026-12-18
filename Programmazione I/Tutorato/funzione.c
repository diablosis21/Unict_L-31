#include <stdio.h>


void valore(int x){
    x++;
    printf("\n\nDentro la funzione valore: %d\n\n",x);
}

void Riferimento(int *x){
    (*x)+=5;
}

int main(void){
    int x;

    printf("Inserisci il valore.\n");
    scanf("%d",&x);
    valore(x);

    Riferimento(&x);
    printf("\n\n");
    printf("Dentro il main (X originale) = %d\n\n",x);



}