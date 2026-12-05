/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 14:
 * ARREGLO DE PUNTEROS A CADENAS (char *nombres[])
 *
 * TEORIA RAPIDA:
 *   Diferencia entre una matriz de caracteres y un arreglo de punteros:
 *     - char mat[10][50]   -> reserva siempre 50 bytes por nombre, aunque el
 *                             nombre sea "Ana" (desperdicia 46 bytes). Ademas,
 *                             ordenar exige copiar 50 bytes con strcpy().
 *     - char *nombres[10]  -> guarda solo 10 punteros. Cada uno apunta a un
 *                             bloque exacto (strlen + 1 bytes). Para ordenar,
 *                             solo intercambiamos DOS DIRECCIONES (8 bytes),
 *                             sin mover ni una sola letra en memoria.
 *
 * EJERCICIO PRACTICO:
 *   Leer N nombres de personas, almacenarlos en un arreglo de punteros
 *   dinamicos (char **) y ordenarlos alfabeticamente intercambiando punteros.
 * ============================================================================ */
#include "validaciones_punteros.h"

/* ----------------------------------------------------------------------------
 * Funcion: ordenar_punteros_cadenas
 * Para que sirve: Ordena alfabeticamente las cadenas de menor a mayor (A -> Z).
 * Por que es tan rapido con (char **lista):
 *   *(lista + j) es un puntero (char *) a un nombre.
 *   Cuando comparamos con strcmp(), si estan desordenados NO usamos strcpy():
 *   simplemente intercambiamos los dos punteros (char *tmp = ...).
 * ---------------------------------------------------------------------------- */
static void ordenar_punteros_cadenas(char **lista, int n) {
    int i, j;
    for (i = 0; i < n - 1; i++) {
        for (j = 0; j < n - 1 - i; j++) {
            if (strcmp(*(lista + j), *(lista + j + 1)) > 0) {
                char *tmp = *(lista + j);
                *(lista + j) = *(lista + j + 1);
                *(lista + j + 1) = tmp;
            }
        }
    }
}

/* Imprime cada nombre junto con la direccion de memoria donde vive su texto. */
static void mostrar_nombres(char * const *lista, int n, const char *titulo) {
    int i;
    printf("\n--- %s ---\n", titulo);
    for (i = 0; i < n; i++) {
        printf("  %2d) %-28s (texto en %p)\n", i + 1, *(lista + i), (const void *)*(lista + i));
    }
}

int main(void) {
    char **nombres = NULL;
    char buf[VP_TAM_BUF];
    int n = 0, i;

    Iniciar();

    printf("=== PUNTEROS 14: ARREGLO DE PUNTEROS A CADENAS (char **) ===\n\n");
    leer_entero_ptr("Cantidad de nombres [2 a 15]: ", &n, 2, 15, 2);

    /* Reservamos 'n' punteros (char *), inicializados en NULL con calloc */
    nombres = (char **)calloc((size_t)n, sizeof(char *));
    if (!nombres) {
        printf("Error: sin memoria.\n");
        pausar_tecla();
        Finalizar();
        return 1;
    }

    for (i = 0; i < n; i++) {
        char msg[44];
        size_t len;
        sprintf(msg, "  Nombre %d [2 a 30 letras]: ", i + 1);
        leer_cadena_ptr(msg, buf, 2, 30, VP_TEXTO);

        len = strlen(buf);
        /* Reservamos el tamano EXACTO de este nombre (+1 para el '\0') */
        *(nombres + i) = (char *)malloc(len + 1);
        if (!*(nombres + i)) {
            int j;
            for (j = 0; j < i; j++) free(*(nombres + j));
            free(nombres);
            printf("Error: sin memoria.\n");
            pausar_tecla();
            Finalizar();
            return 1;
        }
        memcpy(*(nombres + i), buf, len + 1);
    }

    mostrar_nombres(nombres, n, "ORDEN DE INGRESO");
    ordenar_punteros_cadenas(nombres, n);
    /* Nota como las direcciones (texto en 0x...) NO cambiaron de sitio:
     * solo cambio el orden de los punteros que apuntan a ellas. */
    mostrar_nombres(nombres, n, "ORDEN ALFABETICO (solo se intercambiaron punteros)");

    for (i = 0; i < n; i++) free(*(nombres + i));
    free(nombres);
    printf("\nMemoria liberada correctamente.\n\n");

    pausar_tecla();
    Finalizar();
    return 0;
}
