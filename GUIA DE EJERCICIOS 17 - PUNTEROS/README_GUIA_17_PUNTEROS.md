# GUIA DE EJERCICIOS 17 — PUNTEROS EN C (Guía de Estudio Completa y Específica)

---

## 1. ¿Qué es un puntero de verdad? (Con direcciones reales)

Imagina la memoria RAM como un edificio de **casilleros numerados**. Cuando declaras una variable normal y un puntero:

```c
int x = 25;
int *p = &x;
```

En la memoria RAM existen **dos cajas distintas**:

```text
Caja de x (vive en 0x1004)          Caja de p (vive en 0x2000)
+------------------------+          +------------------------+
|           25           |  <-----  |         0x1004         |
+------------------------+          +------------------------+
  x    vale 25                        p   vale 0x1004 (dirección de x)
  &x   vale 0x1004                    *p  abre 0x1004 -> vale 25
                                      &p  vale 0x2000 (dirección del propio p)
```

### Los dos operadores clave (`&` y `*`)
- **`&` (dirección de):** pregunta *"¿en qué casillero vive esta variable?"* (`&x` → `0x1004`).
- **`*` tiene DOS significados completamente distintos según dónde esté:**
  1. **En una declaración (`int *p;`):** solo avisa al compilador que `p` guardará direcciones de `int`.
  2. **En una expresión (`*p = 99;` o `y = *p;`):** significa *"ve a la dirección que guarda `p` (`0x1004`), abre esa caja y lee o cambia su contenido"*. Hacer `*p = 99;` cambia `x` a `99`.

### ¿Para qué sirve guardar direcciones o cambiar cosas en la memoria?
1. **Modificar variables reales desde otra función:** en C las funciones reciben *copias*. Sin punteros, `intercambiar(&x, &y)` o `leer_entero_ptr(..., &x, ...)` jamás podrían cambiar `x` en `main()`.
2. **Devolver varios resultados en una sola llamada:** un solo `return` no alcanza para devolver `cociente` y `resto`, o `minimo` y `maximo`, o `fila` y `columna`; con punteros de salida llenas varias variables de `main()` de un golpe.
3. **No desperdiciar RAM copiando bloques grandes:** pasar la dirección inicial de un arreglo de 10 000 enteros mueve solo 8 bytes en lugar de copiar 40 000 bytes.
4. **Reservar memoria exacta en tiempo de ejecución (`malloc` / `realloc`):** cuando el usuario decide en vivo cuántos datos va a cargar.
5. **Conectar o reordenar datos sin moverlos:** ordenar nombres intercambiando solo direcciones (`char **`) o enlazar nodos (`ant` / `sig`).
6. **Hablar con el sistema operativo:** tu bloqueo Win32 recibe de Windows `KBDLLHOOKSTRUCT *k` para inspeccionar cada tecla física en RAM.

---

## 2. Cada tipo de puntero en C explicado al detalle (con trazas y cajas)

### Tipo 1: Puntero simple (`int *`, `double *`) — Paso por referencia
```c
static void intercambiar(int *a, int *b) {
    int tmp = *a;   // 1) Lee lo que hay en la dirección 'a' (ej. x = 10) -> tmp = 10
    *a = *b;        // 2) Lee lo que hay en 'b' (ej. y = 40) y lo escribe en la caja 'a' -> x = 40
    *b = tmp;       // 3) Escribe tmp (10) en la caja 'b' -> y = 10
}
/* Llamada en main():  intercambiar(&x, &y); */
```
- **¿Qué pasa si olvidas el `&` al llamar (`intercambiar(x, y)`)?** No compila, porque `a` espera una dirección (`0x1004`), no el número `10`.
- **¿Qué pasa si dentro de la función haces `a = b;` en vez de `*a = *b;`?** Solo cambias hacia dónde apunta la flecha local `a`, pero las cajas `x` e `y` en `main()` quedan intactas sin intercambiarse.
- **Practícalo en:** `01_fundamentos_y_paso_por_referencia.c`.

