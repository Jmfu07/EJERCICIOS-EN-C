/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 05:
 * PUNTERO DOBLE (int **) PARA REDIMENSIONAR MEMORIA DINAMICA (malloc / realloc)
 *
 * TEORIA RAPIDA (por que hace falta int ** y no basta int *):
 *   En main() tenemos:   int *vec = NULL;
 *   Cuando llamamos a realloc(), el sistema puede mover el bloque a otra
 *   direccion nueva. Si pasaramos (int *v), la funcion solo recibiria una
 *   COPIA de la direccion y 'vec' en main() nunca se enteraria del cambio.
 *   Al pasar (&vec) como (int **v), la funcion escribe (*v = tmp) y actualiza
 *   el puntero real 'vec' de main().
 *
 * POR QUE SIRVE UN VECTOR REDIMENSIONABLE EN LA PRACTICA:
 *   Cuando NO sabes cuantos datos llegaran (ej: lecturas de un archivo, lista
 *   de compras, contactos), empezar con capacidad 4 y duplicarla con realloc()
 *   te deja crecer sin limite fijo y sin desperdiciar memoria desde el inicio.
 *   (Asi funciona internamente std::vector en C++ y ArrayList en Java).
 * ============================================================================ */
#include "validaciones_punteros.h"

/* ----------------------------------------------------------------------------
 * Funcion: asegurar_capacidad
 * Para que sirve: Garantiza que el vector dinamico tenga espacio para al menos
 *                 'necesario' elementos, redimensionando con realloc si falta.
 * Por que usa un PUNTERO DOBLE (int **v) y (int *cap):
 *   - realloc() puede mover el bloque a otra direccion de memoria si no cabe
 *     donde estaba. Eso cambia la direccion que guarda 'vec' en main().
 *   - Para que esta funcion pueda actualizar la variable 'vec' de main(),
 *     necesitamos recibir su direccion (&vec), cuyo tipo es (int **).
 *   - Ademas guardamos el resultado en 'tmp' antes de sobrescribir *v: si
 *     realloc falla (retorna NULL), no perdemos el puntero original (sin fuga).
 * ---------------------------------------------------------------------------- */
static int asegurar_capacidad(int **v, int *cap, int necesario) {
    int nueva_cap;
    int *tmp;
    if (necesario <= *cap) return 1;
    nueva_cap = (*cap == 0) ? 4 : *cap;
    while (nueva_cap < necesario) nueva_cap *= 2;
    tmp = (int *)realloc(*v, (size_t)nueva_cap * sizeof(int));
    if (!tmp) return 0;
    *v = tmp;
    *cap = nueva_cap;
    return 1;
}

/* ----------------------------------------------------------------------------
 * Funcion: mostrar_vec
 * Para que sirve: Imprime los elementos actuales y la relacion tamano/capacidad.
 * Por que usa (const int *v): Solo lectura del bloque dinamico.
 * ---------------------------------------------------------------------------- */
static void mostrar_vec(const int *v, int n, int cap) {
    int i;
    printf("\nVector (%d/%d elementos): [ ", n, cap);
    for (i = 0; i < n; i++) printf("%d ", *(v + i));
    printf("]\n");
}

int main(void) {
    int *vec = NULL; /* Puntero al bloque dinamico en el heap (inicialmente vacio) */
    int n = 0, cap = 0, op, val = 0, pos = 0, i;

    Iniciar();

    for (;;) {
        printf("\n=== PUNTEROS 05: VECTOR DINAMICO (malloc / realloc) ===\n");
        printf("1. Agregar al final\n2. Insertar en posicion\n3. Eliminar por indice\n4. Mostrar\n0. Salir\nOpcion: ");
        op = leer_opcion_num('0', '4');
        if (op == 0) break;

        if (op == 1) {
            leer_entero_ptr("  Valor a agregar [-100000 a 100000]: ", &val, -100000, 100000, 6);
            if (!asegurar_capacidad(&vec, &cap, n + 1)) { printf("  [Error] Sin memoria.\n"); continue; }
            *(vec + n) = val;
            n++;
            mostrar_vec(vec, n, cap);
        } else if (op == 2) {
            char msg[48];
            sprintf(msg, "  Indice de insercion [0 a %d]: ", n);
            leer_entero_ptr(msg, &pos, 0, n, 4);
            leer_entero_ptr("  Valor a insertar [-100000 a 100000]: ", &val, -100000, 100000, 6);
            if (!asegurar_capacidad(&vec, &cap, n + 1)) { printf("  [Error] Sin memoria.\n"); continue; }
            for (i = n; i > pos; i--) *(vec + i) = *(vec + i - 1);
            *(vec + pos) = val;
            n++;
            mostrar_vec(vec, n, cap);
        } else if (op == 3) {
            char msg[48];
            if (n == 0) { printf("  Vector vacio.\n"); continue; }
            sprintf(msg, "  Indice a eliminar [0 a %d]: ", n - 1);
            leer_entero_ptr(msg, &pos, 0, n - 1, 4);
            for (i = pos; i < n - 1; i++) *(vec + i) = *(vec + i + 1);
            n--;
            mostrar_vec(vec, n, cap);
        } else if (op == 4) {
            mostrar_vec(vec, n, cap);
        }
    }

    free(vec); /* free(NULL) es seguro si nunca se agregaron elementos */
    Finalizar();
    return 0;
}
