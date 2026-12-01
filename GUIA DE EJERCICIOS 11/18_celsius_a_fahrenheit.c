/*
 * Guia: Estructuras Secuenciales - Ejercicio 18
 * Enunciado: Escribir un programa en C que me permita leer un numero decimal que
 * representa una cantidad de grados Celsius y convierta dicho valor a la cantidad
 * equivalente en grados Fahrenheit. La salida del programa puede ser de la forma
 * siguiente: 100 grados Celsius son 212 grados Fahrenheit.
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
            printf("Entrada invalida. Ingrese un numero decimal valido.\n");
            continue;
        }
        valor = atof(buffer);
        return valor;
    }
}

int main(void) {
    double celsius, fahrenheit;

    printf("=== EJERCICIO 18: CONVERSION DE GRADOS CELSIUS A FAHRENHEIT ===\n\n");
    celsius = leer_real("Ingrese la temperatura en grados Celsius: ");

    fahrenheit = (9.0 / 5.0) * celsius + 32.0;

    printf("\nResultado:\n");
    printf("%.2f grados Celsius son %.2f grados Fahrenheit\n\n", celsius, fahrenheit);

    system("pause");
    return 0;
}