---

### Tipo 2: Puntero nulo (`NULL`) — Seguridad de memoria
```c
int *p = NULL;   // p vale 0x0 (no apunta a ninguna caja válida)

if (p != NULL) { // SIEMPRE verificar antes de usar *p
    printf("%d\n", *p);
}
```
- **¿Por qué existe?** Si declaras `int *p;` sin `= NULL`, `p` contiene basura aleatoria (ej. `0x7FF912A0`, *wild pointer*). Si haces `*p = 5;`, corrompes memoria ajena o Windows cierra el programa de golpe (*Segmentation Fault / Access Violation*).
- **Uso práctico:** cuando una función de búsqueda (`buscar_ptr`, `filtrar_pares`) no encuentra nada, devuelve `NULL` en vez de inventar números mágicos como `-1`.
- **Practícalo en:** `13_puntero_nulo_y_seguridad_memoria.c`, `02_aritmetica_punteros_arreglos.c`.

---

### Tipo 3: Arreglos y aritmética de punteros (`x[i]` vs `*(x + i)`, `p = a` vs `p = a + 1`)

> **Cuidado con el nombre en apuntes:** muchos libros traducidos llaman *"matriz"* a cualquier *array* (incluso un vector 1D `int a[3]`).
> - `int a[3]` = arreglo 1D de 3 enteros | `int m[2][3]` = matriz 2D | `int *ap[3]` = arreglo de 3 punteros.

#### Cómo vive `int a[3] = {1, 2, 3};` en la RAM (cada `int` = 4 bytes)
```text
Direcciones:     0x1000         0x1004         0x1008
              +----------+   +----------+   +----------+
Arreglo 'a':  |    1     |   |    2     |   |    3     |
              +----------+   +----------+   +----------+
                 a[0]           a[1]           a[2]
```
- **Regla 1:** el nombre `a` solo (sin `[]`) vale `0x1000` (la dirección del primer elemento, igual que `&a[0]`).
- **Regla 2:** las cajas están pegadas sin huecos. Sumar `+ i` a un `int *` **NO suma `i` bytes**, suma **`i * sizeof(int)` (`i * 4` bytes)**.

#### Caso A — Cuando `p` apunta al 1er elemento (`p = a;` o `p = &a[0];`)
```c
int a[3] = {1, 2, 3};
int *p;
p = a;           // p guarda 0x1000 (apunta a a[0])
p = &a[0];       // HACE EXACTAMENTE LO MISMO (0x1000)
*p = 5;          // Abre 0x1000 y cambia el 1 por 5   -> [ 5, 2, 3 ]
*(p + 2) = 9;    // Salta 2*4=8 bytes (0x1008, a[2]) -> [ 5, 2, 9 ]
```

#### Caso B — ¿Y si `p` apunta al 2do elemento (`p = a + 1;` o `p = &a[1];`)?
```text
Direcciones:     0x1000         0x1004         0x1008
              +----------+   +----------+   +----------+
Arreglo 'a':  |    1     |   |    2     |   |    3     |
              +----------+   +----------+   +----------+
               *(p - 1)          *p          *(p + 1)
                 a[0]           a[1]           a[2]
                                 ^
                            p = a + 1  (0x1004)
```
- **Para ver su dirección y valor en pantalla:**
  ```c
  p = a + 1;   // idéntico a:  p = &a[1];
  printf("Direccion 2do: %p | Valor: %d\n", (void *)p, *p); // 0x1004 y 2
  ```
- **Todo queda relativo a donde está parado `p` (`0x1004`):**
  - `*(p - 1)` retrocede 4 bytes a `0x1000` (`a[0]`).
  - `*p = 5;` ahora modifica **`a[1]`** (el 2do elemento) → `[ 1, 5, 3 ]`.
  - `*(p + 1) = 9;` avanza 4 bytes a `0x1008` (`a[2]`) → `[ 1, 5, 9 ]`.
  - **¡PELIGRO!** Si con `p = a + 1` dejaras `*(p + 2) = 9;`, saltarías a `0x100C` (**`a[3]`, que NO existe**) y pisarías memoria fuera del arreglo.

