/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 11:
 * PUNTEROS CON 'const' (const double *, double * const, const double * const)
 *
 * TEORIA RAPIDA (TRUCAZO: leelo SIEMPRE de derecha a izquierda):
 *   1) const double *p   -> "p es un puntero a un double constante"
 *      - SI puedes mover p (p++ para recorrer un arreglo).
 *      - NO puedes modificar *p (*p = 10 da error de compilacion).
 *      - Uso real: funciones que SOLO LEEN (imprimir, promediar, buscar).
 *
 *   2) double * const p  -> "p es un puntero constante a un double"
 *      - NO puedes mover p (p++ da error; siempre apunta al mismo bloque).
 *      - SI puedes modificar *p (p[i] = ... o *(p + i) = ...).
 *      - Uso real: garantizar que el puntero base del arreglo nunca se pierda.
 *
 *   3) const double * const p -> ni puedes mover p ni cambiar *p.
 *
 * EJERCICIO PRACTICO (de la guia de notas, resuelto rapido con punteros):
 *   Cargar notas [0..20] de N alumnos, calcular promedio y mejor nota usando
 *   (const double *), aplicar un bono de puntos usando (double * const), y
 *   mostrar el antes y despues.
 * ============================================================================ */
#include "validaciones_punteros.h"

/* ----------------------------------------------------------------------------
 * Funcion: mostrar_notas
 * Para que sirve: Imprime todas las notas del arreglo.
 * Por que usa (const double *notas):
 *   'const' promete al compilador que esta funcion JAMAS modificara una nota.
 *   Si alguien intentara escribir (*p = 0) adentro, el compilador lo detiene.
 * ---------------------------------------------------------------------------- */
static void mostrar_notas(const double *notas, int n, const char *titulo) {
    const double *p = notas;
    const double *fin = notas + n;
    int i = 1;
    printf("\n--- %s ---\n", titulo);
    while (p < fin) {
        printf("  Alumno %2d: %5.2f (%s)\n", i++, *p, (*p >= 10.0) ? "Aprobado" : "Reprobado");
        p++; /* Permitido: el puntero 'p' NO es constante, lo constante es *p */
    }
}

/* ----------------------------------------------------------------------------
 * Funcion: estadisticas_notas
 * Para que sirve: Calcula promedio, cantidad de aprobados y direccion de la
 *                 mejor nota en una sola pasada.
 * Por que mezcla (const double *notas) con punteros de salida (double *, int *):
 *   - 'notas' es solo lectura -> lleva const.
 *   - 'prom', 'aprob' y 'mejor_ptr' SI se modifican para devolver resultados
 *     a main() -> NO llevan const.
 * ---------------------------------------------------------------------------- */
static void estadisticas_notas(const double *notas, int n,
                               double *prom, int *aprob, const double **mejor_ptr) {
    const double *p;
    double suma = 0.0;
    *aprob = 0;
    *mejor_ptr = notas; /* Inicialmente asumimos que la mejor es la primera */

    for (p = notas; p < notas + n; p++) {
        suma += *p;
        if (*p >= 10.0) (*aprob)++;
        if (*p > **mejor_ptr) *mejor_ptr = p;
    }
    *prom = suma / n;
}

/* ----------------------------------------------------------------------------
 * Funcion: aplicar_bono
 * Para que sirve: Suma 'bono' puntos a cada nota (con tope en 20.0).
 * Por que usa (double * const base):
 *   'base' es un puntero CONSTANTE: siempre apunta al inicio del arreglo
 *   (no se puede hacer base++), pero SI permite modificar *(base + i).
 * ---------------------------------------------------------------------------- */
static void aplicar_bono(double * const base, int n, double bono) {
    int i;
    for (i = 0; i < n; i++) {
        *(base + i) += bono;
        if (*(base + i) > 20.0) *(base + i) = 20.0;
    }
}

int main(void) {
    double *notas = NULL;
    double promedio = 0.0, bono = 0.0;
    const double *mejor = NULL;
    int n = 0, i, aprobados = 0;

    Iniciar();

    printf("=== PUNTEROS 11: PUNTEROS CONST (const T * vs T * const) ===\n\n");
    leer_entero_ptr("Cantidad de alumnos [2 a 20]: ", &n, 2, 20, 2);

    notas = (double *)malloc((size_t)n * sizeof(double));
    if (!notas) {
        printf("Error: sin memoria.\n");
        pausar_tecla();
        Finalizar();
        return 1;
    }

    for (i = 0; i < n; i++) {
        char msg[40];
        sprintf(msg, "  Nota alumno %d [0 a 20]: ", i + 1);
        leer_double_ptr(msg, notas + i, 0.0, 20.0, 5);
    }

    mostrar_notas(notas, n, "NOTAS ORIGINALES");
    estadisticas_notas(notas, n, &promedio, &aprobados, &mejor);
    printf("\nPromedio: %.2f | Aprobados: %d/%d | Mejor nota: %.2f (Alumno %ld)\n",
           promedio, aprobados, n, *mejor, (long)(mejor - notas) + 1);

    leer_double_ptr("\nBono a sumar a todos [0 a 5]: ", &bono, 0.0, 5.0, 4);
    if (bono > 0.0) {
        aplicar_bono(notas, n, bono);
        mostrar_notas(notas, n, "NOTAS CON BONO");
        estadisticas_notas(notas, n, &promedio, &aprobados, &mejor);
        printf("\nNuevo promedio: %.2f | Aprobados: %d/%d | Mejor: %.2f (Alumno %ld)\n",
               promedio, aprobados, n, *mejor, (long)(mejor - notas) + 1);
    }

    printf("\n");
    free(notas);
    pausar_tecla();
    Finalizar();
    return 0;
}
