// Intercambie el valor de 2 variables utilizando punteros a funcion 
#include <stdio.h>
#include <conio.h>
// intercambo de valores 
void intercambia (int *x, int *y);
main(){

int v=3, c=6;
printf("v = %d c=%d \n", v, c);
intercambia (&v,&c);
printf("v = %d c=%d \n", v, c);
}

void intercambia(int *x, int *y)
{
int z;
z=*x;
*x=*y;
*y=z;
}


