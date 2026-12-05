# GUIA DE EJERCICIOS 17 — PUNTEROS EN C (Guía de Estudio Completa)

---

## 1. ¿Qué es un puntero de verdad? (Sin rodeos)

Imagina la memoria RAM como un edificio de **casilleros numerados**.
Cuando declaras una variable normal:

```c
int x = 25;
```

Ocurren dos cosas:
- **Valor guardado:** `25`
- **Dirección del casillero:** por ejemplo `0x1004`

Un **puntero** es simplemente una variable que, en vez de guardar un número normal como `25`, **guarda el número de casillero (la dirección de memoria)** de otra variable:

```c
int *p = &x;   /* p guarda 0x1004 (la dirección de x) */
```

### Los dos operadores clave (`&` y `*`)
- **`&` (dirección de):** te dice en qué casillero vive una variable (`&x` → `0x1004`).
- **`*` tiene DOS usos distintos** (esto es lo que más confunde al inicio):
  1. **En la declaración** (`int *p;`): solo avisa que `p` es un puntero a `int`.
  2. **Al usarlo** (`*p = 99;`): significa *"ve al casillero cuya dirección guarda `p` y lee/cambia lo que hay adentro"*. Cambiar `*p` cambia directamente a `x`.

### ¿Para qué me sirve realmente guardar direcciones o cambiar cosas en memoria?
Mucha gente piensa: *"si ya tengo `x = 25`, ¿para qué quiero un puntero a `x`?"*. En programas reales de C sirve para **6 cosas imposibles (o muy lentas) sin punteros**:

1. **Modificar variables reales desde otra función:** en C las funciones reciben *copias*. Sin punteros, una función `intercambiar(x, y)` jamás podría cambiar `x` e `y` en `main()`, ni `leer_entero_ptr(..., &x, ...)` podría guardar el número validado en `x`.
2. **Devolver varios resultados a la vez:** una función solo tiene un `return`. Pasando direcciones (`&coc`, `&res` o `&f_max`, `&c_max`), la función escribe varios resultados directamente en las variables de `main()`.
3. **No desperdiciar RAM ni tiempo copiando datos grandes:** si tienes un arreglo de 10 000 números o un `struct Estudiante`, pasar su dirección ocupa solo 8 bytes en vez de copiar todo el bloque en memoria.
4. **Pedir memoria del tamaño exacto que necesita el usuario (`malloc` / `realloc`):** cuando no sabes de antemano si el usuario cargará 3 o 5 000 datos, el sistema operativo te da un bloque en el *heap* y la única forma de acceder a él es guardando su dirección en un puntero.
5. **Conectar y reordenar datos sin moverlos:** pilas, colas, listas enlazadas (`nodo->sig`) y ordenar nombres cambiando solo 2 direcciones (`char **`) en vez de copiar textos completos.
6. **Hablar con el sistema operativo:** por ejemplo, tu bloqueo de teclado en `validaciones_punteros.h` recibe de Windows un puntero `KBDLLHOOKSTRUCT *k` para leer qué tecla se pulsó en memoria del sistema.

---

## 2. Cada tipo de puntero en C (para qué sirve y dónde practicarlo)

### 1) Puntero simple (`int *`, `double *`, `float *`)
Apunta a una variable de ese tipo. Se usa sobre todo para **paso por referencia**:
- En C las funciones reciben **copias** de las variables. Si quieres que una función modifique una variable real de `main()` o devuelva **más de un resultado**, le pasas su dirección (`&x`).
- **Practícalo en:** `01_fundamentos_y_paso_por_referencia.c` (`intercambiar`, `dividir_ref`, `min_max_3`).

