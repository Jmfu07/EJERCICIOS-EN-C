/*
 * Guia: Estructuras Secuenciales - Ejercicio 4
 * Enunciado: Disenar un programa en C que calcule la suma, la resta y la
 * multiplicacion, ingresando por teclado dos numeros reales, imprima resultados
 * con sus mensajes respectivos.
 */

#include <stdio.h>
#include <stdlib.h>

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
    double num1, num2, suma, resta, multiplicacion;

    printf("=== EJERCICIO 4: SUMA, RESTA Y MULTIPLICACION DE DOS REALES ===\n\n");
    num1 = leer_real("Ingrese el primer numero real: ");
    num2 = leer_real("Ingrese el segundo numero real: ");

    suma = num1 + num2;
    resta = num1 - num2;
    multiplicacion = num1 * num2;

    printf("\nResultados:\n");
    printf("Suma           (%.2f + %.2f) = %.2f\n", num1, num2, suma);
    printf("Resta          (%.2f - %.2f) = %.2f\n", num1, num2, resta);
    printf("Multiplicacion (%.2f * %.2f) = %.2f\n\n", num1, num2, multiplicacion);

    system("pause");
    return 0;
}