#### Las 3 reglas de examen de este tema
1. **`*(p + 2)` ≠ `*p + 2`:** sin paréntesis, `*p + 2` abre `*p` y al valor le suma 2.
2. **`p` se mueve, `a` NO:** `p++` es válido; `a++` da error de compilación porque el arreglo no puede mudarse de dirección.
3. **Resta de dos punteros (`hallado - a`):** devuelve cuántos elementos hay de distancia (el **índice**: `(0x1008 - 0x1000) / 4 = 2`).
- **Practícalo en:** `02_aritmetica_punteros_arreglos.c`, `04_ordenamiento_y_busqueda_punteros.c`.

---

### Tipo 4: Puntero a cadena (`char *`) y el terminador `'\0'`
En C una cadena es un arreglo de `char` (1 byte por letra) cerrado con el byte `'\0'` (valor `0`):
```text
Direcciones:   0x3000   0x3001   0x3002   0x3003   0x3004
             +--------+--------+--------+--------+--------+
char s[] =   |  'H'   |  'O'   |  'L'   |  'A'   |  '\0'  |
             +--------+--------+--------+--------+--------+
                ^ s      ^ s+1    ^ s+2    ^ s+3    ^ s+4
```
- Como `sizeof(char) == 1`, aquí `s + 1` sí avanza de 1 en 1 byte.
- **Apuntar a una subcadena sin copiar nada:** si haces `printf("%s\n", s + 2);`, empieza a leer desde `0x3002` hasta `'\0'` e imprime **`"LA"`** al instante.
- **Recorrido típico:** `for (p = s; *p != '\0'; p++)` camina letra por letra y se detiene solo en `'\0'`.
- **Practícalo en:** `03_cadenas_con_punteros.c` y `validaciones_punteros.h`.

---

### Tipo 5: Punteros con `const` (léelo siempre de derecha a izquierda)
Supón `double notas[3] = {15.0, 18.5, 12.0};`:
1. **`const double *p = notas;`** (*"puntero móvil a `double` constante"*):
   - `p++;` → **PERMITIDO** (puedes caminar por las notas para imprimirlas o promediarlas).
   - `*p = 20.0;` → **ERROR DE COMPILACIÓN** (protege las notas contra cambios accidentales).
2. **`double * const p = notas;`** (*"puntero constante a `double` modificable"*):
   - `*p = 20.0;` y `*(p + 1) = 19.0;` → **PERMITIDO** (puedes subir las notas).
   - `p++;` → **ERROR DE COMPILACIÓN** (`p` queda amarrado para siempre al inicio `0x...` del bloque).
3. **`const double * const p = notas;`**: ni se mueve `p` ni se cambia `*p`.
- **Practícalo en:** `11_punteros_const_y_solo_lectura.c`.

---

### Tipo 6: Puntero genérico (`void *`) — Dirección sin tipo
```c
int x = 42;
double d = 3.14;
void *g;

g = &x;   // válido: guarda la dirección de un int
/* *g = 10;  <-- ERROR: C no sabe si leer 1, 4 u 8 bytes */
/* g + 1;    <-- ERROR en C estándar: no sabe cuántos bytes saltar */
printf("Como int: %d\n", *(int *)g);       // 1º convierte a (int *), 2º abre con * -> 42

g = &d;   // el MISMO puntero ahora guarda la dirección de un double
printf("Como double: %.2f\n", *(double *)g); // convierte a (double *) y abre -> 3.14
```
- **Por qué existe:** permite que `malloc`, `realloc`, `memcpy` y tu `swap_generico(void *a, void *b, size_t tam)` funcionen con **cualquier tipo de dato**.
- **Practícalo en:** `12_puntero_generico_void_y_swap_generico.c`.