### 2) Puntero nulo (`NULL`)
Significa **"no apunta a ningún casillero válido"**.
- Siempre inicializa punteros que aún no usas en `NULL` (`int *p = NULL;`).
- Nunca hagas `*p` si `p == NULL` (el programa se cierra con *segmentation fault*). Siempre comprueba `if (p != NULL)` o `if (p)`.
- También sirve como valor de retorno cuando una búsqueda no encuentra nada.
- **Practícalo en:** `02_aritmetica_punteros_arreglos.c`, `04_ordenamiento_y_busqueda_punteros.c`, `13_puntero_nulo_y_seguridad_memoria.c`.

### 3) Puntero a arreglo y aritmética de punteros (`p + 1`, `p++`, `*(p + i)`)
En C, el nombre de un arreglo (`datos`) equivale a la dirección de su primer elemento (`&datos[0]`).
- Lo genial de los punteros tipados es que **`p + 1` NO suma 1 byte**: suma `sizeof(tipo)` bytes.
  - Si `p` es `int *` (4 bytes), `p + 1` salta 4 bytes al siguiente `int`.
  - Si `p` es `double *` (8 bytes), `p + 1` salta 8 bytes al siguiente `double`.
- Por eso `*(datos + i)` es exactamente lo mismo que `datos[i]`.
- Si restas dos punteros del mismo arreglo (`hallado - datos`), C te devuelve cuántos elementos hay entre ellos (el **índice**).
- **Practícalo en:** `02_aritmetica_punteros_arreglos.c`, `04_ordenamiento_y_busqueda_punteros.c`, `13_puntero_nulo_y_seguridad_memoria.c`.

### 4) Puntero a cadena (`char *`)
En C no existe un tipo `string`: una cadena es una fila de `char` contiguos que termina en el carácter nulo `'\0'`.
- Un `char *p` apunta al primer carácter. Al hacer `p++`, avanzas letra por letra hasta que `*p == '\0'`.
- Así funcionan internamente `strlen`, `strcpy`, `strcat`, `strcmp` y también nuestro motor `leer_tec_ptr` en `validaciones_punteros.h`.
- **Practícalo en:** `03_cadenas_con_punteros.c` y `validaciones_punteros.h`.

### 5) Punteros con `const` (truco: léelo de derecha a izquierda)
- **`const int *p`**: *"p es un puntero a un int constante"*.
  - Puedes mover `p` a otro sitio (`p++`), pero **NO puedes cambiar `*p`**. Se usa en funciones de solo lectura (como imprimir o sumar) para proteger los datos.
- **`int * const p`**: *"p es un puntero constante a un int"*.
  - Puedes cambiar `*p`, pero `p` **siempre apunta al mismo casillero** (no puedes hacer `p++`).
- **`const int * const p`**: ni puedes mover `p` ni cambiar `*p`.
- **Practícalo en:** `02_aritmetica_punteros_arreglos.c`, `03_cadenas_con_punteros.c`, `11_punteros_const_y_solo_lectura.c`.

### 6) Puntero genérico (`void *`)
Guarda una dirección de memoria **sin decir de qué tipo es el dato**.
- No puedes hacer `*p` ni `p + 1` directamente porque C no sabe cuántos bytes ocupa el dato; primero hay que convertirlo (por ejemplo `(int *)`).
- Se usa en `malloc`, `calloc`, `realloc` (porque reservan bytes genéricos para cualquier tipo) y en `printf("%p", (void *)px)`.
- **Practícalo en:** `01_fundamentos_y_paso_por_referencia.c`, `04_ordenamiento_y_busqueda_punteros.c`, `12_puntero_generico_void_y_swap_generico.c`.

### 7) Puntero doble (`int **`, `Nodo **`) — Los DOS usos reales
Un puntero doble es **un puntero que guarda la dirección de otro puntero**. En la práctica se usa para dos cosas concretas:
1. **Cambiar adónde apunta un puntero desde otra función:**
   - Si en `main()` tienes `int *vec = NULL;` o `Nodo *pila = NULL;` y una función necesita reasignar ese puntero (por ejemplo con `realloc` o `push`), debes pasar `&vec` o `&pila`, que son `int **` / `Nodo **`.
   - **Practícalo en:** `05_memoria_dinamica_vector_redimensionable.c`, `09_pila_y_cola_dinamicas_punteros.c`, `10_lista_doblemente_enlazada_punteros.c`.
