/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 02:
 * ARITMETICA DE PUNTEROS SOBRE ARREGLOS (p + 1, p++, *(p + i), p2 - p1)
 *
 * TEORIA RAPIDA (como vive un arreglo en memoria):
 *   En C, el nombre de un arreglo (datos) equivale a &datos[0].
 *   Si int *p = datos (y cada int mide 4 bytes):
 *     - p     apunta a datos[0] (ej: 0x2000)
 *     - p + 1 apunta a datos[1] (ej: 0x2004 -> salta sizeof(int), NO 1 byte!)
 *     - *(p + i) es exactamente igual a datos[i]
 *     - Restar dos punteros del mismo arreglo (hallado - datos) da el INDICE.
 *
 * POR QUE SIRVE ESTO EN LA PRACTICA:
 *   1) Evitas copiar el arreglo al llamar funciones: solo pasas la direccion
 *      del primer elemento (8 bytes) en vez de duplicar todos los datos.
 *   2) Puedes modificar el arreglo en su propia memoria (invertir_ptr cambia
 *      los extremos in-place sin crear un segundo arreglo auxiliar).
 *   3) 'const int *' protege los datos en funciones de solo lectura (mostrar,
 *      sumar, buscar): el compilador impide alterarlos por accidente.
 *   4) Devolver (const int *) al buscar te da la ubicacion real o NULL si no
 *      existe, sin inventar codigos magicos como -1.
 * ============================================================================ */
#include "validaciones_punteros.h"

#define MAX_N 50

/* ----------------------------------------------------------------------------
 * Funcion: mostrar_ptr
 * Para que sirve: Imprime los 'n' elementos del arreglo.
 * Por que usa (const int *v):
 *   - 'int *' evita copiar todo el arreglo; solo pasa su direccion inicial.
 *   - 'const' garantiza en tiempo de compilacion que esta funcion SOLO LEE
 *     los datos y nunca puede modificarlos por accidente.
 *   - 'fin = v + n' apunta una posicion despues del ultimo elemento (permitido
 *     por el estandar C para comparar p < fin sin desreferenciar fin).
 * ---------------------------------------------------------------------------- */
static void mostrar_ptr(const int *v, int n, const char *titulo) {
    const int *p = v, *fin = v + n;
    printf("%s: ", titulo);
    while (p < fin) {
        printf("%d ", *p);
        p++;
    }
    printf("\n");
}

/* ----------------------------------------------------------------------------
 * Funcion: sumar_ptr
 * Para que sirve: Suma todos los enteros del arreglo usando un puntero movil.
 * Por que usa (const int *v) y retorna (long long):
 *   - 'const int *v' protege el arreglo contra modificaciones.
 *   - 'long long' evita desbordamiento si se suman 50 numeros grandes.
 * ---------------------------------------------------------------------------- */
static long long sumar_ptr(const int *v, int n) {
    long long s = 0;
    const int *p;
    for (p = v; p < v + n; p++) s += *p;
    return s;
}

/* ----------------------------------------------------------------------------
 * Funcion: invertir_ptr
 * Para que sirve: Invierte el arreglo en su propia memoria (in-place), sin
 *                 crear un segundo arreglo auxiliar.
 * Por que usa dos punteros (int *izq, int *der):
 *   - Aqui NO lleva 'const' porque SI necesitamos modificar el arreglo.
 *   - 'izq' arranca en el primer elemento y avanza (izq++).
 *   - 'der' arranca en el ultimo (v + n - 1) y retrocede (der--).
 *   Cuando se cruzan (izq >= der), todo el arreglo quedo invertido.
 * ---------------------------------------------------------------------------- */
static void invertir_ptr(int *v, int n) {
    int *izq = v, *der = v + n - 1;
    while (izq < der) {
        int tmp = *izq;
        *izq = *der;
        *der = tmp;
        izq++;
        der--;
    }
}

/* ----------------------------------------------------------------------------
 * Funcion: buscar_ptr
 * Para que sirve: Busca 'objetivo' en el arreglo.
 * Por que retorna (const int *):
 *   - Si lo encuentra, devuelve la direccion exacta donde esta el elemento.
 *   - Si NO existe, devuelve NULL (una forma natural en C de indicar "ausente"
 *     sin inventar codigos magicos como -1).
 *   - Desde main(), restar dos punteros del mismo arreglo (hallado - datos)
 *     da automaticamente el indice exacto.
 * ---------------------------------------------------------------------------- */
static const int *buscar_ptr(const int *v, int n, int objetivo) {
    const int *p;
    for (p = v; p < v + n; p++) {
        if (*p == objetivo) return p;
    }
    return NULL;
}

int main(void) {
    int datos[MAX_N], n = 0, i, objetivo = 0;
    long long suma;
    const int *hallado;

    Iniciar();

    printf("=== PUNTEROS 02: ARITMETICA DE PUNTEROS EN ARREGLOS ===\n\n");
    leer_entero_ptr("Cantidad de elementos [2 a 50]: ", &n, 2, MAX_N, 2);

    for (i = 0; i < n; i++) {
        char msg[48];
        sprintf(msg, "  Elemento [%d] (-100000 a 100000): ", i);
        /* (datos + i) es la direccion del elemento i; es equivalente a &datos[i] */
        leer_entero_ptr(msg, datos + i, -100000, 100000, 6);
    }

    mostrar_ptr(datos, n, "\nOriginal ");
    suma = sumar_ptr(datos, n);
    printf("Suma: %lld | Promedio: %.2f\n", suma, (double)suma / n);

    invertir_ptr(datos, n);
    mostrar_ptr(datos, n, "Invertido");

    leer_entero_ptr("\nValor a buscar en el arreglo invertido: ", &objetivo, -100000, 100000, 6);
    hallado = buscar_ptr(datos, n, objetivo);
    if (hallado) {
        printf("Encontrado en indice %ld (direccion %p).\n\n",
               (long)(hallado - datos), (const void *)hallado);
    } else {
        printf("Valor no encontrado (puntero NULL).\n\n");
    }

    pausar_tecla();
    Finalizar();
    return 0;
}
