/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 02:
 * ARITMETICA DE PUNTEROS SOBRE ARREGLOS: x[i] ES LO MISMO QUE *(x + i)
 *
 * TEORIA RAPIDA (explicacion completa del ejemplo clasico de clase):
 *   Supongamos:   int a[3] = {1, 2, 3};   (cada int ocupa 4 bytes seguidos)
 *     Direccion:   0x2000     0x2004     0x2008
 *                 [ a[0]=1 ] [ a[1]=2 ] [ a[2]=3 ]
 *
 *   Regla 1: El nombre del arreglo 'a' ES la direccion del primer elemento.
 *            Por eso escribir (p = a;) y escribir (p = &a[0];) hacen
 *            EXACTAMENTE LO MISMO: guardan 0x2000 dentro de 'p'.
 *   Regla 2: Sumar 'i' a un puntero salta (i * sizeof(tipo)) bytes:
 *            - *p = 5;        -> abre 0x2000 y cambia a[0] -> {5, 2, 3}
 *            - *(p + 2) = 9;  -> salta 2 enteros (0x2008) y cambia a[2] -> {5, 2, 9}
 *
 *   ¿QUE PASA SI APUNTAS AL SEGUNDO ELEMENTO (p = a + 1  o  p = &a[1])?
 *     - 'p' guarda 0x2004 (el 2do elemento). Todo se vuelve relativo a 'p':
 *         *(p - 1) -> mira atras a 0x2000 (a[0])
 *         *p       -> abre donde esta parado: 0x2004 (a[1])
 *         *(p + 1) -> salta adelante a 0x2008 (a[2])
 *     - ¡CUIDADO! Si estando en p = a + 1 hicieras *(p + 2) = 9, caeria en
 *       0x200C (a[3], FUERA del arreglo de 3 elementos: corrupcion de memoria).
 *
 *   OJO CON LAS 2 TRAMPAS DE EXAMEN:
 *     - *(p + 2) != *p + 2 : sin parentesis, (*p + 2) toma a[0] y le suma 2!
 *     - 'p' SI se puede mover (p++), pero el nombre 'a' es fijo (a++ es ilegal).
 *
 * POR QUE SIRVE ESTO EN LA PRACTICA:
 *   1) Evitas copiar el arreglo al llamar funciones: solo pasas la direccion
 *      del primer elemento (8 bytes) en vez de duplicar todos los datos.
 *   2) Puedes modificar el arreglo en su propia memoria (invertir_ptr cambia
 *      los extremos in-place sin crear un segundo arreglo auxiliar).
 *   3) 'const int *' protege los datos en funciones de solo lectura (mostrar,
 *      sumar, buscar): el compilador impide alterarlos por accidente.
 *   4) Devolver (const int *) al buscar te da la ubicacion real o NULL si no
 *      existe, y restar (hallado - datos) te calcula el indice exacto.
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
    printf("Direcciones en RAM (observa como avanzan de %u en %u bytes):\n",
           (unsigned)sizeof(int), (unsigned)sizeof(int));
    for (i = 0; i < n; i++) {
        printf("  datos + %d = %p  ->  *(datos + %d) = %d\n",
               i, (const void *)(datos + i), i, *(datos + i));
    }

    /* Demostracion en vivo de apuntar al 2do elemento: seg = datos + 1 */
    {
        const int *seg = datos + 1; /* equivalente exacto a &datos[1] */
        printf("\nSi paramos un puntero en el 2do elemento (seg = datos + 1 = %p):\n",
               (const void *)seg);
        printf("  Anterior *(seg - 1) [datos[0]]: %d\n", *(seg - 1));
        printf("  Actual   *seg       [datos[1]]: %d\n", *seg);
        if (n >= 3) {
            printf("  Siguiente *(seg + 1) [datos[2]]: %d\n", *(seg + 1));
        }
    }

    suma = sumar_ptr(datos, n);
    printf("\nSuma: %lld | Promedio: %.2f\n", suma, (double)suma / n);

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
