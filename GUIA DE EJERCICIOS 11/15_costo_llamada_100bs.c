/*
 * Guia: Estructuras Secuenciales - Ejercicio 15
 * Enunciado: Ingrese por teclado los siguientes datos producto de una llamada
 * telefonica: nombre, numero de telefono, cantidad de minutos de la llamada con
 * un valor entero. Se pide calcular el costo de la llamada telefonica teniendo
 * en cuenta que el costo por minuto es de 100 bolivares soberanos. Imprimir el
 * nombre de la persona como el costo de la llamada respectiva.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

void leer_cadena_no_vacia(const char prompt[], char destino[], int tam) {
    while (1) {
        int i, len;
        int tiene_texto = 0;

        printf("%s", prompt);
        if (!fgets(destino, (int)tam, stdin)) {
            printf("\nError de lectura.\n");
            exit(1);
        }
        len = (int)strlen(destino);
        while (len > 0 && (destino[len - 1] == '\n' || destino[len - 1] == '\r')) {
            destino[--len] = '\0';
        }
        for (i = 0; i < len; i++) {
            if (!isspace((unsigned char)destino[i])) {
                tiene_texto = 1;
                break;
            }
        }
        if (!tiene_texto) {
            printf("Este campo no puede estar vacio.\n");
            continue;
        }
        return;
    }
}

void leer_telefono(const char prompt[], char destino[], int tam) {
    while (1) {
        int i, len;
        int valido = 1, digitos = 0;

        leer_cadena_no_vacia(prompt, destino, tam);
        len = (int)strlen(destino);
        for (i = 0; i < len; i++) {
            unsigned char c = (unsigned char)destino[i];
            if (isdigit(c)) {
                digitos++;
            } else if (c != '-' && c != '+' && c != ' ') {
                valido = 0;
                break;
            }
        }
        if (!valido || digitos < 7) {
            printf("Ingrese un numero de telefono valido (al menos 7 digitos).\n");
            continue;
        }
        return;
    }
}

int leer_entero_positivo(const char prompt[]) {
    char buffer[128];
    long valor;
    int i, digitos;

    while (1) {
        printf("%s", prompt);
        if (!fgets(buffer, sizeof(buffer), stdin)) {
            printf("\nError de lectura.\n");
            exit(1);
        }
        i = 0; digitos = 0;
        while (buffer[i] == ' ' || buffer[i] == '\t') i++;
        if (buffer[i] == '+' || buffer[i] == '-') i++;
        while (buffer[i] >= '0' && buffer[i] <= '9') {
            digitos++;
            i++;
        }
        while (buffer[i] == ' ' || buffer[i] == '\t') i++;
        if (digitos == 0 || digitos > 9 || (buffer[i] != '\n' && buffer[i] != '\r' && buffer[i] != '\0')) {
            printf("Entrada invalida. Ingrese una cantidad entera de minutos.\n");
            continue;
        }
        valor = atol(buffer);
        if (valor <= 0 || valor > 100000000L) {
            printf("La cantidad de minutos debe estar entre 1 y 100000000.\n");
            continue;
        }
        return (int)valor;
    }
}

int main(void) {
    char nombre[100];
    char telefono[40];
    int minutos;
    long long costo;

    printf("=== EJERCICIO 15: COSTO DE LLAMADA TELEFONICA (100 Bs.S/min) ===\n\n");
    leer_cadena_no_vacia("Ingrese el nombre de la persona: ", nombre, sizeof(nombre));
    leer_telefono("Ingrese el numero de telefono: ", telefono, sizeof(telefono));
    minutos = leer_entero_positivo("Ingrese la cantidad de minutos de la llamada (entero): ");

    costo = (long long)minutos * 100LL;

    printf("\n=== FACTURA DE LLAMADA ===\n");
    printf("Cliente            : %s\n", nombre);
    printf("Numero de telefono : %s\n", telefono);
    printf("Duracion           : %d minuto(s)\n", minutos);
    printf("Costo de la llamada: %lld Bolivares Soberanos\n\n", costo);

    system("pause");
    return 0;
}
