/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 09:
 * PILA (LIFO) Y COLA (FIFO) DINAMICAS CON PUNTEROS (int * / int **, SIN STRUCT)
 *
 * TEORIA RAPIDA:
 *   No hace falta crear 'struct' para tener una Pila (ultimo en entrar, primero
 *   en salir) ni una Cola (primero en entrar, primero en salir) dinamicas:
 *     - PILA: un bloque dinamico (int *pila) con su cantidad 'n_pila' y su
 *       capacidad 'cap_pila'. Push agrega al final; Pop retira del final.
 *     - COLA: un bloque dinamico (int *cola) con 'n_cola' y 'cap_cola'.
 *       Enqueue agrega al final; Dequeue retira del frente (*cola) y desplaza
 *       el bloque con memmove().
 *
 * POR QUE USAN PUNTERO DOBLE (int **buf):
 *   Cuando la pila o la cola se llenan, crecer_bloque() llama a realloc(),
 *   que puede mover el bloque a otra direccion de RAM. Pasando (&pila) o
 *   (&cola) como (int **), la funcion actualiza el puntero real de main().
 * ============================================================================ */
#include "validaciones_punteros.h"

/* ----------------------------------------------------------------------------
 * Funcion: crecer_bloque
 * Para que sirve: Duplica la capacidad del bloque dinamico cuando se llena.
 * Por que recibe (int **buf, int *cap):
 *   Si realloc() reubica la memoria, *buf actualiza el puntero en main().
 * ---------------------------------------------------------------------------- */
static int crecer_bloque(int **buf, int *cap, int necesario) {
    int nueva_cap = (*cap == 0) ? 4 : *cap;
    int *tmp;
    if (necesario <= *cap) return 1;
    while (nueva_cap < necesario) nueva_cap *= 2;
    tmp = (int *)realloc(*buf, (size_t)nueva_cap * sizeof(int));
    if (!tmp) return 0;
    *buf = tmp;
    *cap = nueva_cap;
    return 1;
}

/* PILA (LIFO): apila 'val' en el tope *(pila + *n) redimensionando si hace falta. */
static int push(int **pila, int *n, int *cap, int val) {
    if (!crecer_bloque(pila, cap, *n + 1)) return 0;
    *(*pila + *n) = val;
    (*n)++;
    return 1;
}

/* PILA (LIFO): extrae el ultimo elemento en *salida (paso por referencia). */
static int pop(int *pila, int *n, int *salida) {
    if (*n == 0) return 0;
    (*n)--;
    *salida = *(pila + *n);
    return 1;
}

/* COLA (FIFO): inserta 'val' al final de la cola redimensionando si hace falta. */
static int enqueue(int **cola, int *n, int *cap, int val) {
    if (!crecer_bloque(cola, cap, *n + 1)) return 0;
    *(*cola + *n) = val;
    (*n)++;
    return 1;
}

/* COLA (FIFO): retira el primer elemento (*cola) en *salida y corre los demas. */
static int dequeue(int *cola, int *n, int *salida) {
    if (*n == 0) return 0;
    *salida = *cola;
    (*n)--;
    if (*n > 0) memmove(cola, cola + 1, (size_t)(*n) * sizeof(int));
    return 1;
}

/* Muestra la pila (del tope a la base) o la cola (del frente al final). */
static void mostrar_secuencia(const int *buf, int n, int es_pila, const char *titulo) {
    int i;
    printf("%s: ", titulo);
    if (n == 0) { printf("(vacia)\n"); return; }
    if (es_pila) {
        for (i = n - 1; i >= 0; i--) printf("[%d]%s", *(buf + i), (i > 0) ? " -> " : "");
    } else {
        for (i = 0; i < n; i++) printf("[%d]%s", *(buf + i), (i + 1 < n) ? " -> " : "");
    }
    printf("\n");
}

int main(void) {
    int *pila = NULL, *cola = NULL;
    int n_pila = 0, cap_pila = 0;
    int n_cola = 0, cap_cola = 0;
    int op, val = 0;

    Iniciar();

    for (;;) {
        printf("\n=== PUNTEROS 09: PILA (LIFO) Y COLA (FIFO) DINAMICAS (SIN STRUCT) ===\n");
        mostrar_secuencia(pila, n_pila, 1, "  PILA (tope->base)");
        mostrar_secuencia(cola, n_cola, 0, "  COLA (frente->fin)");
        printf("1. Push (apilar)     2. Pop (desapilar)\n");
        printf("3. Enqueue (encolar) 4. Dequeue (desencolar)\n0. Salir\nOpcion: ");
        op = leer_opcion_num('0', '4');
        if (op == 0) break;

        if (op == 1) {
            leer_entero_ptr("  Valor a apilar [-999999 a 999999]: ", &val, -999999, 999999, 6);
            if (!push(&pila, &n_pila, &cap_pila, val)) printf("  [Error] Sin memoria.\n");
        } else if (op == 2) {
            if (pop(pila, &n_pila, &val)) printf("  -> Desapilado: %d\n", val);
            else printf("  Pila vacia.\n");
        } else if (op == 3) {
            leer_entero_ptr("  Valor a encolar [-999999 a 999999]: ", &val, -999999, 999999, 6);
            if (!enqueue(&cola, &n_cola, &cap_cola, val)) printf("  [Error] Sin memoria.\n");
        } else if (op == 4) {
            if (dequeue(cola, &n_cola, &val)) printf("  -> Desencolado: %d\n", val);
            else printf("  Cola vacia.\n");
        }
    }

    free(pila);
    free(cola);
    Finalizar();
    return 0;
}
