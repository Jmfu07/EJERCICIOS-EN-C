---
name: c-punteros-tutor
description: >-
  Use this skill when the user asks to explain, teach, review, or create C
  exercises involving pointers, dynamic memory, matrices, or pointer-based
  input validations in this repository. Ensures every explanation covers WHY
  storing addresses and modifying memory matters in practice, uses the repo's
  Win32 keyboard blocker and tecla-por-tecla pointer validations, and verifies
  compilation with gcc and g++.
---

# Tutor y Estándar de Ejercicios de Punteros en C

Sigue esta guía cada vez que el usuario pida explicar, crear, corregir o ampliar ejercicios de punteros, memoria dinámica o matrices en este repositorio.

## 1. Regla pedagógica principal: siempre explicar el "PARA QUÉ"

Antes de mostrar sintaxis (`*`, `&`, `**`, `->`), explica **por qué sirve guardar una dirección de memoria o modificar datos directamente en memoria** en el problema concreto:

1. **Modificar variables reales desde otra función:** en C los parámetros se pasan por copia; sin puntero, funciones como `intercambiar(&x, &y)` o `leer_entero_ptr(..., &x, ...)` no podrían cambiar `x` en `main()`.
2. **Devolver múltiples resultados a la vez:** una función solo tiene un `return`, así que usa punteros de salida (`*cociente`, `*resto`, `*f_max`, `*c_max`) para entregar varios valores en una sola llamada.
3. **Evitar copias costosas en RAM:** pasar un arreglo o un `struct` por puntero mueve solo 8 bytes (una dirección) en vez de duplicar toda la estructura o matriz.
4. **Pedir memoria del tamaño exacto en ejecución (`malloc` / `calloc` / `realloc`):** cuando no sabes de antemano cuántos elementos ingresará el usuario.
5. **Conectar estructuras que crecen o se reordenan sin mover datos:** pilas, colas, listas enlazadas (`Nodo **`), matrices dinámicas (`int **`) y arreglos de cadenas (`char **`).
6. **Interactuar con el sistema operativo:** por ejemplo, el hook Win32 `WH_KEYBOARD_LL` recibe `KBDLLHOOKSTRUCT *` para leer cada tecla en tiempo real.

**Nunca agregues punteros artificiales.** Cada puntero en un ejercicio debe tener una razón real y explicada de forma natural.
**Sin `struct` innecesarios:** no uses estructuras (`struct`) en ejercicios donde no sean estrictamente obligatorias (como listas doblemente enlazadas o árboles); resuelve registros, pilas, colas e inventarios con arreglos dinámicos paralelos y punteros puros (`int *`, `char **`, `double *`, `int **`).

## 2. Estructura obligatoria de cada ejercicio de punteros

Al crear o mejorar ejercicios dentro de `GUIA DE EJERCICIOS 17 - PUNTEROS/`:

1. **Bloque de teoría al inicio del `.c`:** incluye `TEORIA RAPIDA` explicando qué tipo de puntero se practica, **para qué sirve guardar/modificar memoria en este caso**, y un mini-ejemplo claro.
2. **Comentarios por función:** antes de cada función, documenta en 2–4 líneas:
   - *Para qué sirve*
   - *Por qué usa ese puntero* (`int *`, `const T *`, `T **`, `void *`, `T (*)[COLS]`, puntero a función)
3. **Bloqueo de Windows y validaciones con punteros:**
   - Incluye `"validaciones_punteros.h"` (en `GUIA DE EJERCICIOS 17 - PUNTEROS/validaciones_punteros.h`).
   - Llama `Iniciar();` al principio de `main()` y `Finalizar();` antes de salir.
   - Usa `leer_entero_ptr`, `leer_double_ptr`, `leer_cadena_ptr`, `leer_opcion_num` y `pausar_tecla()` (evita `scanf` sin validar y `system("pause")`).
4. **Seguridad de memoria:**
   - Inicializa punteros en `NULL`.
   - Comprueba `!= NULL` tras `malloc`/`calloc`/`realloc` y antes de desreferenciar.
   - En búsquedas binarias con punteros usa rango semiabierto `[izq, der)` (`der = v + n`) para evitar el UB `v - 1`.
   - Libera toda la memoria reservada y evita *dangling pointers* (puedes usar `liberar_seguro(int **)`).

## 3. Referencias del repositorio

- Guía completa de tipos de punteros y mapa de ejercicios:
  `GUIA DE EJERCICIOS 17 - PUNTEROS/README_GUIA_17_PUNTEROS.md`
- Módulo de bloqueo Win32 + validaciones tecla por tecla con puntero cursor:
  `GUIA DE EJERCICIOS 17 - PUNTEROS/validaciones_punteros.h`
- Plantilla original de validaciones del usuario:
  `PLANTILLAS_VALIDACIONES/PLANTILLA_VALIDACIONES.c`

## 4. Verificación obligatoria

Todo archivo `.c` creado o modificado debe compilar y enlazar con **0 errores y 0 advertencias** en ambos compiladores configurados en `.vscode/tasks.json` (usando el kit local `tools\w64devkit\bin\`):

```powershell
.\tools\w64devkit\bin\gcc.exe -std=c11 -Wall -Wextra <archivo.c> -o test.exe
.\tools\w64devkit\bin\g++.exe -std=c++17 -Wall -Wextra <archivo.c> -o test.exe
```
