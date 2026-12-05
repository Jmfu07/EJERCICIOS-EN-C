/* ============================================================================
 * GUIA DE EJERCICIOS 16 (ARCHIVOS) - EJERCICIO 08:
 * Sistema de inventario con ARCHIVOS BINARIOS (fwrite, fread, fseek, ftell)
 * SIN ESTRUCTURAS: cada registro se guarda como 4 campos fijos consecutivos
 * (int codigo + char nombre[40] + int stock + double precio), evitando padding
 * de memoria y bytes basura en disco.
 * ============================================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>

#define ARCH_BIN  "inventario.dat"
#define ARCH_TMP  "inventario_tmp.dat"
#define NOM_LEN   40
#define REG_BYTES ((long)(sizeof(int) + NOM_LEN + sizeof(int) + sizeof(double)))

static int leer_int_rango(const char *msg, int min, int max) {
    char buf[32]; long v; char *fin;
    for (;;) {
        printf("%s [%d a %d]: ", msg, min, max);
        if (!fgets(buf, sizeof buf, stdin)) exit(0);
        v = strtol(buf, &fin, 10);
        if (fin != buf && (*fin == '\n' || *fin == '\r' || *fin == '\0') && v >= min && v <= max)
            return (int)v;
        printf("  Error: valor invalido.\n");
    }
}

static double leer_double_pos(const char *msg) {
    char buf[32]; double v; char *fin;
    for (;;) {
        printf("%s: ", msg);
        if (!fgets(buf, sizeof buf, stdin)) exit(0);
        v = strtod(buf, &fin);
        if (fin != buf && (*fin == '\n' || *fin == '\r' || *fin == '\0') && v > 0.0) return v;
        printf("  Error: ingrese un precio mayor a 0.\n");
    }
}

/* Lee un registro completo campo por campo desde el archivo binario. */
static int leer_reg(FILE *f, int *cod, char *nom, int *stock, double *precio) {
    return fread(cod, sizeof(int), 1, f) == 1
        && fread(nom, 1, NOM_LEN, f) == NOM_LEN
        && fread(stock, sizeof(int), 1, f) == 1
        && fread(precio, sizeof(double), 1, f) == 1;
}

/* Escribe un registro completo campo por campo en el archivo binario. */
static void escribir_reg(FILE *f, int cod, const char *nom, int stock, double precio) {
    char nom_fijo[NOM_LEN];
    memset(nom_fijo, 0, sizeof nom_fijo);
    strncpy(nom_fijo, nom, NOM_LEN - 1);
    fwrite(&cod, sizeof(int), 1, f);
    fwrite(nom_fijo, 1, NOM_LEN, f);
    fwrite(&stock, sizeof(int), 1, f);
    fwrite(&precio, sizeof(double), 1, f);
}

static void agregar_producto(void) {
    int cod, stock;
    double precio;
    char nom[NOM_LEN];
    FILE *f = fopen(ARCH_BIN, "ab");
    if (!f) { printf("  [Error] No se pudo abrir '%s'.\n", ARCH_BIN); return; }
    cod = leer_int_rango("  Codigo", 1, 99999);
    printf("  Nombre del producto: ");
    if (!fgets(nom, sizeof nom, stdin)) { fclose(f); return; }
    nom[strcspn(nom, "\r\n")] = '\0';
    if (nom[0] == '\0') strcpy(nom, "SinNombre");
    stock  = leer_int_rango("  Stock inicial", 0, 100000);
    precio = leer_double_pos("  Precio unitario ($)");
    escribir_reg(f, cod, nom, stock, precio);
    fclose(f);
    printf("  [OK] Producto guardado en binario (%ld bytes).\n", REG_BYTES);
}

static void listar_productos(void) {
    FILE *f = fopen(ARCH_BIN, "rb");
    int cod, stock, n = 0;
    double precio;
    char nom[NOM_LEN];
    long total_bytes;
    if (!f) { printf("  (Inventario vacio)\n"); return; }
    fseek(f, 0, SEEK_END);
    total_bytes = ftell(f);
    rewind(f);
    printf("\n%-6s | %-28s | %-6s | %-10s\n", "COD", "PRODUCTO", "STOCK", "PRECIO");
    printf("-------+------------------------------+--------+-----------\n");
    while (leer_reg(f, &cod, nom, &stock, &precio)) {
        nom[NOM_LEN - 1] = '\0';
        printf("%-6d | %-28s | %-6d | $%9.2f\n", cod, nom, stock, precio);
        n++;
    }
    printf("Total registros: %d (%ld bytes)\n", n, total_bytes);
    fclose(f);
}

static void modificar_producto(void) {
    FILE *f = fopen(ARCH_BIN, "r+b");
    int cod, rcod, stock, hallado = 0;
    double precio;
    char nom[NOM_LEN];
    if (!f) { printf("  (Inventario vacio)\n"); return; }
    cod = leer_int_rango("  Codigo a modificar", 1, 99999);
    while (leer_reg(f, &rcod, nom, &stock, &precio)) {
        if (rcod == cod) {
            nom[NOM_LEN - 1] = '\0';
            printf("  Actual: %s | Stock: %d | Precio: $%.2f\n", nom, stock, precio);
            stock  = leer_int_rango("  Nuevo stock", 0, 100000);
            precio = leer_double_pos("  Nuevo precio ($)");
            fseek(f, -REG_BYTES, SEEK_CUR);
            escribir_reg(f, rcod, nom, stock, precio);
            hallado = 1;
            break;
        }
    }
    fclose(f);
    printf(hallado ? "  [OK] Producto actualizado in-place con fseek.\n" : "  [Aviso] Codigo no encontrado.\n");
}

static void eliminar_producto(void) {
    FILE *fin = fopen(ARCH_BIN, "rb"), *fout;
    int cod, rcod, stock, hallado = 0;
    double precio;
    char nom[NOM_LEN];
    if (!fin) { printf("  (Inventario vacio)\n"); return; }
    fout = fopen(ARCH_TMP, "wb");
    if (!fout) { fclose(fin); return; }
    cod = leer_int_rango("  Codigo a eliminar", 1, 99999);
    while (leer_reg(fin, &rcod, nom, &stock, &precio)) {
        if (rcod == cod) { hallado = 1; continue; }
        escribir_reg(fout, rcod, nom, stock, precio);
    }
    fclose(fin);
    fclose(fout);
    if (hallado) {
        remove(ARCH_BIN);
        rename(ARCH_TMP, ARCH_BIN);
        printf("  [OK] Producto eliminado.\n");
    } else {
        remove(ARCH_TMP);
        printf("  [Aviso] Codigo no encontrado.\n");
    }
}

int main(void) {
    int op;
    for (;;) {
        printf("\n=== ARCHIVOS 08: INVENTARIO BINARIO CRUD (%s) ===\n", ARCH_BIN);
        printf("1. Agregar producto\n2. Listar inventario\n3. Modificar (fseek)\n4. Eliminar\n0. Salir\nOpcion: ");
        do { op = _getch(); if (op == 0 || op == 0xE0) { _getch(); op = 0; } } while (op < '0' || op > '4');
        printf("%c\n", op);
        op -= '0';
        if (op == 0) break;
        if (op == 1) agregar_producto();
        else if (op == 2) listar_productos();
        else if (op == 3) modificar_producto();
        else if (op == 4) eliminar_producto();
    }
    return 0;
}
