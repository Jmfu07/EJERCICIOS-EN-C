/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 09:
 * Pila (LIFO) y Cola (FIFO) dinamicas con nodos enlazados y punteros dobles:
 *   Por que usamos Nodo ** (puntero a puntero) en push/pop/enqueue/dequeue:
 *     En main(), 'pila' es un (Nodo *) que guarda la direccion del nodo tope.
 *     Cuando apilamos un nodo nuevo, 'pila' en main() debe pasar a apuntar al
 *     nuevo nodo. Para modificar un (Nodo *) desde otra funcion, debemos pasar
 *     su direccion (&pila), que es de tipo (Nodo **).
 * ============================================================================ */
#include "validaciones_punteros.h"

typedef struct Nodo {
    int dato;
    struct Nodo *sig; /* Puntero al siguiente nodo enlazado en el heap */
} Nodo;

/* ----------------------------------------------------------------------------
 * Funcion: push (PILA - LIFO)
 * Para que sirve: Crea un nuevo nodo en el heap y lo coloca en el tope de la pila.
 * Por que recibe (Nodo **tope):
 *   Necesita cambiar adonde apunta 'pila' en main() para que apunte al nodo
 *   recien creado (*tope = n).
 * ---------------------------------------------------------------------------- */
static int push(Nodo **tope, int val) {
    Nodo *n = (Nodo *)malloc(sizeof(Nodo));
    if (!n) return 0;
    n->dato = val;
    n->sig = *tope;
    *tope = n;
    return 1;
}

/* ----------------------------------------------------------------------------
 * Funcion: pop (PILA - LIFO)
 * Para que sirve: Extrae y libera el nodo del tope de la pila.
 * Por que recibe (Nodo **tope, int *salida):
 *   - 'Nodo **tope' permite mover el tope de main() al siguiente nodo (*tope = tmp->sig).
 *   - 'int *salida' devuelve el dato extraido por referencia, dejando el return
 *     libre para indicar si la pila tenia elementos (1) o estaba vacia (0).
 * ---------------------------------------------------------------------------- */
static int pop(Nodo **tope, int *salida) {
    Nodo *tmp;
    if (!*tope) return 0;
    tmp = *tope;
    *salida = tmp->dato;
    *tope = tmp->sig;
    free(tmp);
    return 1;
}

/* ----------------------------------------------------------------------------
 * Funcion: enqueue (COLA - FIFO)
 * Para que sirve: Inserta un nuevo nodo al final de la cola en tiempo O(1).
 * Por que recibe (Nodo **frente, Nodo **fin):
 *   - Si la cola estaba vacia, ambos punteros (frente y fin) pasan a apuntar al
 *     nuevo nodo. Si no, solo enlazamos (*fin)->sig = n y actualizamos *fin = n.
 * ---------------------------------------------------------------------------- */
static int enqueue(Nodo **frente, Nodo **fin, int val) {
    Nodo *n = (Nodo *)malloc(sizeof(Nodo));
    if (!n) return 0;
    n->dato = val;
    n->sig = NULL;
    if (!*fin) *frente = *fin = n;
    else { (*fin)->sig = n; *fin = n; }
    return 1;
}

/* ----------------------------------------------------------------------------
 * Funcion: dequeue (COLA - FIFO)
 * Para que sirve: Retira y libera el nodo del frente de la cola.
 * Por que actualiza (*fin = NULL) cuando (*frente) queda vacio:
 *   Si retiramos el ultimo elemento, 'cola_fin' en main() quedaria apuntando a
 *   memoria ya liberada (puntero colgante / dangling pointer). Poner *fin = NULL
 *   evita ese error.
 * ---------------------------------------------------------------------------- */
static int dequeue(Nodo **frente, Nodo **fin, int *salida) {
    Nodo *tmp;
    if (!*frente) return 0;
    tmp = *frente;
    *salida = tmp->dato;
    *frente = tmp->sig;
    if (!*frente) *fin = NULL;
    free(tmp);
    return 1;
}

/* Recorre e imprime los nodos enlazados sin modificar la estructura (const Nodo *). */
static void mostrar_nodos(const Nodo *p, const char *titulo) {
    printf("%s: ", titulo);
    if (!p) printf("(vacia)");
    for (; p; p = p->sig) printf("[%d]%s", p->dato, p->sig ? " -> " : "");
    printf("\n");
}

/* Libera cada nodo uno por uno y deja el puntero del llamador en NULL (seguro). */
static void liberar_nodos(Nodo **cabeza) {
    while (*cabeza) {
        Nodo *t = *cabeza;
        *cabeza = t->sig;
        free(t);
    }
}

int main(void) {
    Nodo *pila = NULL, *cola_ini = NULL, *cola_fin = NULL;
    int op, val = 0;

    Iniciar();

    for (;;) {
        printf("\n=== PUNTEROS 09: PILA (LIFO) Y COLA (FIFO) DINAMICAS ===\n");
        mostrar_nodos(pila,     "  PILA");
        mostrar_nodos(cola_ini, "  COLA");
        printf("1. Push (apilar)     2. Pop (desapilar)\n");
        printf("3. Enqueue (encolar) 4. Dequeue (desencolar)\n0. Salir\nOpcion: ");
        op = leer_opcion_num('0', '4');
        if (op == 0) break;

        if (op == 1) {
            leer_entero_ptr("  Valor a apilar [-999999 a 999999]: ", &val, -999999, 999999, 6);
            if (!push(&pila, val)) printf("  [Error] Sin memoria.\n");
        } else if (op == 2) {
            if (pop(&pila, &val)) printf("  -> Desapilado: %d\n", val);
            else printf("  Pila vacia.\n");
        } else if (op == 3) {
            leer_entero_ptr("  Valor a encolar [-999999 a 999999]: ", &val, -999999, 999999, 6);
            if (!enqueue(&cola_ini, &cola_fin, val)) printf("  [Error] Sin memoria.\n");
        } else if (op == 4) {
            if (dequeue(&cola_ini, &cola_fin, &val)) printf("  -> Desencolado: %d\n", val);
            else printf("  Cola vacia.\n");
        }
    }

    liberar_nodos(&pila);
    liberar_nodos(&cola_ini);
    cola_fin = NULL;
    Finalizar();
    return 0;
}
