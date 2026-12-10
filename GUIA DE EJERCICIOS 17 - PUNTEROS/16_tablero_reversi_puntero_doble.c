/*
EJERCICIO N1 PARCIAL N3
JUAN MEDINA V-31708027
ELABORADO 09-12-2026

En un motor de inteligencia de juegos de mesa, al colocar una ficha en una coordenada
todas las fichas rivales encerradas en linea recta (horizontal, vertical o diagonal)
cambian de dueno.

Requerimiento:
Dada una matriz dinamica char **tablero, de tamano 8 x 8 ('B', 'N', '.'), implemente una
funcion recursiva que evalue una jugada en (x,y), recorra recursivamente las 8 direcciones
mediante punteros para verificar si encierra fichas contrarias y voltee automaticamente
todas las fichas capturadas.
*/

/* ============================================================================
 * TEORIA: PUNTERO A PUNTERO (char **) EXPLICADO CON EL TABLERO
 *
 * Un tablero 8x8 dinamico NO es un bloque de 64 chars: son 9 reservas separadas.
 *
 *   tablero (char **)          Vector de filas (char *)        Casillas de cada fila (char)
 *   +--------+                 0x6000: [ 0x7100 ] ----------> 0x7100: [B][N][.][.][.][.][.][.]  Fila 0
 *   | 0x6000 | --------------> 0x6008: [ 0x7200 ] ----------> 0x7200: [.][.][.][.][.][.][.][.]  Fila 1
 *   +--------+                 0x6010: [ 0x7300 ] ----------> 0x7300: ...                       Fila 2
 *
 *   - 'tablero' guarda la direccion de un VECTOR DE PUNTEROS (un char * por fila).
 *   - Cada *(tablero + f) es un char * que apunta al inicio de la fila f.
 *   - La casilla (f, c) es:   *( *(tablero + f) + c )    ==    tablero[f][c]
 *       1) tablero + f              -> direccion del puntero de la fila f
 *       2) *(tablero + f)           -> donde empieza la fila f   (un char *)
 *       3) *(tablero + f) + c       -> direccion de la casilla c de esa fila
 *       4) *( *(tablero + f) + c )  -> el caracter 'B', 'N' o '.'
 *
 * LOS USOS REALES DE ** (en este ejercicio aparecen los dos primeros):
 *   1) Matriz dinamica: filas x columnas decididas en ejecucion (crear_tablero).
 *   2) Pasar la matriz a una funcion: basta UN solo char ** (no hay que pasar columnas).
 *   3) Cambiar un puntero de main() desde otra funcion (&vec -> int **, &pila -> Nodo **).
 *   4) Lista de cadenas: char **nombres (cada casilla apunta a un texto distinto).
 *   5) Funciones de la libreria que "devuelven" un puntero: strtol(b, &fin, 10).
 *
 * REGLA DE ORO: al liberar, primero cada fila y al final el vector de filas;
 * si haces free(tablero) primero, pierdes las direcciones de las filas (fuga).
 *
 * IDEA DE LA RECURSIVIDAD (reglas del Reversi / Othello):
 *   Desde (f,c) se camina en una direccion (df,dc) mientras haya fichas RIVALES.
 *   - Si al final aparece una ficha PROPIA  -> todas las rivales del camino se voltean.
 *   - Si aparece '.' o se sale del tablero  -> no hay captura, no se voltea nada.
 *   El volteo se hace al REGRESAR de la recursion (cuando ya se sabe que hay cierre),
 *   por eso nunca hay que deshacer nada si la linea falla.
 * ============================================================================ */
#include "validaciones_punteros.h"

#define TAM 8

/* 8 direcciones: arriba-izq, arriba, arriba-der, izq, der, abajo-izq, abajo, abajo-der */
static const int DF[8] = { -1, -1, -1,  0, 0,  1, 1, 1 };
static const int DC[8] = { -1,  0,  1, -1, 1, -1, 0, 1 };

/* ----------------------------------------------------------------------------
 * Funcion: crear_tablero
 * Para que sirve: Reserva el vector de filas y cada fila (todo en '.') con calloc.
 * Por que retorna (char **): el llamador solo necesita UNA direccion para llegar
 * a las 64 casillas. Si una fila falla, libera las ya creadas (rollback).
 * ---------------------------------------------------------------------------- */
static char **crear_tablero(int n) {
    char **t = (char **)malloc((size_t)n * sizeof(char *));
    int i, j;
    if (!t) return NULL;
    for (i = 0; i < n; i++) {
        *(t + i) = (char *)malloc((size_t)n);
        if (!*(t + i)) {
            for (j = 0; j < i; j++) free(*(t + j));
            free(t);
            return NULL;
        }
        for (j = 0; j < n; j++) *(*(t + i) + j) = '.';
    }
    return t;
}

/* Libera primero cada fila y despues el vector de filas (orden inverso a crear). */
static void liberar_tablero(char **t, int n) {
    int i;
    if (!t) return;
    for (i = 0; i < n; i++) free(*(t + i));
    free(t);
}

