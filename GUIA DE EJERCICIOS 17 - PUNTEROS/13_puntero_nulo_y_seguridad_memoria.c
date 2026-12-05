/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 13:
 * PUNTERO NULO (NULL), DANGLING POINTERS Y FILTRO DINAMICO DE ARREGLOS
 *
 * TEORIA RAPIDA:
 *   - NULL significa "este puntero NO apunta a ningun casillero valido".
 *   - Error clasico #1: llamar free(p) libera la memoria, pero 'p' SIGUE
 *     guardando la direccion vieja (eso se llama "puntero colgante" o
 *     dangling pointer). Si lo usas de nuevo, el programa falla o corrompe datos.
 *   - Solucion profesional: escribir liberar_seguro(&p) con puntero doble
 *     (int **p) para liberar Y dejar el puntero del llamador en NULL.
 *
 * EJERCICIO PRACTICO (clasico de la guia, resuelto rapido con punteros):
 *   Leer N numeros y filtrar en un NUEVO arreglo dinamico solo los pares
 *   (o devolver NULL si no hubo ningun numero par), mostrando como manejar
 *   de forma segura el caso NULL y la liberacion con liberar_seguro().
 * ============================================================================ */
#include "validaciones_punteros.h"

/* ----------------------------------------------------------------------------
 * Funcion: liberar_seguro
 * Para que sirve: Libera la memoria apuntada por *ptr y pone *ptr = NULL.
 * Por que usa puntero doble (int **ptr):
 *   Si recibiera (int *ptr), poner ptr = NULL solo cambiaria la copia local
 *   y el puntero original en main() seguiria colgando hacia memoria liberada.
 *   Con (int **ptr), modificamos el puntero real de main().
 * ---------------------------------------------------------------------------- */
static void liberar_seguro(int **ptr) {
    if (ptr && *ptr) {
        free(*ptr);
        *ptr = NULL;
    }
}

/* ----------------------------------------------------------------------------
 * Funcion: filtrar_pares
 * Para que sirve: Crea un nuevo arreglo dinamico solo con los numeros pares
 *                 del arreglo 'orig' y guarda su cantidad en (*n_pares).
 * Por que retorna (int *) y puede devolver NULL:
 *   - Si hay pares, reserva exactamente el espacio necesario con malloc y
 *     devuelve el puntero al nuevo bloque.
 *   - Si NO hay ningun par (o falla malloc), devuelve NULL para indicarlo
 *     limpiamente sin reservar 0 bytes.
 * ---------------------------------------------------------------------------- */
static int *filtrar_pares(const int *orig, int n, int *n_pares) {
    const int *p;
    int *res, *dst;
    int cuenta = 0;

    for (p = orig; p < orig + n; p++) {
        if (*p % 2 == 0) cuenta++;
    }
    *n_pares = cuenta;
    if (cuenta == 0) return NULL;

    res = (int *)malloc((size_t)cuenta * sizeof(int));
    if (!res) { *n_pares = 0; return NULL; }

    dst = res;
    for (p = orig; p < orig + n; p++) {
        if (*p % 2 == 0) *dst++ = *p;
    }
    return res;
}

int main(void) {
    int *datos = NULL;
    int *pares = NULL;
    int n = 0, n_pares = 0, i;

    Iniciar();

    printf("=== PUNTEROS 13: NULL, SEGURIDAD DE MEMORIA Y FILTRO DINAMICO ===\n\n");
    leer_entero_ptr("Cantidad de numeros [2 a 30]: ", &n, 2, 30, 2);

    datos = (int *)malloc((size_t)n * sizeof(int));
    if (!datos) {
        printf("Error: sin memoria.\n");
        pausar_tecla();
        Finalizar();
        return 1;
    }

    for (i = 0; i < n; i++) {
        char msg[44];
        sprintf(msg, "  Numero [%d] (-99999 a 99999): ", i);
        leer_entero_ptr(msg, datos + i, -99999, 99999, 5);
    }

    pares = filtrar_pares(datos, n, &n_pares);

    /* Siempre comprobar != NULL antes de desreferenciar un puntero devuelto */
    if (pares != NULL) {
        printf("\nSe encontraron %d numero(s) par(es) en %p:\n  ", n_pares, (void *)pares);
        for (i = 0; i < n_pares; i++) printf("%d ", *(pares + i));
        printf("\n");
    } else {
        printf("\nNo se encontraron numeros pares (filtrar_pares retorno NULL).\n");
    }

    liberar_seguro(&datos);
    liberar_seguro(&pares);
    printf("\nTras liberar_seguro(): datos = %p | pares = %p (ambos NULL, sin dangling pointers)\n\n",
           (void *)datos, (void *)pares);

    pausar_tecla();
    Finalizar();
    return 0;
}