2. **Matrices dinámicas (`int **m`):**
   - `m` apunta a un arreglo de punteros (`int *`), uno por cada fila.
   - Cada `*(m + i)` apunta a los enteros de esa fila.
   - `*(*(m + i) + j)` equivale a `m[i][j]`.
   - **Practícalo en:** `06_matriz_dinamica_doble_puntero.c`, `14_arreglo_de_punteros_cadenas.c`, `15_matriz_estatica_y_puntero_a_fila.c`.

### 8) Puntero a estructura (`Estudiante *`, `Nodo *`) y el operador flecha (`->`)
Cuando `e` es un puntero a un `struct`, para acceder a un campo tendrías que escribir `(*e).promedio` (los paréntesis son obligatorios porque `.` tiene más prioridad que `*`).
- Como eso es incómodo, C inventó la flecha: **`e->promedio`** significa exactamente `(*e).promedio`.
- Usar punteros a estructuras evita copiar estructuras grandes al llamar funciones y permite enlazar nodos entre sí (`nodo->sig`, `nodo->ant`).
- **Practícalo en:** `08_estructuras_con_punteros_crud.c`, `09_pila_y_cola_dinamicas_punteros.c`, `10_lista_doblemente_enlazada_punteros.c`.

### 9) Puntero a función (`double (*op)(double, double)`)
Las funciones también viven en memoria, así que puedes guardar su dirección en un puntero.
- Sirve para elegir qué función ejecutar en tiempo de ejecución (tablas de operaciones) o pasar un criterio de comparación (*callback*) a un ordenamiento genérico.
- **Practícalo en:** `07_punteros_a_funciones_calculadora_y_orden.c`.

---

## 3. Los 4 errores clásicos con punteros (y cómo evitarlos)
1. **Puntero sin inicializar (*wild pointer*):** `int *p; *p = 5;` → apunta a basura. **Solución:** `int *p = NULL;`.
2. **Desreferenciar `NULL`:** usar `*p` sin comprobar `if (p != NULL)`.
3. **Fuga de memoria (*memory leak*):** pedir con `malloc`/`calloc` y olvidar `free()` (o sobreescribir el puntero antes de liberar).
4. **Puntero colgante (*dangling pointer*):** seguir usando `p` después de `free(p)`. **Solución:** poner `p = NULL;` tras liberar.

---

## 4. Lista completa de ejercicios (15 archivos)
1. `01_fundamentos_y_paso_por_referencia.c` — Puntero simple (`int *`), `&`, `*`, swap, cociente/resto y mín/máx.
2. `02_aritmetica_punteros_arreglos.c` — Aritmética de punteros (`p++`, `*(p + i)`, `hallado - datos`).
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
15. `15_matriz_estatica_y_puntero_a_fila.c` — Puntero a fila `int (*)[COLS]` y puntero lineal sobre matriz 3×3 (diagonales + máximo y posición).

## 5. Módulo común incluido en toda la guía: `validaciones_punteros.h`
Todos los ejercicios de la Guía 17 incluyen `validaciones_punteros.h`, que integra:
- **`Iniciar()` / `Finalizar()`**: Bloqueo de atajos/políticas de Windows (`WH_KEYBOARD_LL` + proceso guardia) con restauración automática (`atexit`).
- **`leer_tec_ptr` / `leer_entero_ptr` / `leer_double_ptr` / `leer_cadena_ptr` / `leer_opcion_num` / `pausar_tecla`**: Validaciones tecla por tecla usando puntero cursor (`char *p`) y paso por referencia (`int *dest`, `double *dest`).
