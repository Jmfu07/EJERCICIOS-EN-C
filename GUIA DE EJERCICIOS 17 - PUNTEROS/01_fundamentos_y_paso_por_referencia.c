/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 01:
 * Fundamentos de punteros (&, *) y paso por referencia:
 *   - Direccion de memoria (&) y desreferenciacion (*).
 *   - Intercambio (swap) de dos variables reales.
 *   - Division entera devolviendo cociente y resto a la vez.
 *   - Calculo simultaneo de minimo y maximo de tres numeros.
 *
 * Incluye bloqueo de teclado/Windows y validacion tecla por tecla con punteros
 * desde "validaciones_punteros.h".
 * ============================================================================ */
#include "validaciones_punteros.h"

/* ----------------------------------------------------------------------------
 * Funcion: intercambiar
 * Para que sirve: Intercambia el contenido de dos variables enteras del llamador.
 * Por que usa punteros (int *a, int *b):
 *   En C los argumentos se pasan por valor (copias). Si recibiera (int a, int b),
 *   solo intercambiaria copias locales y X e Y en main() no cambiarian.
 *   Con int *a y int *b recibimos las direcciones de memoria reales de X e Y,
 *   y al escribir *a y *b modificamos directamente esas variables.
 * ---------------------------------------------------------------------------- */
static void intercambiar(int *a, int *b) {
    int tmp = *a;
    *a = *b;
    *b = tmp;
}

/* ----------------------------------------------------------------------------
 * Funcion: dividir_ref
 * Para que sirve: Calcula cociente y resto de dividendo / divisor y avisa si
 *                 la division fue valida (retorna 1) o invalida (retorna 0).
 * Por que usa punteros (int *cociente, int *resto):
 *   Una funcion en C solo puede devolver un valor mediante 'return'. Aqui
 *   necesitamos devolver TRES datos: estado (exito/error), cociente y resto.
 *   El estado va por 'return', mientras que cociente y resto se escriben en
 *   las variables del llamador a traves de sus punteros.
 * ---------------------------------------------------------------------------- */
static int dividir_ref(int dividendo, int divisor, int *cociente, int *resto) {
    if (divisor == 0) return 0;
    *cociente = dividendo / divisor;
    *resto    = dividendo % divisor;
    return 1;
}

/* ----------------------------------------------------------------------------
 * Funcion: min_max_3
 * Para que sirve: Obtiene al mismo tiempo el menor y el mayor de tres enteros.
 * Por que usa punteros (int *minimo, int *maximo):
 *   Mismo motivo practico: devolver dos resultados distintos en una sola llamada
 *   escribiendo directamente en las variables 'mn' y 'mx' de main().
 * ---------------------------------------------------------------------------- */
static void min_max_3(int a, int b, int c, int *minimo, int *maximo) {
    *minimo = a;
    *maximo = a;
    if (b < *minimo) *minimo = b;
    if (c < *minimo) *minimo = c;
    if (b > *maximo) *maximo = b;
    if (c > *maximo) *maximo = c;
}

int main(void) {
    int x = 0, y = 0, z = 0, coc = 0, res = 0, mn = 0, mx = 0;
    /* px guarda la direccion de memoria donde vive la variable x (&x). */
    int *px = &x;

    Iniciar(); /* Activa bloqueo de teclado/Windows y asegura restauracion al salir */

    printf("=== PUNTEROS 01: FUNDAMENTOS Y PASO POR REFERENCIA ===\n\n");
    /* leer_entero_ptr recibe &x, &y, &z (punteros) para guardar el dato validado */
    leer_entero_ptr("Ingrese entero X [-999999 a 999999]: ", &x, -999999, 999999, 6);
    leer_entero_ptr("Ingrese entero Y [-999999 a 999999]: ", &y, -999999, 999999, 6);
    leer_entero_ptr("Ingrese entero Z [-999999 a 999999]: ", &z, -999999, 999999, 6);

    printf("\n1) Direcciones (&) y desreferenciacion (*):\n");
    printf("   x = %d | &x = %p | px = %p | *px = %d\n", x, (void *)&x, (void *)px, *px);

    printf("\n2) Intercambio por punteros (X <-> Y):\n");
    printf("   Antes  : X = %d, Y = %d\n", x, y);
    intercambiar(&x, &y);
    printf("   Despues: X = %d, Y = %d\n", x, y);

    printf("\n3) Division por referencia (X / Y):\n");
    if (dividir_ref(x, y, &coc, &res))
        printf("   %d / %d -> Cociente = %d, Resto = %d\n", x, y, coc, res);
    else
        printf("   No se puede dividir entre cero.\n");

    min_max_3(x, y, z, &mn, &mx);
    printf("\n4) Minimo y maximo de (%d, %d, %d) por referencia:\n", x, y, z);
    printf("   Minimo = %d | Maximo = %d\n\n", mn, mx);

    pausar_tecla();
    Finalizar();
    return 0;
}
