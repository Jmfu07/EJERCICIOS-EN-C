/*
 * Guia: Estructuras Secuenciales - Ejercicio 9
 * Enunciado: Realizar un programa para leer una cadena de caracteres y
 * convertirlo en un entero. Mostrar resultados con sus respectivos mensajes.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int es_entero_valido(const char s[]) {
    int i = 0, digitos = 0;
    while (s[i] == ' ' || s[i] == '\t') i++;
    if (s[i] == '+' || s[i] == '-') i++;
    while (s[i] >= '0' && s[i] <= '9') {
        digitos++;
        i++;
    }
    while (s[i] == ' ' || s[i] == '\t') i++;
    return digitos > 0 && digitos <= 9 && s[i] == '\0';
}

int leer_cadena_entero(const char prompt[], char cadena[], int tam) {
    while (1) {
        int len;

        printf("%s", prompt);
        if (!fgets(cadena, tam, stdin)) {
            printf("\nError de lectura.\n");
            exit(1);
        }
        len = (int)strlen(cadena);
        while (len > 0 && (cadena[len - 1] == '\n' || cadena[len - 1] == '\r')) {
            cadena[--len] = '\0';
        }
        if (len == 0) {
            printf("La cadena no puede estar vacia.\n");
            continue;
        }
        if (!es_entero_valido(cadena)) {
            printf("La cadena debe representar un numero entero valido (hasta 9 digitos).\n");
            continue;
        }
        return atoi(cadena);
    }
}

int main(void) {
    char cadena[100];
    int numero;

    printf("=== EJERCICIO 9: CONVERTIR CADENA DE CARACTERES A ENTERO ===\n\n");
    numero = leer_cadena_entero("Ingrese una cadena numerica entera: ", cadena, (int)sizeof(cadena));

    printf("\nResultados:\n");
    printf("Cadena de caracteres leida : \"%s\"\n", cadena);
    printf("Valor convertido a entero  : %d\n\n", numero);

    system("pause");
    return 0;
}
