/*
 * Guia: Estructuras Secuenciales - Ejercicio 10
 * Enunciado: Realizar un programa en C para leer una cadena de caracteres y
 * convertirla en un entero largo. Mostrar resultados con sus respectivos mensajes.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int es_entero_largo_valido(const char s[]) {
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

long leer_cadena_entero_largo(const char prompt[], char cadena[], int tam) {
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
        if (!es_entero_largo_valido(cadena)) {
            printf("La cadena debe representar un numero entero largo valido (hasta 9 digitos).\n");
            continue;
        }
        return atol(cadena);
    }
}

int main(void) {
    char cadena[100];
    long numero_largo;

    printf("=== EJERCICIO 10: CONVERTIR CADENA DE CARACTERES A ENTERO LARGO ===\n\n");
    numero_largo = leer_cadena_entero_largo("Ingrese una cadena numerica para convertir a entero largo: ",
                                            cadena, (int)sizeof(cadena));

    printf("\nResultados:\n");
    printf("Cadena de caracteres leida      : \"%s\"\n", cadena);
    printf("Valor convertido a entero largo : %ld\n\n", numero_largo);

    system("pause");
    return 0;
}
