/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 08:
 * Arreglo dinamico de estructuras con punteros y operador flecha (->):
 *   Cuando 'p' es un puntero a struct (Estudiante *p), escribir p->promedio
 *   es una forma mas limpia de escribir (*p).promedio.
 *   Pasar punteros a structs evita copiar estructuras grandes en memoria y
 *   permite modificar el registro original directamente.
 * ============================================================================ */
#include "validaciones_punteros.h"

typedef struct {
    int cedula;
    char nombre[40];
    double promedio;
} Estudiante;

/* ----------------------------------------------------------------------------
 * Funcion: buscar_por_cedula
 * Para que sirve: Busca un estudiante por su cedula en el arreglo dinamico.
 * Por que retorna (Estudiante *):
 *   Devuelve un puntero directo al registro dentro del arreglo (o NULL si no
 *   existe). Asi main() puede actualizar hallado->promedio directamente sin
 *   tener que volver a buscar ni copiar la estructura.
 * ---------------------------------------------------------------------------- */
static Estudiante *buscar_por_cedula(Estudiante *lista, int n, int ced) {
    Estudiante *p;
    for (p = lista; p < lista + n; p++) {
        if (p->cedula == ced) return p;
    }
    return NULL;
}

/* ----------------------------------------------------------------------------
 * Funcion: ordenar_por_promedio
 * Para que sirve: Ordena el arreglo de estudiantes de mayor a menor promedio.
 * Por que usa (Estudiante *lista):
 *   Modifica el arreglo en el heap usando aritmetica de punteros: (lista + j)
 *   avanza exactamente sizeof(Estudiante) bytes por cada elemento.
 * ---------------------------------------------------------------------------- */
static void ordenar_por_promedio(Estudiante *lista, int n) {
    int i, j;
    for (i = 0; i < n - 1; i++) {
        for (j = 0; j < n - 1 - i; j++) {
            if ((lista + j)->promedio < (lista + j + 1)->promedio) {
                Estudiante tmp = *(lista + j);
                *(lista + j) = *(lista + j + 1);
                *(lista + j + 1) = tmp;
            }
        }
    }
}

/* ----------------------------------------------------------------------------
 * Funcion: mostrar_estudiantes
 * Para que sirve: Imprime la tabla de estudiantes.
 * Por que usa (const Estudiante *lista):
 *   Garantiza que la funcion de impresion solo lee los registros.
 * ---------------------------------------------------------------------------- */
static void mostrar_estudiantes(const Estudiante *lista, int n) {
    const Estudiante *p;
    printf("\n%-10s | %-28s | %8s\n", "CEDULA", "NOMBRE", "PROMEDIO");
    printf("-----------+------------------------------+---------\n");
    for (p = lista; p < lista + n; p++) {
        printf("%-10d | %-28s | %8.2f\n", p->cedula, p->nombre, p->promedio);
    }
}

int main(void) {
    Estudiante *lista = NULL, *hallado = NULL;
    int n = 0, i, ced = 0;

    Iniciar();

    printf("=== PUNTEROS 08: ESTRUCTURAS DINAMICAS CON OPERADOR FLECHA (->) ===\n\n");
    leer_entero_ptr("Cantidad de estudiantes [1 a 20]: ", &n, 1, 20, 2);

    lista = (Estudiante *)malloc((size_t)n * sizeof(Estudiante));
    if (!lista) {
        printf("Error: sin memoria disponible.\n");
        pausar_tecla();
        Finalizar();
        return 1;
    }

    for (i = 0; i < n; i++) {
        /* 'e' apunta al estudiante i; modificamos sus campos directamente con -> */
        Estudiante *e = lista + i;
        printf("\nEstudiante %d:\n", i + 1);
        for (;;) {
            leer_entero_ptr("  Cedula [100000 a 39999999]: ", &e->cedula, 100000, 39999999, 8);
            if (!buscar_por_cedula(lista, i, e->cedula)) break;
            printf("  Error: esa cedula ya fue registrada.\n");
        }
        leer_cadena_ptr("  Nombre [2 a 35 letras]: ", e->nombre, 2, 35, VP_TEXTO);
        leer_double_ptr("  Promedio [0 a 20]: ", &e->promedio, 0.0, 20.0, 5);
    }

    ordenar_por_promedio(lista, n);
    mostrar_estudiantes(lista, n);

    leer_entero_ptr("\nIngrese cedula para actualizar promedio (0 para omitir): ", &ced, 0, 39999999, 8);
    if (ced > 0) {
        hallado = buscar_por_cedula(lista, n, ced);
        if (hallado) {
            printf("  Encontrado: %s (promedio actual: %.2f)\n", hallado->nombre, hallado->promedio);
            leer_double_ptr("  Nuevo promedio [0 a 20]: ", &hallado->promedio, 0.0, 20.0, 5);
            ordenar_por_promedio(lista, n);
            mostrar_estudiantes(lista, n);
        } else {
            printf("  No se encontro esa cedula.\n");
        }
    }

    free(lista);
    printf("\n");
    pausar_tecla();
    Finalizar();
    return 0;
}
