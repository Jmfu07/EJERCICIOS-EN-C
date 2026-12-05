/* ============================================================================
 * GUIA DE EJERCICIOS 17 (PUNTEROS) - EJERCICIO 03:
 * CADENAS DE TEXTO CON PUNTEROS (char * y const char *)
 *
 * TEORIA RAPIDA (como vive una cadena en memoria):
 *   En C NO existe el tipo 'string'. Una cadena es una fila de 'char' seguidos
 *   que termina con el caracter nulo '\0' (codigo 0):
 *     "HOLA" -> ['H']['O']['L']['A']['\0']
 *
 * POR QUE SIRVE MANEJAR CADENAS CON char *:
 *   1) No necesitas pasar la longitud a cada funcion: avanzas (p++) hasta '\0'.
 *   2) Puedes trabajar sobre una subcadena sin copiar nada (por ejemplo,
 *      pasando (s + 3) apuntas directo a partir de la cuarta letra).
 *   3) Asi funcionan por dentro strlen, strcpy, strcat, strcmp y tu propio
 *      validador tecla por tecla leer_tec_ptr() en validaciones_punteros.h.
 * ============================================================================ */
#include "validaciones_punteros.h"

/* ----------------------------------------------------------------------------
 * Funcion: mi_strlen
 * Para que sirve: Calcula la longitud de una cadena sin contar el '\0'.
 * Por que usa punteros (const char *s):
 *   Avanzamos 'p' hasta '\0' y restamos (p - s). La resta de dos punteros
 *   sobre la misma cadena devuelve cuantos caracteres hay entre ambos.
 * ---------------------------------------------------------------------------- */
static size_t mi_strlen(const char *s) {
    const char *p = s;
    while (*p != '\0') p++;
    return (size_t)(p - s);
}

/* ----------------------------------------------------------------------------
 * Funcion: mi_strcpy
 * Para que sirve: Copia la cadena 'src' completa (incluyendo '\0') en 'dst'.
 * Por que usa (char *dst, const char *src):
 *   - 'dst' se modifica, por eso NO es const.
 *   - 'src' solo se lee, por eso SI es const.
 *   - Guardamos 'inicio = dst' antes de mover 'dst' para devolver el inicio.
 * ---------------------------------------------------------------------------- */
static char *mi_strcpy(char *dst, const char *src) {
    char *inicio = dst;
    while ((*dst++ = *src++) != '\0') {}
    return inicio;
}

/* ----------------------------------------------------------------------------
 * Funcion: mi_strcat
 * Para que sirve: Agrega 'src' al final de 'dst'.
 * Por que usa un puntero 'p':
 *   'p' busca el '\0' final de 'dst' y desde alli copia 'src' encima de ese
 *   '\0', escribiendo el nuevo terminador al concluir.
 * ---------------------------------------------------------------------------- */
static char *mi_strcat(char *dst, const char *src) {
    char *p = dst;
    while (*p != '\0') p++;
    while ((*p++ = *src++) != '\0') {}
    return dst;
}

/* ----------------------------------------------------------------------------
 * Funcion: mi_strcmp
 * Para que sirve: Compara dos cadenas lexicograficamente (0 si son iguales,
 *                 < 0 si a < b, > 0 si a > b).
 * Por que usa punteros (const char *a, const char *b):
 *   Avanza ambos punteros en paralelo mientras los caracteres coincidan y no
 *   lleguen a '\0', y devuelve la diferencia de los bytes donde difieren.
 * ---------------------------------------------------------------------------- */
static int mi_strcmp(const char *a, const char *b) {
    while (*a && (*a == *b)) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}

/* ----------------------------------------------------------------------------
 * Funcion: mi_strrev
 * Para que sirve: Invierte la cadena en su propio espacio de memoria.
 * Por que usa dos punteros (izq y der):
 *   'izq' empieza al principio y 'der' en el ultimo caracter util (antes de '\0').
 *   Se intercambian caracteres acercando ambos punteros hasta cruzarse.
 * ---------------------------------------------------------------------------- */
static void mi_strrev(char *s) {
    char *izq = s, *der = s + mi_strlen(s);
    if (der == izq) return;
    der--;
    while (izq < der) {
        char t = *izq;
        *izq = *der;
        *der = t;
        izq++;
        der--;
    }
}

/* ----------------------------------------------------------------------------
 * Funcion: contar_vc
 * Para que sirve: Cuenta cuantas vocales y consonantes tiene una cadena.
 * Por que usa punteros (int *vocales, int *consonantes):
 *   Para devolver ambos conteos a la vez modificando las variables de main().
 * ---------------------------------------------------------------------------- */
static void contar_vc(const char *s, int *vocales, int *consonantes) {
    *vocales = 0;
    *consonantes = 0;
    for (; *s != '\0'; s++) {
        unsigned char uc = (unsigned char)*s;
        if (isalpha(uc)) {
            int c = tolower(uc);
            if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u') (*vocales)++;
            else (*consonantes)++;
        }
    }
}

int main(void) {
    /* Con maximo 60 chars en s1 y 60 en s2, copia[160] tiene espacio de sobra
     * para s1 + " " + s2 + '\0' (60 + 1 + 60 + 1 = 122 <= 160). */
    char s1[80], s2[80], copia[160];
    int voc = 0, cons = 0, cmp;

    Iniciar();

    printf("=== PUNTEROS 03: CADENAS CON CHAR * ===\n\n");
    leer_cadena_ptr("Ingrese cadena 1 [1 a 60 chars]: ", s1, 1, 60, VP_CUALQ);
    leer_cadena_ptr("Ingrese cadena 2 [1 a 60 chars]: ", s2, 1, 60, VP_CUALQ);

    printf("\nLongitudes -> s1: %u | s2: %u\n", (unsigned)mi_strlen(s1), (unsigned)mi_strlen(s2));

    cmp = mi_strcmp(s1, s2);
    printf("Comparacion (mi_strcmp): %s\n",
           cmp == 0 ? "IGUALES" : (cmp < 0 ? "s1 < s2" : "s1 > s2"));

    mi_strcpy(copia, s1);
    mi_strcat(copia, " ");
    mi_strcat(copia, s2);
    printf("Concatenada (mi_strcpy + mi_strcat): \"%s\"\n", copia);

    contar_vc(copia, &voc, &cons);
    printf("Vocales: %d | Consonantes: %d\n", voc, cons);

    mi_strrev(copia);
    printf("Invertida (mi_strrev): \"%s\"\n\n", copia);

    pausar_tecla();
    Finalizar();
    return 0;
}
