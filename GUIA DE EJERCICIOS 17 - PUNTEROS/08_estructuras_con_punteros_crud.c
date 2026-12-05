/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 08:
 * ARREGLOS PARALELOS DINAMICOS CON PUNTEROS (CRUD DE ESTUDIANTES SIN STRUCT)
 *
 * TEORIA RAPIDA:
 *   En lugar de usar 'struct', podemos gestionar registros completos usando
 *   arreglos dinamicos paralelos en el heap conectados por el mismo indice 'i':
 *     - int    *cedulas   -> cedula del estudiante i en *(cedulas + i)
 *     - char  **nombres   -> puntero al nombre exacto del estudiante i
 *     - double *promedios -> promedio del estudiante i en *(promedios + i)
 *
 * POR QUE SIRVE ESTO EN LA PRACTICA:
 *   1) Cero estructuras: solo punteros puros (int *, char **, double *).
 *   2) Al buscar una cedula, buscar_por_cedula() devuelve un puntero directo
 *      (int *hallado) y con (hallado - cedulas) obtenemos su indice exacto
 *      para editar *(promedios + idx) al instante.
 *   3) Al ordenar por promedio, intercambiamos cedulas, promedios y solo el
 *      puntero (char *) del nombre sin copiar letras con strcpy().
 * ============================================================================ */
#include "validaciones_punteros.h"

/* ----------------------------------------------------------------------------
 * Funcion: buscar_por_cedula
 * Para que sirve: Busca una cedula en el arreglo dinamico 'cedulas'.
 * Por que retorna (const int *):
 *   Devuelve la direccion exacta donde esta la cedula (o NULL si no existe).
 *   Restando (hallado - cedulas) obtenemos el indice para acceder a los otros
 *   dos arreglos paralelos (nombres y promedios).
 * ---------------------------------------------------------------------------- */
static const int *buscar_por_cedula(const int *cedulas, int n, int ced) {
    const int *p;
    for (p = cedulas; p < cedulas + n; p++) {
        if (*p == ced) return p;
    }
    return NULL;
}

/* ----------------------------------------------------------------------------
 * Funcion: ordenar_por_promedio
 * Para que sirve: Ordena los tres arreglos paralelos de mayor a menor promedio.
 * Por que recibe (int *cedulas, char **nombres, double *promedios):
 *   Cuando dos promedios se intercambian, debemos intercambiar la misma
 *   posicion en los 3 punteros para mantener sincronizado cada estudiante.
 * ---------------------------------------------------------------------------- */
static void ordenar_por_promedio(int *cedulas, char **nombres, double *promedios, int n) {
    int i, j;
    for (i = 0; i < n - 1; i++) {
        for (j = 0; j < n - 1 - i; j++) {
            if (*(promedios + j) < *(promedios + j + 1)) {
                int    tc = *(cedulas + j);
                char  *tn = *(nombres + j);
                double tp = *(promedios + j);
                *(cedulas + j)   = *(cedulas + j + 1);   *(cedulas + j + 1)   = tc;
                *(nombres + j)   = *(nombres + j + 1);   *(nombres + j + 1)   = tn;
                *(promedios + j) = *(promedios + j + 1); *(promedios + j + 1) = tp;
            }
        }
    }
}

/* Imprime la tabla de estudiantes sin modificar ninguno de los 3 arreglos. */
static void mostrar_estudiantes(const int *cedulas, char * const *nombres, const double *promedios, int n) {
    int i;
    printf("\n%-10s | %-28s | %8s\n", "CEDULA", "NOMBRE", "PROMEDIO");
    printf("-----------+------------------------------+---------\n");
    for (i = 0; i < n; i++) {
        printf("%-10d | %-28s | %8.2f\n", *(cedulas + i), *(nombres + i), *(promedios + i));
    }
}

/* Libera los nombres individuales y los tres arreglos dinamicos en orden. */
static void liberar_todo(int *cedulas, char **nombres, double *promedios, int n) {
    int i;
    if (nombres) {
        for (i = 0; i < n; i++) free(*(nombres + i));
        free(nombres);
    }
    free(cedulas);
    free(promedios);
}

int main(void) {
    int    *cedulas   = NULL;
    char  **nombres   = NULL;
    double *promedios = NULL;
    char buf[VP_TAM_BUF];
    const int *hallado;
    int n = 0, i, ced = 0;

    Iniciar();

    printf("=== PUNTEROS 08: CRUD DE ESTUDIANTES CON ARREGLOS PARALELOS (SIN STRUCT) ===\n\n");
    leer_entero_ptr("Cantidad de estudiantes [1 a 20]: ", &n, 1, 20, 2);

    cedulas   = (int *)malloc((size_t)n * sizeof(int));
    nombres   = (char **)calloc((size_t)n, sizeof(char *));
    promedios = (double *)malloc((size_t)n * sizeof(double));
    if (!cedulas || !nombres || !promedios) {
        liberar_todo(cedulas, nombres, promedios, n);
        printf("Error: sin memoria disponible.\n");
        pausar_tecla();
        Finalizar();
        return 1;
    }

    for (i = 0; i < n; i++) {
        size_t len;
        printf("\nEstudiante %d:\n", i + 1);
        for (;;) {
            leer_entero_ptr("  Cedula [100000 a 39999999]: ", cedulas + i, 100000, 39999999, 8);
            if (!buscar_por_cedula(cedulas, i, *(cedulas + i))) break;
            printf("  Error: esa cedula ya fue registrada.\n");
        }
        leer_cadena_ptr("  Nombre [2 a 35 letras]: ", buf, 2, 35, VP_TEXTO);
        len = strlen(buf);
        *(nombres + i) = (char *)malloc(len + 1);
        if (!*(nombres + i)) {
            liberar_todo(cedulas, nombres, promedios, n);
            printf("Error: sin memoria.\n");
            pausar_tecla();
            Finalizar();
            return 1;
        }
        memcpy(*(nombres + i), buf, len + 1);
        leer_double_ptr("  Promedio [0 a 20]: ", promedios + i, 0.0, 20.0, 5);
    }

    ordenar_por_promedio(cedulas, nombres, promedios, n);
    mostrar_estudiantes(cedulas, nombres, promedios, n);

    leer_entero_ptr("\nIngrese cedula para actualizar promedio (0 para omitir): ", &ced, 0, 39999999, 8);
    if (ced > 0) {
        hallado = buscar_por_cedula(cedulas, n, ced);
        if (hallado) {
            int idx = (int)(hallado - cedulas);
            printf("  Encontrado: %s (promedio actual: %.2f)\n", *(nombres + idx), *(promedios + idx));
            leer_double_ptr("  Nuevo promedio [0 a 20]: ", promedios + idx, 0.0, 20.0, 5);
            ordenar_por_promedio(cedulas, nombres, promedios, n);
            mostrar_estudiantes(cedulas, nombres, promedios, n);
        } else {
            printf("  No se encontro esa cedula.\n");
        }
    }

    liberar_todo(cedulas, nombres, promedios, n);
    printf("\n");
    pausar_tecla();
    Finalizar();
    return 0;
}
