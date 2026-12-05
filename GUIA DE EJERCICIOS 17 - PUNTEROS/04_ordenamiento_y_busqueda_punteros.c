/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 04:
 * MEMORIA DINAMICA (malloc), ORDENAMIENTO Y BUSQUEDA BINARIA CON PUNTEROS
 *
 * TEORIA RAPIDA:
 *   malloc(n * sizeof(int)) pide al sistema operativo un bloque exacto en el
 *   HEAP y devuelve su direccion inicial (void *), que guardamos en (int *v).
 *
 * POR QUE SIRVE ESTO EN LA PRACTICA:
 *   1) Con un arreglo estatico (int datos[1000]) desperdicias memoria si el
 *      usuario solo ingresa 5 numeros, o te quedas corto si pide 1500. Con
 *      malloc() reservas SOLO los 'n' enteros exactos que pidio el usuario.
 *   2) En ordenar_seleccion_ptr(), guardar la direccion del minimo (min_p)
 *      permite intercambiar directamente *i y *min_p sin recalcular indices.
 *   3) En busqueda_binaria_ptr(), devolver (int *) permite no solo saber si
 *      el dato existe, sino acceder o modificar *res al instante.
 * ============================================================================ */
#include "validaciones_punteros.h"

/* ----------------------------------------------------------------------------
 * Funcion: ordenar_seleccion_ptr
 * Para que sirve: Ordena un arreglo de 'n' enteros de menor a mayor.
 * Por que usa punteros (int *i, int *j, int *min_p):
 *   - 'i' marca la posicion donde colocaremos el siguiente minimo.
 *   - 'min_p' guarda la DIRECCION del menor elemento encontrado en la pasada
 *     (en vez de guardar un indice entero y volver a calcular v[min_idx]).
 *   - Al terminar la pasada, intercambiamos *i con *min_p directamente.
 * ---------------------------------------------------------------------------- */
static void ordenar_seleccion_ptr(int *v, int n) {
    int *i, *j, *min_p, *fin = v + n;
    for (i = v; i < fin - 1; i++) {
        min_p = i;
        for (j = i + 1; j < fin; j++) {
            if (*j < *min_p) min_p = j;
        }
        if (min_p != i) {
            int tmp = *i;
            *i = *min_p;
            *min_p = tmp;
        }
    }
}

/* ----------------------------------------------------------------------------
 * Funcion: busqueda_binaria_ptr
 * Para que sirve: Busca 'objetivo' en un arreglo ORDENADO en tiempo O(log n).
 * Por que usa rango semiabierto [izq, der) con (der = v + n):
 *   - Si usaramos der = v + n - 1 y luego der = mid - 1, cuando objetivo < v[0]
 *     se calcularia (v - 1), un puntero ANTES del arreglo que es comportamiento
 *     indefinido (UB) en C.
 *   - Con [izq, der), 'der' siempre apunta a un elemento valido o a (v + n)
 *     (uno despues del final, permitido por C). Nunca se forma (v - 1).
 *   - Retorna un (int *) directo al elemento encontrado, o NULL si no existe.
 * ---------------------------------------------------------------------------- */
static int *busqueda_binaria_ptr(int *v, int n, int objetivo) {
    int *izq = v;
    int *der = v + n; /* exclusivo: el rango valido es [izq, der) */
    while (izq < der) {
        int *mid = izq + (der - izq) / 2;
        if (*mid == objetivo) return mid;
        if (*mid < objetivo) izq = mid + 1;
        else der = mid;
    }
    return NULL;
}

int main(void) {
    int n = 0, i, objetivo = 0;
    /* 'v' recibira la direccion de memoria reservada en el heap por malloc().
     * Usamos memoria dinamica porque 'n' solo se conoce en tiempo de ejecucion. */
    int *v = NULL, *res = NULL;

    Iniciar();

    printf("=== PUNTEROS 04: ORDENAMIENTO Y BUSQUEDA BINARIA CON PUNTEROS ===\n\n");
    leer_entero_ptr("Cantidad de elementos [2 a 40]: ", &n, 2, 40, 2);

    v = (int *)malloc((size_t)n * sizeof(int));
    if (!v) {
        printf("Error: sin memoria disponible.\n");
        pausar_tecla();
        Finalizar();
        return 1;
    }

    for (i = 0; i < n; i++) {
        char msg[48];
        sprintf(msg, "  Elemento [%d] (-100000 a 100000): ", i);
        leer_entero_ptr(msg, v + i, -100000, 100000, 6);
    }

    ordenar_seleccion_ptr(v, n);
    printf("\nArreglo ordenado: ");
    for (i = 0; i < n; i++) printf("%d ", *(v + i));
    printf("\n");

    leer_entero_ptr("\nValor a buscar (busqueda binaria): ", &objetivo, -100000, 100000, 6);
    res = busqueda_binaria_ptr(v, n, objetivo);
    if (res) {
        printf("Encontrado: *res = %d en posicion %ld (direccion %p).\n\n",
               *res, (long)(res - v), (void *)res);
    } else {
        printf("No encontrado (NULL).\n\n");
    }

    free(v); /* Toda memoria pedida con malloc debe liberarse con free */
    pausar_tecla();
    Finalizar();
    return 0;
}
