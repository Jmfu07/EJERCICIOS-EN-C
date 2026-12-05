/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 15:
 * MATRICES ESTATICAS CON PUNTERO A FILA (int (*p)[COLS]) Y RECORRIDO LINEAL
 *
 * TEORIA RAPIDA (clave para entender matrices y punteros en C):
 *   Una matriz estatica  int mat[3][4];  vive en memoria como 12 enteros
 *   SEGUIDOS (fila 0 completa, luego fila 1, luego fila 2).
 *
 *   Hay DOS formas de apuntar a una matriz estatica:
 *     1) Puntero a fila:   int (*pf)[4] = mat;
 *        - Al hacer (pf + 1), salta una FILA COMPLETA (4 * sizeof(int) bytes).
 *        - *(*(pf + f) + c) accede a mat[f][c].
 *     2) Puntero lineal:   const int *p = &mat[0][0];
 *        - Recorre los (FILAS * COLS) elementos de corrido con un solo ciclo
 *          (p++), ideal para buscar el maximo, minimo o suma total rapido.
 *
 * EJERCICIO PRACTICO (clasico de la guia de matrices, resuelto con punteros):
 *   Dada una matriz cuadrada 3x3:
 *     - Cargarla con puntero a fila int (*)[3].
 *     - Calcular la suma de ambas diagonales usando puntero a fila.
 *     - Hallar el valor maximo y su posicion (fila, columna) con un solo
 *       puntero lineal, devolviendo (f_max, c_max) por referencia.
 * ============================================================================ */
#include "validaciones_punteros.h"

#define DIM 3

/* ----------------------------------------------------------------------------
 * Funcion: cargar_matriz_3x3
 * Para que sirve: Lee los 9 valores de la matriz validados tecla por tecla.
 * Por que recibe (int (*m)[DIM]):
 *   Cuando pasas 'int mat[3][3]' a una funcion, decae a un "puntero a fila
 *   de 3 enteros": int (*m)[3]. Esto permite avanzar por filas con (m + f)
 *   y por columnas con (*(m + f) + c).
 * ---------------------------------------------------------------------------- */
static void cargar_matriz_3x3(int (*m)[DIM], int filas) {
    int f, c;
    for (f = 0; f < filas; f++) {
        for (c = 0; c < DIM; c++) {
            char msg[44];
            sprintf(msg, "  M[%d][%d] (-9999 a 9999): ", f, c);
            leer_entero_ptr(msg, *(m + f) + c, -9999, 9999, 4);
        }
    }
}

/* Imprime la matriz usando puntero a fila de solo lectura: const int (*m)[DIM]. */
static void mostrar_matriz_3x3(const int (*m)[DIM], int filas) {
    int f, c;
    printf("\n--- MATRIZ %dx%d ---\n", filas, DIM);
    for (f = 0; f < filas; f++) {
        for (c = 0; c < DIM; c++) printf("%6d ", *(*(m + f) + c));
        printf("\n");
    }
}

/* ----------------------------------------------------------------------------
 * Funcion: sumar_diagonales_ptr
 * Para que sirve: Calcula la suma de la diagonal principal y secundaria.
 * Por que usa puntero a fila + dos punteros de salida:
 *   - *(m + i) es la fila i; sumarle 'i' da la diagonal principal y sumarle
 *     '(DIM - 1 - i)' da la secundaria.
 *   - Devuelve ambos resultados en *s_prin y *s_sec.
 * ---------------------------------------------------------------------------- */
static void sumar_diagonales_ptr(const int (*m)[DIM], int *s_prin, int *s_sec) {
    int i;
    *s_prin = 0;
    *s_sec  = 0;
    for (i = 0; i < DIM; i++) {
        *s_prin += *(*(m + i) + i);
        *s_sec  += *(*(m + i) + (DIM - 1 - i));
    }
}

/* ----------------------------------------------------------------------------
 * Funcion: buscar_maximo_lineal
 * Para que sirve: Encuentra el mayor elemento de toda la matriz y devuelve
 *                 su fila y columna exactas.
 * Como funciona el puntero lineal:
 *   Como una matriz estatica es memoria 100% contigua, 'base = &m[0][0]' nos
 *   deja recorrer los 9 enteros con UN solo ciclo. Al hallar el maximo en 'pos',
 *   el desplazamiento 'offset = pos - base' cumple:
 *       fila = offset / DIM   y   columna = offset % DIM
 * ---------------------------------------------------------------------------- */
static int buscar_maximo_lineal(const int *base, int filas, int cols, int *f_max, int *c_max) {
    const int *p = base;
    const int *fin = base + (filas * cols);
    const int *max_p = base;
    int offset;

    for (p = base + 1; p < fin; p++) {
        if (*p > *max_p) max_p = p;
    }
    offset = (int)(max_p - base);
    *f_max = offset / cols;
    *c_max = offset % cols;
    return *max_p;
}

int main(void) {
    int mat[DIM][DIM];
    int s_prin = 0, s_sec = 0, f_max = 0, c_max = 0, maximo;

    Iniciar();

    printf("=== PUNTEROS 15: MATRIZ ESTATICA CON PUNTERO A FILA Y PUNTERO LINEAL ===\n\n");
    cargar_matriz_3x3(mat, DIM);
    mostrar_matriz_3x3(mat, DIM);

    sumar_diagonales_ptr(mat, &s_prin, &s_sec);
    printf("\nDiagonal principal : %d\n", s_prin);
    printf("Diagonal secundaria: %d\n", s_sec);

    maximo = buscar_maximo_lineal(&mat[0][0], DIM, DIM, &f_max, &c_max);
    printf("Valor maximo       : %d en la posicion [%d][%d]\n\n", maximo, f_max, c_max);

    pausar_tecla();
    Finalizar();
    return 0;
}
