/*
 * Guia: Estructuras Secuenciales - Ejercicio 1
 * Enunciado: Disenar un programa en C que calcule la longitud y el area de la
 * circunferencia de radio dado, mostrando los resultados en pantalla con sus
 * mensajes respectivos (longitud = y area = ).
 */

#include <stdio.h>
#include <stdlib.h>

#define PI 3.14159265358979323846

double leer_real_positivo(const char prompt[]) {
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
        if (valor <= 0.0) {
            printf("El valor debe ser mayor que cero.\n");
            continue;
        }
        return valor;
    }
}

int main(void) {
    double radio, longitud, area;

    printf("=== EJERCICIO 1: LONGITUD Y AREA DE UNA CIRCUNFERENCIA ===\n\n");
    radio = leer_real_positivo("Ingrese el radio de la circunferencia: ");

    longitud = 2.0 * PI * radio;
    area = PI * radio * radio;

    printf("\nResultados:\n");
    printf("Radio ingresado : %.2f\n", radio);
    printf("longitud = %.4f\n", longitud);
    printf("area = %.4f\n\n", area);

    system("pause");
    return 0;
}