---

### Tipo 7: Puntero doble (`int **`, `char **`) — Los 2 casos con 3 cajas en fila

#### Caso 7A — Cambiar adónde apunta un puntero desde otra función (`realloc` / `strtol` / `liberar_seguro`)
Si en `main()` tienes `int *vec = 0x5000;` (y la variable `vec` vive en `0x1020`), y `realloc` muda los datos a una casa nueva `0x9000`:
```text
En asegurar_capacidad(int **v)       En main()                  En el Heap (RAM dinámica)
  v (vive en 0x1080)                  vec (vive en 0x1020)       nuevo bloque (0x9000)
 +------------+                      +------------+             +----+----+----+----+
 |   0x1020   | -------------------> |   0x9000   | ----------> | 10 | 20 | 30 | 40 |
 +------------+                      +------------+             +----+----+----+----+
   v  = 0x1020 (&vec)                  *v = 0x9000                *(*v + 1) = 20
```
- `*v = tmp;` escribe `0x9000` dentro de `vec` en `main()`. Si hubieras pasado solo `int *v`, `vec` en `main()` se habría quedado apuntando a la dirección vieja `0x5000` ya destruida.
- **Practícalo en:** `05_memoria_dinamica_vector_redimensionable.c`, `09_pila_y_cola_dinamicas_punteros.c`, `13_puntero_nulo_y_seguridad_memoria.c`.

#### Caso 7B — Matriz dinámica (`int **m`) y lista de cadenas (`char **nombres`)
Para una matriz dinámica de `2 filas × 3 columnas`:
```text
m (int **)        Vector de filas (int *)        Enteros de cada fila (int)
+--------+       0x6000: [ 0x7100 ] ----------> 0x7100: [ 10 ][ 20 ][ 30 ]  (Fila 0)
| 0x6000 | ----> 0x6008: [ 0x8500 ] ----------> 0x8500: [ 40 ][ 50 ][ 60 ]  (Fila 1)
+--------+
```
Desglose exacto de **`*(*(m + 1) + 2)`** para llegar al `60` (Fila 1, Columna 2):
1. `m + 1` → salta un puntero (`8 bytes`) a `0x6008` (casilla de la Fila 1).
2. `*(m + 1)` → abre `0x6008` y saca `0x8500` (dirección donde empieza la Fila 1).
3. `*(m + 1) + 2` → desde `0x8500` salta 2 enteros (`2 * 4 = 8 bytes`) a `0x8508` (Columna 2 de la Fila 1).
4. `*(*(m + 1) + 2)` → abre `0x8508` y obtiene **`60`**.
- **Practícalo en:** `06_matriz_dinamica_doble_puntero.c`, `14_arreglo_de_punteros_cadenas.c`.

---

### Tipo 8: Matriz estática 2D con puntero a fila (`int (*pf)[3]`) vs puntero lineal (`int *p`)
Una matriz estática `int mat[2][3] = {{10, 20, 30}, {40, 50, 60}};` NO tiene vector de punteros intermedio: son **6 enteros seguidos en bloque** (`24 bytes` corridos):
```text
0x4000  0x4004  0x4008   |   0x400C  0x4010  0x4014
[ 10 ]  [ 20 ]  [ 30 ]   |   [ 40 ]  [ 50 ]  [ 60 ]
<------ Fila 0 ------>   |   <------ Fila 1 ------>
```
- **Con puntero a fila (`int (*pf)[3] = mat;`):** `pf + 1` salta **una fila entera** (`3 * 4 = 12 bytes`, de `0x4000` directo a `0x400C`). `*(*(pf + 1) + 2)` da `60`.
- **Con puntero lineal (`const int *p = &mat[0][0];`):** `p + 1` avanza de 1 en 1 entero (`4 bytes`). Recorres toda la matriz con un solo `for`, y si el máximo está en `pos`, su posición es `fila = (pos - p) / 3` y `col = (pos - p) % 3`.
- **Practícalo en:** `15_matriz_estatica_y_puntero_a_fila.c`.

