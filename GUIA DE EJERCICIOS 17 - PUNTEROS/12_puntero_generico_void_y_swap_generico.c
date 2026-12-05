/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 12:
 * PUNTERO GENERICO (void *):
 *
 * TEORIA RAPIDA:
 *   - Un (void *) guarda una direccion de memoria SIN saber que tipo de dato
 *     hay alli (puede apuntar a un int, un double, un char o un struct).
 *   - Por eso NO puedes hacer (*p) ni (p + 1) directamente: el compilador no
 *     sabe cuantos bytes leer o saltar.
 *   - Antes de leer o escribir debes convertirlo (cast): *(int *)p, *(double *)p
 *     o copiar bytes crudos con memcpy() indicando el tamano 'sizeof'.
 *
 * EJEMPLO EN LA VIDA REAL:
 *   malloc(), calloc(), realloc(), memcpy() y qsort() usan (void *) para
 *   funcionar con CUALQUIER tipo de dato en C.
 *
 * EJERCICIO PRACTICO:
 *   1) Implementar swap_generico(void *a, void *b, size_t tam) capaz de
 *      intercambiar enteros, decimales o caracteres con UNA sola funcion.
 *   2) Implementar mostrar_dato(const void *ptr, char tipo) usando cast.
 * ============================================================================ */
#include "validaciones_punteros.h"

/* ----------------------------------------------------------------------------
 * Funcion: swap_generico
 * Para que sirve: Intercambia dos variables de CUALQUIER tipo (int, double,
 *                 char, struct...) copiando sus bytes crudos.
 * Por que usa (void *a, void *b, size_t tam):
 *   - (void *) acepta la direccion de cualquier variable (&x, &d, &c).
 *   - Como no sabemos el tipo, recibimos 'tam' (sizeof del tipo) y reservamos
 *     un bufer temporal de 'tam' bytes para intercambiarlos con memcpy().
 * ---------------------------------------------------------------------------- */
static int swap_generico(void *a, void *b, size_t tam) {
    void *tmp = malloc(tam);
    if (!tmp) return 0;
    memcpy(tmp, a, tam);
    memcpy(a, b, tam);
    memcpy(b, tmp, tam);
    free(tmp);
    return 1;
}

/* ----------------------------------------------------------------------------
 * Funcion: mostrar_dato
 * Para que sirve: Imprime el valor apuntado por un (const void *) segun una
 *                 etiqueta de tipo ('i' = int, 'd' = double, 'c' = char).
 * Como funciona el cast:
 *   - (const int *)ptr convierte la direccion generica a puntero a entero.
 *   - El '*' de afuera (*(const int *)ptr) lee el entero almacenado alli.
 * ---------------------------------------------------------------------------- */
static void mostrar_dato(const char *etiqueta, const void *ptr, char tipo) {
    printf("  %-14s (dir %p) = ", etiqueta, ptr);
    if (tipo == 'i')      printf("%d\n",   *(const int *)ptr);
    else if (tipo == 'd') printf("%.2f\n", *(const double *)ptr);
    else if (tipo == 'c') printf("'%c'\n", *(const char *)ptr);
}

int main(void) {
    int a = 0, b = 0;
    double x = 0.0, y = 0.0;
    char s1[8], s2[8];

    Iniciar();

    printf("=== PUNTEROS 12: PUNTERO GENERICO (void *) ===\n\n");
    printf("1) Intercambio generico de ENTEROS (sizeof(int) = %u bytes):\n", (unsigned)sizeof(int));
    leer_entero_ptr("   Entero A [-99999 a 99999]: ", &a, -99999, 99999, 5);
    leer_entero_ptr("   Entero B [-99999 a 99999]: ", &b, -99999, 99999, 5);
    mostrar_dato("Antes A", &a, 'i');
    mostrar_dato("Antes B", &b, 'i');
    swap_generico(&a, &b, sizeof(int));
    mostrar_dato("Despues A", &a, 'i');
    mostrar_dato("Despues B", &b, 'i');

    printf("\n2) Misma funcion swap_generico con DECIMALES (sizeof(double) = %u bytes):\n", (unsigned)sizeof(double));
    leer_double_ptr("   Decimal X [-9999 a 9999]: ", &x, -9999.0, 9999.0, 6);
    leer_double_ptr("   Decimal Y [-9999 a 9999]: ", &y, -9999.0, 9999.0, 6);
    swap_generico(&x, &y, sizeof(double));
    mostrar_dato("Despues X", &x, 'd');
    mostrar_dato("Despues Y", &y, 'd');

    printf("\n3) Misma funcion swap_generico con CARACTERES (sizeof(char) = %u byte):\n", (unsigned)sizeof(char));
    leer_cadena_ptr("   Letra 1 [1 letra]: ", s1, 1, 1, VP_LETRAS);
    leer_cadena_ptr("   Letra 2 [1 letra]: ", s2, 1, 1, VP_LETRAS);
    swap_generico(&s1[0], &s2[0], sizeof(char));
    mostrar_dato("Despues L1", &s1[0], 'c');
    mostrar_dato("Despues L2", &s2[0], 'c');

    printf("\n");
    pausar_tecla();
    Finalizar();
    return 0;
}
