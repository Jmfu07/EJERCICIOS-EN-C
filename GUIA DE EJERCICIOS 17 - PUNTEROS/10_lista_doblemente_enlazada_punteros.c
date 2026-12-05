/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 10:
 * LISTA DOBLEMENTE ENLAZADA CON PUNTEROS (ant / sig) Y (NodoD **)
 *
 * TEORIA RAPIDA (como se ven los enlaces dobles en memoria):
 *   NULL <- [ant | 10 | sig] <-> [ant | 20 | sig] <-> [ant | 30 | sig] -> NULL
 *            ^ ini                                     ^ fin
 *
 * POR QUE SIRVE GUARDAR DOS PUNTEROS (ant Y sig) EN CADA NODO:
 *   1) Puedes recorrer hacia adelante Y hacia atras (como el boton Atras y
 *      Adelante de un navegador, una lista de musica o Deshacer/Rehacer).
 *   2) En una lista simple, si quieres borrar un nodo 'p', tienes que volver
 *      a recorrer desde el inicio para encontrar al nodo anterior. Aqui 'p'
 *      ya conoce a su anterior (p->ant) y a su siguiente (p->sig), asi que se
 *      desconecta al instante conectando directamente a sus dos vecinos.
 * ============================================================================ */
#include "validaciones_punteros.h"

typedef struct NodoD {
    int dato;
    struct NodoD *ant; /* Puntero al nodo anterior (NULL si es el primero)  */
    struct NodoD *sig; /* Puntero al nodo siguiente (NULL si es el ultimo)  */
} NodoD;

/* ----------------------------------------------------------------------------
 * Funcion: insertar_inicio
 * Para que sirve: Inserta un nuevo nodo al principio de la lista en O(1).
 * Por que recibe (NodoD **ini, NodoD **fin):
 *   Siempre cambia '*ini' (el nuevo primer nodo). Si la lista estaba vacia,
 *   tambien actualiza '*fin' porque ese unico nodo es a la vez inicio y fin.
 * ---------------------------------------------------------------------------- */
static int insertar_inicio(NodoD **ini, NodoD **fin, int val) {
    NodoD *n = (NodoD *)malloc(sizeof(NodoD));
    if (!n) return 0;
    n->dato = val;
    n->ant = NULL;
    n->sig = *ini;
    if (*ini) (*ini)->ant = n;
    else *fin = n;
    *ini = n;
    return 1;
}

/* ----------------------------------------------------------------------------
 * Funcion: insertar_final
 * Para que sirve: Inserta un nuevo nodo al final de la lista en O(1).
 * Por que recibe (NodoD **ini, NodoD **fin):
 *   Siempre actualiza '*fin', y si la lista estaba vacia tambien '*ini'.
 * ---------------------------------------------------------------------------- */
static int insertar_final(NodoD **ini, NodoD **fin, int val) {
    NodoD *n = (NodoD *)malloc(sizeof(NodoD));
    if (!n) return 0;
    n->dato = val;
    n->sig = NULL;
    n->ant = *fin;
    if (*fin) (*fin)->sig = n;
    else *ini = n;
    *fin = n;
    return 1;
}

/* ----------------------------------------------------------------------------
 * Funcion: eliminar_valor
 * Para que sirve: Busca la primera ocurrencia de 'val', la desconecta y libera.
 * Como maneja los 4 casos posibles sin codigo repetido:
 *   - Si tiene anterior (p->ant != NULL): el anterior salta a p->sig.
 *     Si NO tiene anterior: 'p' era el primero, asi que *ini = p->sig.
 *   - Si tiene siguiente (p->sig != NULL): el siguiente apunta atras a p->ant.
 *     Si NO tiene siguiente: 'p' era el ultimo, asi que *fin = p->ant.
 *   Esto cubre automaticamente: unico nodo, cabeza, cola y nodo intermedio.
 * ---------------------------------------------------------------------------- */
static int eliminar_valor(NodoD **ini, NodoD **fin, int val) {
    NodoD *p = *ini;
    while (p && p->dato != val) p = p->sig;
    if (!p) return 0;
    if (p->ant) p->ant->sig = p->sig; else *ini = p->sig;
    if (p->sig) p->sig->ant = p->ant; else *fin = p->ant;
    free(p);
    return 1;
}

/* Recorre de inicio a fin siguiendo el puntero 'sig' (solo lectura: const). */
static void mostrar_adelante(const NodoD *ini) {
    const NodoD *p;
    printf("  Adelante: ");
    if (!ini) printf("(vacia)");
    for (p = ini; p; p = p->sig) printf("[%d]%s", p->dato, p->sig ? " <-> " : "");
    printf("\n");
}

/* Recorre de fin a inicio siguiendo el puntero 'ant' (solo lectura: const). */
static void mostrar_atras(const NodoD *fin) {
    const NodoD *p;
    printf("  Atras   : ");
    if (!fin) printf("(vacia)");
    for (p = fin; p; p = p->ant) printf("[%d]%s", p->dato, p->ant ? " <-> " : "");
    printf("\n");
}

/* Libera toda la lista y deja ambos punteros extremos en NULL. */
static void liberar_todo(NodoD **ini, NodoD **fin) {
    while (*ini) {
        NodoD *t = *ini;
        *ini = t->sig;
        free(t);
    }
    *fin = NULL;
}

int main(void) {
    NodoD *ini = NULL, *fin = NULL;
    int op, val = 0;

    Iniciar();

    for (;;) {
        printf("\n=== PUNTEROS 10: LISTA DOBLEMENTE ENLAZADA ===\n");
        mostrar_adelante(ini);
        mostrar_atras(fin);
        printf("1. Insertar al inicio  2. Insertar al final  3. Eliminar valor  0. Salir\nOpcion: ");
        op = leer_opcion_num('0', '3');
        if (op == 0) break;

        if (op == 1) {
            leer_entero_ptr("  Valor [-999999 a 999999]: ", &val, -999999, 999999, 6);
            if (!insertar_inicio(&ini, &fin, val)) printf("  [Error] Sin memoria.\n");
        } else if (op == 2) {
            leer_entero_ptr("  Valor [-999999 a 999999]: ", &val, -999999, 999999, 6);
            if (!insertar_final(&ini, &fin, val)) printf("  [Error] Sin memoria.\n");
        } else if (op == 3) {
            leer_entero_ptr("  Valor a eliminar [-999999 a 999999]: ", &val, -999999, 999999, 6);
            printf(eliminar_valor(&ini, &fin, val) ? "  [OK] Eliminado.\n" : "  [Aviso] Valor no encontrado.\n");
        }
    }

    liberar_todo(&ini, &fin);
    Finalizar();
    return 0;
}
