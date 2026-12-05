/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 06:
 * MATRIZ DINAMICA CON PUNTERO DOBLE (int **)
 *
 * TEORIA RAPIDA (como vive una matriz int **m de filas x cols en memoria):
 *     m -> [ ptr_fila_0 ] -> [ c0 | c1 | c2 ]
 *          [ ptr_fila_1 ] -> [ c0 | c1 | c2 ]
 *     - 'm' apunta a un arreglo de 'filas' punteros (cada uno de tipo int *).
 *     - Cada *(m + i) apunta a un bloque de 'cols' enteros (la fila i).
 *     - Por eso *(*(m + i) + j) es equivalente a m[i][j]:
 *         1) (m + i)     -> direccion del puntero de la fila i
 *         2) *(m + i)    -> direccion del primer entero de la fila i
 *         3) *(m + i)+j  -> direccion de la columna j dentro de la fila i
 *         4) *(*(m+i)+j) -> valor entero almacenado en (i, j)
 *
 * POR QUE SIRVE ESTO EN LA PRACTICA:
 *   1) Con matrices estaticas (int m[100][100]) debes fijar el tamano maximo
 *      antes de compilar y pasar siempre el numero de columnas a las funciones.
 *   2) Con (int **) el usuario elige 'filas' y 'cols' al ejecutar, la misma
 *      funcion mostrar_matriz(int **m, int f, int c) sirve para CUALQUIER
 *      tamano, y puedes liberar la memoria cuando terminas de usarla.
 * ============================================================================ */
#include "validaciones_punteros.h"

/* ----------------------------------------------------------------------------
 * Funcion: crear_matriz
 * Para que sirve: Reserva memoria dinamica para una matriz de filas x cols
 *                 inicializada en cero con calloc().
 * Por que retorna (int **):
 *   Al no conocer 'filas' ni 'cols' en tiempo de compilacion, creamos primero
 *   un vector de punteros a filas (int **) y luego cada fila (int *).
 *   Si una fila falla al reservarse, liberamos las filas ya creadas (rollback)
 *   para evitar fugas de memoria y retornamos NULL.
 * ---------------------------------------------------------------------------- */
static int **crear_matriz(int filas, int cols) {
    int **m = (int **)malloc((size_t)filas * sizeof(int *));
    int i, j;
    if (!m) return NULL;
    for (i = 0; i < filas; i++) {
        *(m + i) = (int *)calloc((size_t)cols, sizeof(int));
        if (!*(m + i)) {
            for (j = 0; j < i; j++) free(*(m + j));
            free(m);
            return NULL;
        }
    }
    return m;
}

/* ----------------------------------------------------------------------------
 * Funcion: liberar_matriz
 * Para que sirve: Libera toda la memoria de la matriz en orden inverso.
 * Por que se liberan primero las filas y luego 'm':
 *   Si hicieramos free(m) primero, perderiamos las direcciones *(m + i) de
 *   todas las filas y quedarian huerfanas en memoria (memory leak).
 * ---------------------------------------------------------------------------- */
static void liberar_matriz(int **m, int filas) {
    int i;
    if (!m) return;
    for (i = 0; i < filas; i++) free(*(m + i));
    free(m);
}

/* ----------------------------------------------------------------------------
 * Funcion: mostrar_matriz
 * Para que sirve: Imprime la matriz formateada recorriendola con punteros.
 * ---------------------------------------------------------------------------- */
static void mostrar_matriz(int **m, int filas, int cols, const char *titulo) {
    int i, j;
    printf("\n--- %s (%dx%d) ---\n", titulo, filas, cols);
    for (i = 0; i < filas; i++) {
        for (j = 0; j < cols; j++) printf("%6d ", *(*(m + i) + j));
        printf("\n");
    }
}

int main(void) {
    int f = 0, c = 0, i, j;
    int **mat = NULL, **trans = NULL;

    Iniciar();

    printf("=== PUNTEROS 06: MATRIZ DINAMICA CON PUNTERO DOBLE (int **) ===\n\n");
    leer_entero_ptr("Numero de filas [2 a 8]: ", &f, 2, 8, 1);
    leer_entero_ptr("Numero de columnas [2 a 8]: ", &c, 2, 8, 1);

    mat   = crear_matriz(f, c);
    trans = crear_matriz(c, f);
    if (!mat || !trans) {
        liberar_matriz(mat, f);
        liberar_matriz(trans, c);
        printf("Error: sin memoria disponible.\n");
        pausar_tecla();
        Finalizar();
        return 1;
    }

    for (i = 0; i < f; i++) {
        for (j = 0; j < c; j++) {
            char msg[48];
            sprintf(msg, "  M[%d][%d] (-10000 a 10000): ", i, j);
            /* (*(mat + i) + j) es la direccion exacta de M[i][j] */
            leer_entero_ptr(msg, *(mat + i) + j, -10000, 10000, 5);
            *(*(trans + j) + i) = *(*(mat + i) + j);
        }
    }

    mostrar_matriz(mat, f, c, "MATRIZ ORIGINAL");
    mostrar_matriz(trans, c, f, "MATRIZ TRANSPUESTA");

    printf("\nSuma por fila:\n");
    for (i = 0; i < f; i++) {
        int s = 0;
        for (j = 0; j < c; j++) s += *(*(mat + i) + j);
        printf("  Fila %d   : %d\n", i, s);
    }

    printf("\nSuma por columna:\n");
    for (j = 0; j < c; j++) {
        int s = 0;
        for (i = 0; i < f; i++) s += *(*(mat + i) + j);
        printf("  Columna %d: %d\n", j, s);
    }

    liberar_matriz(mat, f);
    liberar_matriz(trans, c);
    printf("\nMemoria liberada correctamente.\n\n");

    pausar_tecla();
    Finalizar();
    return 0;
}