/* ----------------------------------------------------------------------------
 * Funcion: linea (RECURSIVA, una sola direccion)
 * Para que sirve: Camina desde (f,c) en la direccion (df,dc). Si encuentra fichas
 * rivales seguidas y luego una propia, las voltea AL REGRESAR de la recursion.
 * Retorna: -1 sin cierre (no se toco nada), o la cantidad de fichas volteadas.
 * Por que usa (char *celda): apunta DIRECTO a la casilla, asi la leemos y la
 * modificamos (*celda = jug) sin repetir *(*(t + f) + c) varias veces.
 * ---------------------------------------------------------------------------- */
static int linea(char **t, int f, int c, int df, int dc, char jug, char rival) {
    char *celda;
    int r;
    f += df;
    c += dc;
    if (f < 0 || f >= TAM || c < 0 || c >= TAM) return -1;   /* se salio del tablero */
    celda = *(t + f) + c;
    if (*celda == jug)   return 0;                           /* cierre propio hallado */
    if (*celda != rival) return -1;                          /* casilla vacia: no hay cierre */
    r = linea(t, f, c, df, dc, jug, rival);                  /* sigue caminando */
    if (r < 0) return -1;                                    /* la linea fallo: no voltear */
    *celda = jug;                                            /* hay cierre: voltea esta ficha */
    return r + 1;
}

/* ----------------------------------------------------------------------------
 * Funcion: evaluar_dirs (RECURSIVA sobre las 8 direcciones)
 * Para que sirve: Prueba la direccion actual y se llama a si misma con la siguiente.
 * Por que usa (const int *pdf, const int *pdc): dos punteros que avanzan en paralelo
 * por las tablas DF y DC (pdf + 1, pdc + 1), sin indices ni switch de 8 casos.
 * ---------------------------------------------------------------------------- */
static int evaluar_dirs(char **t, int f, int c, char jug, char rival,
                        const int *pdf, const int *pdc, int restantes) {
    int r;
    if (restantes == 0) return 0;
    r = linea(t, f, c, *pdf, *pdc, jug, rival);
    return (r > 0 ? r : 0) + evaluar_dirs(t, f, c, jug, rival, pdf + 1, pdc + 1, restantes - 1);
}

/* ----------------------------------------------------------------------------
 * Funcion: jugar
 * Para que sirve: Evalua una jugada en (f,c). Coloca la ficha solo si captura algo.
 * Retorna: -1 casilla ocupada | 0 jugada sin capturas (invalida) | N fichas volteadas.
 * ---------------------------------------------------------------------------- */
static int jugar(char **t, int f, int c, char jug) {
    char rival = (jug == 'B') ? 'N' : 'B';
    int total;
    if (*(*(t + f) + c) != '.') return -1;
    total = evaluar_dirs(t, f, c, jug, rival, DF, DC, 8);
    if (total > 0) *(*(t + f) + c) = jug;
    return total;
}

/* Imprime el tablero y cuenta las fichas de cada color usando punteros de salida. */
static void mostrar_tablero(char **t, int *nb, int *nn) {
    int i, j;
    *nb = 0;
    *nn = 0;
    printf("\n     1 2 3 4 5 6 7 8\n");
    for (i = 0; i < TAM; i++) {
        printf("  %d  ", i + 1);
        for (j = 0; j < TAM; j++) {
            char ch = *(*(t + i) + j);
            if (ch == 'B') (*nb)++;
            else if (ch == 'N') (*nn)++;
            printf("%c ", ch);
        }
        printf("\n");
    }
    printf("\n  Fichas B: %d | Fichas N: %d\n", *nb, *nn);
}

int main(void) {
    char **tablero;
    char turno = 'N';
    int op, f = 0, c = 0, n, nb, nn;

    Iniciar();

    printf("=== PARCIAL N3 - EJERCICIO 1: REVERSI CON char ** Y RECURSIVIDAD ===\n");
    tablero = crear_tablero(TAM);
    if (!tablero) {
        printf("Error: sin memoria disponible.\n");
        pausar_tecla();
        Finalizar();
        return 1;
    }
    /* Posicion inicial del Reversi: cuatro fichas en el centro */
    *(*(tablero + 3) + 3) = 'B';  *(*(tablero + 3) + 4) = 'N';
    *(*(tablero + 4) + 3) = 'N';  *(*(tablero + 4) + 4) = 'B';

    for (;;) {
        mostrar_tablero(tablero, &nb, &nn);
        printf("\n  Turno de: %c\n", turno);
        printf("  1. Jugar   2. Pasar turno   0. Salir\n  Opcion: ");
        op = leer_opcion_num('0', '2');
        if (op == 0) break;
        if (op == 2) { turno = (turno == 'B') ? 'N' : 'B'; continue; }

        leer_entero_ptr("  Fila    [1 a 8]: ", &f, 1, TAM, 1);
        leer_entero_ptr("  Columna [1 a 8]: ", &c, 1, TAM, 1);
        n = jugar(tablero, f - 1, c - 1, turno);
        if (n < 0) {
            printf("  [Aviso] Esa casilla ya esta ocupada.\n");
        } else if (n == 0) {
            printf("  [Aviso] Jugada invalida: no encierra ninguna ficha rival.\n");
        } else {
            printf("  [OK] %c jugo en (%d,%d) y volteo %d ficha(s).\n", turno, f, c, n);
            turno = (turno == 'B') ? 'N' : 'B';
        }
    }

    liberar_tablero(tablero, TAM);
    pausar_tecla();
    Finalizar();
    return 0;
}
