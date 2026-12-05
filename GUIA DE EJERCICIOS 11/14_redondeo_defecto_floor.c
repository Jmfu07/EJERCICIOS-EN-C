/*
 * Guia: Estructuras Secuenciales - Ejercicio 14
 * Enunciado: Realizar un programa en C que lea un numero real y lo redondee por
 * defecto al siguiente entero menor mas cercano. Mostrar resultados con sus
 * respectivos mensajes.
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

double leer_real(const char prompt[]) {
    char buffer[128];
    double valor;
    int i, digitos, puntos;

    while (1) {
        printf("%s", prompt);
        if (!fgets(buffer, sizeof(buffer), stdin)) {
            printf("\nError de lectura.\n");
            exit(1);
        }
        i = 0; digitos = 0; puntos = 0;
        while (buffer[i] == ' ' || buffer[i] == '\t') i++;
        if (buffer[i] == '+' || buffer[i] == '-') i++;
        while ((buffer[i] >= '0' && buffer[i] <= '9') || buffer[i] == '.' || buffer[i] == ',') {
            if (buffer[i] == '.' || buffer[i] == ',') { buffer[i] = '.'; puntos++; }
            else digitos++;
            i++;
        }
        while (buffer[i] == ' ' || buffer[i] == '\t') i++;
        if (digitos == 0 || puntos > 1 || (buffer[i] != '\n' && buffer[i] != '\r' && buffer[i] != '\0')) {
            printf("Entrada invalida. Ingrese un numero real valido.\n");
            continue;
        }
        valor = atof(buffer);
        return valor;
    }
}

int main(void) {
    double numero, redondeado;

    printf("=== EJERCICIO 14: REDONDEO POR DEFECTO (FLOOR) ===\n\n");
    numero = leer_real("Ingrese un numero real: ");
    redondeado = floor(numero);

    printf("\nResultados:\n");
    printf("Numero real ingresado                     : %.4f\n", numero);
    printf("Redondeado por defecto al entero inferior : %.0f\n\n", redondeado);

    system("pause");
    return 0;
}