---

### Tipo 9: Arreglos paralelos sin `struct` vs Nodos con flecha (`->`) y Punteros a Función
- **Registros sin `struct` (arreglos paralelos dinámicos):** `int *cedulas`, `char **nombres`, `double *promedios` comparten el mismo índice `i` (`*(cedulas + i)`, `*(nombres + i)`, `*(promedios + i)`). Practícalo en `08_estructuras_con_punteros_crud.c` y `09_pila_y_cola_dinamicas_punteros.c`.
- **Nodos doblemente enlazados (`->`):** en listas enlazadas cada nodo tiene `p->ant` y `p->sig` (donde `p->dato` es idéntico a `(*p).dato`). Practícalo en `10_lista_doblemente_enlazada_punteros.c`.
- **Puntero a función (`double (*ops[4])(double, double)`):** guarda direcciones de funciones para llamar `ops[op](a, b)` sin `switch` o pasar criterios de ordenamiento (*callbacks*). Practícalo en `07_punteros_a_funciones_calculadora_y_orden.c`.

---

## 2B. Puntero a puntero (`**`) a fondo: qué es y todos sus usos

Un `**` no tiene nada raro: igual que `int *` guarda la dirección de un `int`, **`char **` guarda la dirección de un `char *`**. Hay siempre **3 niveles**: el puntero doble, el vector de punteros y los datos finales.

### Ejemplo completo: tablero dinámico `char **tablero` (8×8)
```text
tablero (char **)         Vector de filas (char *)        Casillas (char)
+--------+                0x6000: [ 0x7100 ] -----------> 0x7100: [B][N][.][.][.][.][.][.]  Fila 0
| 0x6000 | -------------> 0x6008: [ 0x7200 ] -----------> 0x7200: [.][.][.][.][.][.][.][.]  Fila 1
+--------+                0x6010: [ 0x7300 ] -----------> 0x7300: ...                       Fila 2
```
Para llegar a la casilla `(f, c)`: **`*(*(tablero + f) + c)`**
1. `tablero + f` → dirección del puntero de la fila `f` (salta `f × 8` bytes).
2. `*(tablero + f)` → abre esa caja y obtiene dónde empieza la fila (un `char *`).
3. `*(tablero + f) + c` → se mueve `c` casillas dentro de la fila.
4. `*( ... )` → abre la casilla y lee `'B'`, `'N'` o `'.'`.

Otros nombres de lo mismo: `tablero[f][c]` es exactamente `*(*(tablero + f) + c)`.

### Los 5 usos reales de `**`
| # | Uso | Ejemplo | Ejercicio |
|---|-----|---------|-----------|
| 1 | **Matriz dinámica** (filas × columnas decididas en ejecución) | `int **m`, `char **tablero` | 06, 16 |
| 2 | **Pasar la matriz a una función** con un solo parámetro | `mostrar(char **t)` (no hay que pasar columnas) | 06, 16 |
| 3 | **Cambiar un puntero de `main()` desde otra función** | `asegurar_capacidad(&vec)` → `int **v`; `push(&pila, ...)` | 05, 09, 10, 13 |
| 4 | **Lista de cadenas** (cada casilla apunta a un texto distinto) | `char **nombres` | 14 |
| 5 | **Funciones de la librería que "devuelven" un puntero** | `strtol(b, &fin, 10)` recibe `char **` | plantilla |

### Regla de oro al crear y liberar
- **Crear:** primero el vector de filas (`malloc(n * sizeof(char *))`) y luego cada fila. Si una fila falla, libera las anteriores (*rollback*).
- **Liberar:** primero **cada fila** y al final el vector (`free(t)`). Si haces `free(t)` primero, pierdes las direcciones de las filas y quedan huérfanas (fuga de memoria).

