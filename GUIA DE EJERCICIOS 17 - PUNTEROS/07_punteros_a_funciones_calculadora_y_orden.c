/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 07:
 * PUNTEROS A FUNCIONES (CALLBACKS Y TABLAS DE DESPACHO)
 *
 * TEORIA RAPIDA:
 *   No solo las variables viven en memoria: el codigo de tus funciones TAMBIEN
 *   tiene una direccion en RAM. Un puntero a funcion guarda esa direccion:
 *     double (*op)(double, double) = sumar;
 *     op(4, 5);   -> llama a sumar(4, 5)
 *
 * POR QUE SIRVE GUARDAR LA DIRECCION DE UNA FUNCION EN LA PRACTICA:
 *   1) Tablas de despacho: eliges la operacion con ops[op](a, b) en vez de
 *      escribir un switch/if gigante dificil de mantener.
 *   2) Callbacks (funciones genericas): escribes ordenar_con_callback() UNA
 *      sola vez y le pasas cmp_asc o cmp_desc segun lo que necesites (asi
 *      funcionan qsort() en C y los eventos/hooks de Windows como vp_hook_proc).
 * ============================================================================ */
#include "validaciones_punteros.h"
#include <math.h>

/* Operaciones matematicas con exactamente la misma firma: double (double, double) */
static double sumar(double a, double b)   { return a + b; }
static double restar(double a, double b)  { return a - b; }
static double mult(double a, double b)    { return a * b; }
static double dividir(double a, double b) { return (fabs(b) < 1e-12) ? 0.0 : (a / b); }

/* Funciones comparadoras (callbacks) que deciden cuando intercambiar dos enteros */
static int cmp_asc(int a, int b)  { return a > b; }
static int cmp_desc(int a, int b) { return a < b; }

/* ----------------------------------------------------------------------------
 * Funcion: ordenar_con_callback
 * Para que sirve: Ordena un arreglo segun el criterio que reciba por parametro.
 * Por que usa puntero a funcion (int (*criterio)(int, int)):
 *   En lugar de duplicar el codigo en ordenar_asc() y ordenar_desc(), escribimos
 *   el algoritmo UNA sola vez y le inyectamos el comportamiento pasando la
 *   direccion de cmp_asc o cmp_desc.
 * ---------------------------------------------------------------------------- */
static void ordenar_con_callback(int *v, int n, int (*criterio)(int, int)) {
    int i, j;
    for (i = 0; i < n - 1; i++) {
        for (j = 0; j < n - 1 - i; j++) {
            if (criterio(*(v + j), *(v + j + 1))) {
                int tmp = *(v + j);
                *(v + j) = *(v + j + 1);
                *(v + j + 1) = tmp;
            }
        }
    }
}

int main(void) {
    /* Arreglo de 4 punteros a funcion: cada elemento apunta a una operacion */
    double (*ops[4])(double, double) = { sumar, restar, mult, dividir };
    const char *noms[4] = { "Suma", "Resta", "Multiplicacion", "Division" };
    int datos[8] = { 34, -5, 12, 0, 89, -20, 7, 45 };
    double a = 0.0, b = 0.0;
    int op, i;

    Iniciar();

    printf("=== PUNTEROS 07: PUNTEROS A FUNCIONES (CALLBACKS) ===\n\n");
    printf("--- Parte 1: Calculadora via arreglo de punteros a funcion ---\n");
    leer_double_ptr("Numero A [-999999 a 999999]: ", &a, -999999.0, 999999.0, 8);
    leer_double_ptr("Numero B [-999999 a 999999]: ", &b, -999999.0, 999999.0, 8);
    printf("Elija operacion (1=Suma, 2=Resta, 3=Mult, 4=Div): ");
    op = leer_opcion_num('1', '4') - 1;

    if (op == 3 && fabs(b) < 1e-12) {
        printf("Error: division por cero.\n");
    } else {
        /* Llamada indirecta a traves del puntero almacenado en ops[op] */
        printf("%s(%.2f, %.2f) = %.4f\n", noms[op], a, b, ops[op](a, b));
    }

    printf("\n--- Parte 2: Ordenamiento generico con callback ---\n");
    ordenar_con_callback(datos, 8, cmp_asc);
    printf("Ascendente : ");
    for (i = 0; i < 8; i++) printf("%d ", *(datos + i));
    printf("\n");

    ordenar_con_callback(datos, 8, cmp_desc);
    printf("Descendente: ");
    for (i = 0; i < 8; i++) printf("%d ", *(datos + i));
    printf("\n\n");

    pausar_tecla();
    Finalizar();
    return 0;
}
