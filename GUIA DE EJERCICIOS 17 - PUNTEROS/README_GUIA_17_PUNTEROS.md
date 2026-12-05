# GUIA DE EJERCICIOS 17 — PUNTEROS EN C

Colección progresiva de 10 ejercicios completos sobre punteros, aritmética de punteros, matrices dinámicas y estructuras enlazadas en C, integrados con el módulo [`validaciones_punteros.h`](validaciones_punteros.h) (bloqueo de teclado/políticas de Windows + validaciones tecla por tecla basadas en puntero cursor y paso por referencia).

## Módulo común: `validaciones_punteros.h`
- **`Iniciar()` / `Finalizar()`**: Activan el bloqueo de atajos y políticas de Windows (`WH_KEYBOARD_LL` + proceso guardia) y restauran automáticamente el sistema al salir (`atexit`).
- **`leer_tec_ptr(char *buf, ...)`**: Motor tecla por tecla que usa un **puntero cursor (`char *p`)** en vez de índices para escribir (`*p++ = c`), retroceder con Backspace (`p--` sin pasar `inicio_edit`) y recortar espacios finales.
- **`leer_entero_ptr(..., int *dest, ...)` y `leer_double_ptr(..., double *dest, ...)`**: Validan el rango con `strtol`/`strtod` (`char *fin` + `errno`) y escriben el resultado directamente en la variable del llamador mediante un puntero de salida.
- **`leer_cadena_ptr(...)` / `leer_opcion_num(...)` / `pausar_tecla()`**: Entrada segura sin `scanf` ni `system("pause")`.

## Ejercicios y qué enseña cada puntero
1. `01_fundamentos_y_paso_por_referencia.c` — **`int *`**: Modificar variables reales del llamador (`intercambiar`) y devolver múltiples resultados a la vez (`dividir_ref`, `min_max_3`).
2. `02_aritmetica_punteros_arreglos.c` — **`const int *` vs `int *`**: Recorrer memoria contigua con `p++`, invertir *in-place* con dos punteros (`izq`/`der`) y devolver `NULL` si un valor no existe.
3. `03_cadenas_con_punteros.c` — **`char *` y `const char *`**: Implementar desde cero `mi_strlen`, `mi_strcpy`, `mi_strcat`, `mi_strcmp`, `mi_strrev` y conteo de vocales/consonantes avanzando hasta `'\0'`.
4. `04_ordenamiento_y_busqueda_punteros.c` — **`malloc` + rango `[izq, der)`**: Ordenamiento por selección guardando la dirección del mínimo (`min_p`) y búsqueda binaria con rango semiabierto (evita el comportamiento indefinido `v - 1`).
5. `05_memoria_dinamica_vector_redimensionable.c` — **`int **v` con `realloc`**: Por qué hace falta un puntero doble para que `asegurar_capacidad` actualice `vec` en `main()` cuando `realloc` mueve el bloque en el *heap*.
6. `06_matriz_dinamica_doble_puntero.c` — **`int **` (matrices dinámicas)**: Cómo funciona un arreglo de punteros a filas (`*(*(m + i) + j)`), transpuesta, sumas por fila y por columna, *rollback* si falla `calloc` y liberación en orden inverso.
7. `07_punteros_a_funciones_calculadora_y_orden.c` — **`double (*ops[])(double, double)` y *callbacks***: Tabla de despacho sin `switch` y ordenamiento genérico recibiendo un puntero a función comparadora.
8. `08_estructuras_con_punteros_crud.c` — **`Estudiante *` y operador `->`**: Evitar copiar estructuras, validar cédulas duplicadas y devolver un puntero directo al registro hallado para editarlo en el sitio.
9. `09_pila_y_cola_dinamicas_punteros.c` — **`Nodo **` en Pila (LIFO) y Cola (FIFO)**: Modificar `tope`, `frente` y `fin` desde las funciones y evitar punteros colgantes al vaciar la cola.
10. `10_lista_doblemente_enlazada_punteros.c` — **`NodoD **` con enlaces `ant` y `sig`**: Inserción en O(1) en ambos extremos, recorrido bidireccional y eliminación unificada de los 4 casos.