### Ejemplo de parcial: Reversi con recursividad (`16_tablero_reversi_puntero_doble.c`)
Desde la jugada `(f, c)` se camina en cada una de las 8 direcciones `(df, dc)`:
- Mientras haya fichas **rivales**, la función se llama a sí misma avanzando una casilla.
- Si al final hay una ficha **propia** → al **regresar** de la recursión se voltea cada ficha del camino.
- Si aparece `'.'` o se sale del tablero → devuelve `-1` y **no se voltea nada** (no hay que deshacer).
- Las 8 direcciones se recorren también con recursión, avanzando dos punteros paralelos `pdf + 1`, `pdc + 1` sobre las tablas `DF` y `DC`.

---

## 3. Los 4 errores clásicos con punteros (y cómo evitarlos)
1. **Puntero sin inicializar (*wild pointer*):** `int *p; *p = 5;` → **Solución:** `int *p = NULL;`.
2. **Desreferenciar `NULL`:** hacer `*p` sin comprobar `if (p != NULL)`.
3. **Fuga de memoria (*memory leak*):** reservar con `malloc`/`calloc` y olvidar `free()` (o en matrices `int **`, hacer `free(m)` antes de liberar cada fila `*(m + i)`).
4. **Puntero colgante (*dangling pointer*):** seguir usando `p` después de `free(p)` → **Solución:** `liberar_seguro(&p)` que hace `free(*p); *p = NULL;`.

---

## 4. Lista completa de ejercicios (16 archivos) + `validaciones_punteros.h`
1. `01_fundamentos_y_paso_por_referencia.c` — Puntero simple (`int *`), `&`, `*`, swap, cociente/resto y mín/máx.
2. `02_aritmetica_punteros_arreglos.c` — `x[i]` vs `*(x + i)`, direcciones reales, `seg = datos + 1`, inversión y búsqueda.
3. `03_cadenas_con_punteros.c` — Cadenas con `char *` (`mi_strlen`, `mi_strcpy`, `mi_strcat`, `mi_strcmp`, `mi_strrev`).
4. `04_ordenamiento_y_busqueda_punteros.c` — `malloc`, selección con `int *` y búsqueda binaria `[izq, der)`.
5. `05_memoria_dinamica_vector_redimensionable.c` — Vector dinámico con `int **` y `realloc`.
6. `06_matriz_dinamica_doble_puntero.c` — Matriz dinámica `int **`, transpuesta, suma de filas y columnas.
7. `07_punteros_a_funciones_calculadora_y_orden.c` — Arreglo de punteros a función y ordenamiento con *callback*.
8. `08_estructuras_con_punteros_crud.c` — CRUD de estudiantes con arreglos dinámicos paralelos (`int *`, `char **`, `double *`), sin `struct`.
9. `09_pila_y_cola_dinamicas_punteros.c` — Pila (LIFO) y Cola (FIFO) dinámicas con bloques redimensionables (`int *`, `int **`), sin `struct`.
10. `10_lista_doblemente_enlazada_punteros.c` — Lista doblemente enlazada (`ant` / `sig`) con `NodoD **`.
11. `11_punteros_const_y_solo_lectura.c` — `const double *` vs `double * const` aplicado a notas y bonificación.
12. `12_puntero_generico_void_y_swap_generico.c` — Puntero genérico `void *`, `swap_generico` con `memcpy` y casts.
13. `13_puntero_nulo_y_seguridad_memoria.c` — `NULL`, *dangling pointers*, `liberar_seguro(int **)` y filtro dinámico de pares.
14. `14_arreglo_de_punteros_cadenas.c` — Arreglo de punteros `char **` ordenando nombres sin copiar letras.
15. `15_matriz_estatica_y_puntero_a_fila.c` — Puntero a fila `int (*)[COLS]` y puntero lineal sobre matriz 3×3.
16. `16_tablero_reversi_puntero_doble.c` — Parcial N3: tablero dinámico `char **` 8×8 y recursividad en las 8 direcciones (volteo de fichas).
