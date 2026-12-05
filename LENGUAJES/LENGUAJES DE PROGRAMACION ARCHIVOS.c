#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>

/* ENUNCIADO
 *
 * 1.- Se dispone de dos ficheros con numeros enteros ordenados de menor a mayor. Escribir los
 * siguientes programas de forma que el fichero resultante contenga los numeros ordenados de
 * mayor a menor.
 *   a) Un programa que construya un fichero con todos los numeros que estan en ambos ficheros
 *      simultaneamente (AND de ficheros).
 *   b) Un programa que construya un fichero con todos los numeros que estan en cualquiera de
 *      los dos ficheros (OR de ficheros). En el fichero resultante no debe haber numeros repetidos.
 *   c) Un programa que construya un fichero con los numeros que estan en cualquiera de los dos
 *      ficheros, pero no en los dos simultaneamente (XOR de ficheros).
 *
 * Incluye el bloqueo de atajos de teclado (Win+L, Ctrl+Alt+Supr, etc.) con tabla compacta
 * compatible con Dev-C++ y Visual Studio sin falsos positivos del antivirus.
 */

#define PERMITIR_ALTGR 1
#define DOWN(vk) ((GetAsyncKeyState(vk) & 0x8000) != 0)
#define POL "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\"

#define NUM_POL 14
#define POL_DEL 0xFFFFFFFFu

static HHOOK  g_hook;
static HANDLE g_th, g_listo;
static DWORD  g_hilo, g_orig[NUM_POL];
static volatile LONG g_activo;
static BOOL   g_pasada[256], g_winL, g_winR, g_altL, g_guardado[NUM_POL], g_existia[NUM_POL];

static const BOOL  POL_HKLM[NUM_POL]   = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1 };
static const BOOL  POL_EXISTE[NUM_POL] = { 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0 };
static const DWORD POL_VAL[NUM_POL]    = { 1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 0, 1, 8, 0 };
static const DWORD POL_DEF[NUM_POL]    = { POL_DEL, POL_DEL, POL_DEL, POL_DEL, POL_DEL, 1, 1, 1, POL_DEL, POL_DEL, 1, POL_DEL, POL_DEL, POL_DEL };
static const char *POL_RUTA[NUM_POL]   = {
    POL "System", POL "System", POL "System", POL "Explorer", POL "Explorer",
    "Software\\Microsoft\\Windows\\CurrentVersion\\GameDVR", "System\\GameConfigStore", "Software\\Microsoft\\GameBar",
    POL "System", POL "System", POL "System",
    "SOFTWARE\\Policies\\Microsoft\\Windows\\System", "SOFTWARE\\Microsoft\\Windows Embedded\\EmbeddedLogon",
    "SOFTWARE\\Policies\\Microsoft\\Windows\\GameDVR"
};
static const char *POL_NOM[NUM_POL]    = {
    "DisableLockWorkstation", "DisableTaskMgr", "DisableChangePassword", "NoLogoff", "NoClose",
    "AppCaptureEnabled", "GameDVR_Enabled", "UseNexusForGameBarEnabled",
    "DisableLockWorkstation", "HideFastUserSwitching", "shutdownwithoutlogon",
    "DontDisplayNetworkSelectionUI", "BrandingNeutral", "AllowGameDVR"
};

static BOOL EsAdmin(void) {
    HANDLE t = NULL; TOKEN_ELEVATION e; DWORD n;
    BOOL r = OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &t)
          && GetTokenInformation(t, TokenElevation, &e, sizeof e, &n) && e.TokenIsElevated;
    if (t) CloseHandle(t);
    return r;
}

static BOOL Elevar(const char args[]) {
    char exe[MAX_PATH];
    GetModuleFileNameA(NULL, exe, MAX_PATH);
    return (INT_PTR)ShellExecuteA(NULL, "runas", exe, args, NULL, SW_SHOWNORMAL) > 32;
}

static BOOL RegDword(HKEY r, const char k[], const char n[], DWORD *v, int op) {
    HKEY h = NULL; DWORD t = 0, tam = sizeof(DWORD);
    LONG ok = (op == 1)
        ? RegCreateKeyExA(r, k, 0, NULL, 0, KEY_SET_VALUE | KEY_WOW64_64KEY, NULL, &h, NULL)
        : RegOpenKeyExA(r, k, 0, ((op == 0) ? KEY_QUERY_VALUE : KEY_SET_VALUE) | KEY_WOW64_64KEY, &h);
    if (ok != ERROR_SUCCESS) return FALSE;
    if (op == 0) ok = (RegQueryValueExA(h, n, NULL, &t, (LPBYTE)v, &tam) == ERROR_SUCCESS && t == REG_DWORD) ? 0 : 1;
    else if (op == 2) RegDeleteValueA(h, n);
    else RegSetValueExA(h, n, 0, REG_DWORD, (const BYTE *)v, sizeof(DWORD));
    RegCloseKey(h);
    return ok == ERROR_SUCCESS;
}

static void Politicas(BOOL on, BOOL runOnce) {
    HKEY h = NULL; int i;
    if (runOnce) {
        const char rk[] = "Software\\Microsoft\\Windows\\CurrentVersion\\RunOnce";
        if (on && RegCreateKeyExA(HKEY_CURRENT_USER, rk, 0, NULL, 0, KEY_SET_VALUE | KEY_WOW64_64KEY, NULL, &h, NULL) == ERROR_SUCCESS) {
            char exe[MAX_PATH], cmd[MAX_PATH + 16];
            GetModuleFileNameA(NULL, exe, MAX_PATH); sprintf(cmd, "\"%s\" limpiar", exe);
            RegSetValueExA(h, "BloqueoAtajos", 0, REG_SZ, (const BYTE *)cmd, (DWORD)strlen(cmd) + 1);
            RegCloseKey(h);
        } else if (!on) RegDword(HKEY_CURRENT_USER, rk, "BloqueoAtajos", NULL, 2);
    }
    for (i = 0; i < NUM_POL; i++) {
        HKEY r = POL_HKLM[i] ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER;
        DWORD v = POL_VAL[i], d = POL_DEF[i];
        if (on) {
            if (!g_guardado[i]) { g_existia[i] = RegDword(r, POL_RUTA[i], POL_NOM[i], &g_orig[i], 0); g_guardado[i] = TRUE; }
            RegDword(r, POL_RUTA[i], POL_NOM[i], &v, POL_EXISTE[i] ? 3 : 1);
        } else if (g_guardado[i]) {
            if (g_existia[i]) RegDword(r, POL_RUTA[i], POL_NOM[i], &g_orig[i], 3);
            else RegDword(r, POL_RUTA[i], POL_NOM[i], NULL, 2);
            g_guardado[i] = FALSE;
        } else if (d != POL_DEL) RegDword(r, POL_RUTA[i], POL_NOM[i], &d, 3);
        else RegDword(r, POL_RUTA[i], POL_NOM[i], NULL, 2);
    }
    if (!on) SendMessageTimeoutA(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)"Policy", SMTO_ABORTIFHUNG, 300, NULL);
}

static BOOL Permitida(DWORD v) {
    return v == VK_RETURN || v == VK_BACK || v == VK_SPACE || v == VK_DELETE || v == VK_CAPITAL || v == VK_OEM_102
        || (v >= VK_LEFT && v <= VK_DOWN) || (v >= '0' && v <= '9') || (v >= 'A' && v <= 'Z')
        || (v >= VK_NUMPAD0 && v <= VK_DIVIDE) || (v >= VK_OEM_1 && v <= VK_OEM_8);
}

static LRESULT CALLBACK Hook(int c, WPARAM w, LPARAM l) {
    KBDLLHOOKSTRUCT *k = (KBDLLHOOKSTRUCT *)l; DWORD vk = k->vkCode & 0xFF;
    BOOL abajo = (w == WM_KEYDOWN || w == WM_SYSKEYDOWN), pasa, altgr, win, alt, ctrl;
    if (c != HC_ACTION || !g_activo || (k->flags & LLKHF_INJECTED)) return CallNextHookEx(g_hook, c, w, l);
    if (vk == 0xFF) return 1;
    if (vk == VK_LWIN || vk == VK_RWIN || vk == VK_LMENU || vk == VK_MENU || (!PERMITIR_ALTGR && vk == VK_RMENU)) {
        if (vk == VK_LWIN) g_winL = abajo; else if (vk == VK_RWIN) g_winR = abajo; else g_altL = abajo;
        if (!abajo && g_pasada[vk]) { g_pasada[vk] = FALSE; return CallNextHookEx(g_hook, c, w, l); }
        return 1;
    }
    if (vk == VK_RMENU || vk == VK_SHIFT || vk == VK_CONTROL || (vk >= VK_LSHIFT && vk <= VK_RCONTROL))
        return CallNextHookEx(g_hook, c, w, l);
    if (!abajo) { pasa = g_pasada[vk]; g_pasada[vk] = FALSE; return pasa ? CallNextHookEx(g_hook, c, w, l) : 1; }
    altgr = PERMITIR_ALTGR && DOWN(VK_RMENU);
    win   = g_winL || g_winR || DOWN(VK_LWIN) || DOWN(VK_RWIN);
    alt   = g_altL || DOWN(VK_LMENU) || (!altgr && DOWN(VK_MENU));
    ctrl  = !altgr && (DOWN(VK_CONTROL) || DOWN(VK_LCONTROL) || DOWN(VK_RCONTROL));
    if (win || alt || ctrl || (altgr && vk == VK_SPACE) || !Permitida(vk)) return 1;
    g_pasada[vk] = TRUE;
    return CallNextHookEx(g_hook, c, w, l);
}

static VOID CALLBACK Tick(HWND h, UINT m, UINT_PTR i, DWORD t) {
    static int n; (void)h; (void)m; (void)i; (void)t;
    if (!g_activo) return;
    Politicas(TRUE, FALSE);
    if (++n % 10 == 0 && g_activo) {
        HHOOK x = SetWindowsHookExA(WH_KEYBOARD_LL, Hook, GetModuleHandle(NULL), 0);
        if (x) { UnhookWindowsHookEx(g_hook); g_hook = x; }
    }
}

static void Finalizar(void) {
    if (!InterlockedExchange(&g_activo, 0)) return;
    if (g_th) {
        PostThreadMessage(g_hilo, WM_QUIT, 0, 0);
        WaitForSingleObject(g_th, 5000);
        CloseHandle(g_th); g_th = NULL;
    }
    Politicas(FALSE, TRUE);
}

static BOOL WINAPI Cierre(DWORD e) {
    if (e == CTRL_C_EVENT || e == CTRL_BREAK_EVENT) return TRUE;
    Finalizar(); return FALSE;
}

static DWORD WINAPI Hilo(LPVOID p) {
    MSG m; UINT_PTR tm; (void)p; g_hilo = GetCurrentThreadId();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    memset(g_pasada, 0, sizeof g_pasada);
    g_winL = g_winR = g_altL = FALSE;
    g_pasada[VK_LWIN] = DOWN(VK_LWIN); g_pasada[VK_RWIN] = DOWN(VK_RWIN); g_pasada[VK_LMENU] = DOWN(VK_LMENU);
    Politicas(TRUE, TRUE);
    ShellExecuteA(NULL, "open", "taskkill.exe", "/f /im GameBar.exe /im GameBarFTServer.exe", NULL, SW_HIDE);
    g_hook = SetWindowsHookExA(WH_KEYBOARD_LL, Hook, GetModuleHandle(NULL), 0);
    tm = SetTimer(NULL, 0, 2000, Tick);
    SetEvent(g_listo);
    while (g_hook && g_activo && GetMessage(&m, NULL, 0, 0) > 0) DispatchMessage(&m);
    if (tm) KillTimer(NULL, tm);
    if (g_hook) { UnhookWindowsHookEx(g_hook); g_hook = NULL; }
    return 0;
}

static void Iniciar(void) {
    DWORD modo; HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    if (__argc > 1 && !strcmp(__argv[1], "limpiar")) { if (EsAdmin()) Politicas(FALSE, TRUE); else Elevar("limpiar"); ExitProcess(0); }
    if (g_th) return;
    if (!EsAdmin()) {
        if (Elevar("")) ExitProcess(0);
        printf("Se requiere administrador (UAC cancelado).\nPulsa Enter.\n"); getchar(); ExitProcess(1);
    }
    InterlockedExchange(&g_activo, 1);
    SetConsoleCtrlHandler(Cierre, TRUE);
    if (GetConsoleMode(in, &modo)) SetConsoleMode(in, (modo | ENABLE_EXTENDED_FLAGS) & ~ENABLE_QUICK_EDIT_MODE);
    g_listo = CreateEvent(NULL, FALSE, FALSE, NULL);
    g_th = CreateThread(NULL, 0, Hilo, NULL, 0, NULL);
    WaitForSingleObject(g_listo, 5000); CloseHandle(g_listo); g_listo = NULL;
    if (!g_hook) { Finalizar(); printf("Error al bloquear.\n"); getchar(); ExitProcess(1); }
    atexit(Finalizar);
}
/* Carpeta de datos opcional. Si esta vacia (""), busca la subcarpeta LENGUAJES\
   junto al .exe o usa la misma carpeta del .exe. */
#define CARPETA_DATOS ""

#define LIMITE_MAX     9
#define TAM_TEXTO      (LIMITE_MAX + 1)
#define CANT_NUMEROS   6
#define MAX_NUMEROS    1000
#define MAX_LETRAS     30
#define TAM_NOMBRE     (MAX_LETRAS + 5)

#define BIEN        0
#define NO_EXISTE   1
#define VACIO       2
#define FORMATO_MAL 3
#define REPETIDO    4
#define DEMASIADOS  5

/* =====================================================================
   PARTE 1: BLOQUEO DE ATAJOS DE TECLADO Y POLITICAS
   ===================================================================== */


/* =====================================================================
   PARTE 2: LEER DATOS DEL TECLADO (validacion)
   ===================================================================== */

static void leer_digitos(char texto[], int maximo)
{
    int largo = 0;

    if (maximo > LIMITE_MAX) maximo = LIMITE_MAX;
    if (maximo < 1) maximo = 1;

    for (;;) {
        int tecla = _getch();

        if (tecla == 0 || tecla == 0xE0) {
            _getch();
            continue;
        }
        if (tecla == '\r') {
            if (largo > 0) break;
            continue;
        }
        if (tecla == '\b') {
            if (largo > 0) { largo--; printf("\b \b"); }
            continue;
        }
        if (tecla >= '0' && tecla <= '9' && largo < maximo) {
            texto[largo++] = (char)tecla;
            putchar(tecla);
        }
    }
    texto[largo] = '\0';
    putchar('\n');
}

static long leer_numero(int maximo)
{
    char texto[TAM_TEXTO];
    leer_digitos(texto, maximo);
    return atol(texto);
}

static void leer_nombre(char texto[], int maximo)
{
    int largo = 0, hayPunto = 0;

    for (;;) {
        int tecla = _getch();

        if (tecla == 0 || tecla == 0xE0) {
            _getch();
            continue;
        }
        if (tecla == '\r') {
            if (largo > 0 && texto[largo - 1] != '.') break;
            continue;
        }
        if (tecla == '\b') {
            if (largo > 0) {
                if (texto[largo - 1] == '.') hayPunto = 0;
                largo--;
                printf("\b \b");
            }
            continue;
        }
        if (largo >= maximo) continue;

        if ((tecla >= 'a' && tecla <= 'z') || (tecla >= 'A' && tecla <= 'Z')) {
            texto[largo++] = (char)tecla;
            putchar(tecla);
        } else if (tecla == '.' && !hayPunto && largo > 0) {
            texto[largo++] = '.';
            hayPunto = 1;
            putchar('.');
        }
    }
    texto[largo] = '\0';
    putchar('\n');
}

static void pedir_nombre(const char mensaje[], char nombre[])
{
    printf("%s: ", mensaje);
    leer_nombre(nombre, MAX_LETRAS);
    if (strchr(nombre, '.') == NULL)
        strcat(nombre, ".txt");
    printf("   -> se usara el fichero: %s\n", nombre);
}

/* =====================================================================
   PARTE 3: FICHEROS
   ===================================================================== */

static void ruta_completa(const char nombre[], char destino[])
{
    int i, ult = -1;
    char prueba[MAX_PATH];
    DWORD atr;

    if (CARPETA_DATOS[0] != '\0') {
        strncpy(destino, CARPETA_DATOS, MAX_PATH - 1);
        destino[MAX_PATH - 1] = '\0';
    } else {
        GetModuleFileNameA(NULL, destino, MAX_PATH);
        for (i = 0; destino[i] != '\0'; i++)
            if (destino[i] == '\\') ult = i;
        if (ult >= 0) destino[ult + 1] = '\0';
        else          destino[0] = '\0';

        /* Si existe una subcarpeta LENGUAJES\ junto al .exe, la usa por defecto */
        snprintf(prueba, MAX_PATH, "%sLENGUAJES", destino);
        atr = GetFileAttributesA(prueba);
        if (atr != INVALID_FILE_ATTRIBUTES && (atr & FILE_ATTRIBUTE_DIRECTORY)) {
            strncat(destino, "LENGUAJES\\", MAX_PATH - strlen(destino) - 1);
        }
    }
    strncat(destino, nombre, MAX_PATH - strlen(destino) - 1);
}

static int esta_en_vector(int numero, const int numeros[], int cantidad)
{
    int i;
    for (i = 0; i < cantidad; i++)
        if (numeros[i] == numero) return 1;
    return 0;
}

static void ordenar_mayor_a_menor(int numeros[], int cantidad)
{
    int i, j, auxiliar;
    for (i = 0; i < cantidad - 1; i++) {
        for (j = 0; j < cantidad - 1 - i; j++) {
            if (numeros[j] < numeros[j + 1]) {
                auxiliar = numeros[j];
                numeros[j] = numeros[j + 1];
                numeros[j + 1] = auxiliar;
            }
        }
    }
}

static int cargar_archivo(const char nombre[], int numeros[], int *cantidad)
{
    char ruta[MAX_PATH];
    FILE *archivo;
    int letra, digitos = 0, numero = 0;

    *cantidad = 0;
    ruta_completa(nombre, ruta);
    archivo = fopen(ruta, "r");
    if (archivo == NULL) return NO_EXISTE;

    letra = fgetc(archivo);
    if (letra == 0xEF) { fgetc(archivo); fgetc(archivo); }
    else ungetc(letra, archivo);

    for (;;) {
        letra = fgetc(archivo);

        if (letra >= '0' && letra <= '9') {
            if (digitos == LIMITE_MAX) { fclose(archivo); return FORMATO_MAL; }
            numero = numero * 10 + (letra - '0');
            digitos++;
        } else if (letra == ' ' || letra == '\t' || letra == '\r' || letra == '\n' || letra == EOF) {
            if (digitos > 0) {
                if (*cantidad == MAX_NUMEROS)                   { fclose(archivo); return DEMASIADOS; }
                if (esta_en_vector(numero, numeros, *cantidad)) { fclose(archivo); return REPETIDO; }
                numeros[*cantidad] = numero;
                (*cantidad)++;
                digitos = 0;
                numero = 0;
            }
            if (letra == EOF) break;
        } else {
            fclose(archivo);
            return FORMATO_MAL;
        }
    }
    fclose(archivo);
    if (*cantidad == 0) return VACIO;
    ordenar_mayor_a_menor(numeros, *cantidad);
    return BIEN;
}

static int guardar_archivo(const char nombre[], const int numeros[], int cantidad)
{
    char ruta[MAX_PATH];
    FILE *archivo;
    int i;

    ruta_completa(nombre, ruta);
    archivo = fopen(ruta, "w");
    if (archivo == NULL) return 0;
    for (i = 0; i < cantidad; i++)
        fprintf(archivo, "%d\n", numeros[i]);
    fclose(archivo);
    return 1;
}

static int pedir_numeros(const char nombre[])
{
    int numeros[CANT_NUMEROS];
    int i;

    printf("Escribe %d numeros, en cualquier orden pero sin repetir ninguno:\n", CANT_NUMEROS);
    for (i = 0; i < CANT_NUMEROS; i++) {
        for (;;) {
            long numero;
            printf("  Numero %d: ", i + 1);
            numero = leer_numero(LIMITE_MAX);
            if (esta_en_vector((int)numero, numeros, i)) {
                printf("  El %ld ya lo escribiste. Escribe otro.\n", numero);
                continue;
            }
            numeros[i] = (int)numero;
            break;
        }
    }
    return guardar_archivo(nombre, numeros, CANT_NUMEROS);
}

static int mostrar_error(const char nombre[], int codigo)
{
    char ruta[MAX_PATH];

    if (codigo == NO_EXISTE) {
        ruta_completa(nombre, ruta);
        printf("No se encontro '%s'. Se busca aqui: %s\n", nombre, ruta);
    }
    else if (codigo == VACIO)
        printf("'%s' esta vacio.\n", nombre);
    else if (codigo == FORMATO_MAL)
        printf("'%s' solo puede tener numeros enteros positivos (max. %d digitos) separados por espacios o saltos de linea.\n", nombre, LIMITE_MAX);
    else if (codigo == REPETIDO)
        printf("'%s' tiene un numero repetido.\n", nombre);
    else if (codigo == DEMASIADOS)
        printf("'%s' tiene mas de %d numeros.\n", nombre, MAX_NUMEROS);
    return codigo != BIEN;
}

static void mostrar_datos(const char nombre[], const int numeros[], int cantidad)
{
    int i;
    printf("   Datos de '%s':", nombre);
    for (i = 0; i < cantidad; i++) printf(" %d", numeros[i]);
    putchar('\n');
}

static int quiere_numeros_nuevos(void)
{
    long opcion;
    printf("   1) Usar estos numeros   2) Escribir numeros nuevos: ");
    for (;;) {
        opcion = leer_numero(1);
        if (opcion == 1 || opcion == 2) return opcion == 2;
        printf("   Escribe 1 o 2: ");
    }
}

static void pedir_archivo_entrada(const char mensaje[], char nombre[], int numeros[], int *cantidad)
{
    for (;;) {
        int codigo;

        pedir_nombre(mensaje, nombre);
        codigo = cargar_archivo(nombre, numeros, cantidad);

        if (codigo == VACIO || codigo == NO_EXISTE) {
            printf("'%s' %s. Hay que ingresar sus numeros.\n", nombre, codigo == VACIO ? "esta vacio" : "no existe");
            if (!pedir_numeros(nombre)) {
                printf("No se pudo escribir '%s'.\n", nombre);
                continue;
            }
            codigo = cargar_archivo(nombre, numeros, cantidad);
        } else if (codigo == BIEN) {
            mostrar_datos(nombre, numeros, *cantidad);
            if (!quiere_numeros_nuevos())
                return;
            if (!pedir_numeros(nombre)) {
                printf("No se pudo escribir '%s'.\n", nombre);
                continue;
            }
            codigo = cargar_archivo(nombre, numeros, cantidad);
        }
        if (mostrar_error(nombre, codigo))
            continue;

        mostrar_datos(nombre, numeros, *cantidad);
        return;
    }
}

static void pedir_archivo_salida(char nombre[], const char entrada1[], const char entrada2[])
{
    for (;;) {
        pedir_nombre("Fichero de salida", nombre);
        if (_stricmp(nombre, entrada1) != 0 && _stricmp(nombre, entrada2) != 0)
            return;
        printf("El fichero de salida no puede ser uno de los de entrada.\n");
    }
}

/* =====================================================================
   PARTE 4: OPERACIONES (AND, OR, XOR)
   ===================================================================== */

static int operacion_and(const int a[], int cantA, const int b[], int cantB, int resultado[])
{
    int i = 0, j = 0, cantidad = 0;
    while (i < cantA && j < cantB) {
        if (a[i] == b[j])      { resultado[cantidad++] = a[i]; i++; j++; }
        else if (a[i] > b[j])  i++;
        else                   j++;
    }
    return cantidad;
}

static int operacion_or(const int a[], int cantA, const int b[], int cantB, int resultado[])
{
    int i = 0, j = 0, cantidad = 0;
    while (i < cantA && j < cantB) {
        if (a[i] == b[j])      { resultado[cantidad++] = a[i]; i++; j++; }
        else if (a[i] > b[j])  resultado[cantidad++] = a[i++];
        else                   resultado[cantidad++] = b[j++];
    }
    while (i < cantA) resultado[cantidad++] = a[i++];
    while (j < cantB) resultado[cantidad++] = b[j++];
    return cantidad;
}

static int operacion_xor(const int a[], int cantA, const int b[], int cantB, int resultado[])
{
    int i = 0, j = 0, cantidad = 0;
    while (i < cantA && j < cantB) {
        if (a[i] == b[j])      { i++; j++; }
        else if (a[i] > b[j])  resultado[cantidad++] = a[i++];
        else                   resultado[cantidad++] = b[j++];
    }
    while (i < cantA) resultado[cantidad++] = a[i++];
    while (j < cantB) resultado[cantidad++] = b[j++];
    return cantidad;
}

/* =====================================================================
   PARTE 5: PROGRAMA PRINCIPAL
   ===================================================================== */

static int menu(void)
{
    long opcion;
    printf("\n1) AND: los numeros que se repiten (estan en los dos ficheros)\n"
           "2) OR : los numeros que estan en cualquiera de los dos, sin repetir\n"
           "3) XOR: los numeros unicos (estan en un fichero, pero no en los dos)\n"
           "4) Cambiar ficheros (volver a ingresarlos)\n"
           "0) Salir\n"
           "Opcion: ");
    for (;;) {
        opcion = leer_numero(1);
        if (opcion >= 0 && opcion <= 4) return (int)opcion;
        printf("Opcion no valida (0-4): ");
    }
}

static int vectorA[MAX_NUMEROS];
static int vectorB[MAX_NUMEROS];
static int resultado[2 * MAX_NUMEROS];

int main(void)
{
    char nombreA[TAM_NOMBRE], nombreB[TAM_NOMBRE], nombreSalida[TAM_NOMBRE];
    int cantA = 0, cantB = 0, cantResultado, opcion, i;

    Iniciar();

    printf("Nombres de fichero: letras y un punto (a, b, c o a.txt). Sin punto, se anade .txt automaticamente.\n\n");
    do {
        pedir_archivo_entrada("Primer fichero de entrada", nombreA, vectorA, &cantA);
        pedir_archivo_entrada("Segundo fichero de entrada", nombreB, vectorB, &cantB);
        pedir_archivo_salida(nombreSalida, nombreA, nombreB);

        while ((opcion = menu()) != 0 && opcion != 4) {
            if (opcion == 1)      cantResultado = operacion_and(vectorA, cantA, vectorB, cantB, resultado);
            else if (opcion == 2) cantResultado = operacion_or(vectorA, cantA, vectorB, cantB, resultado);
            else                  cantResultado = operacion_xor(vectorA, cantA, vectorB, cantB, resultado);

            if (guardar_archivo(nombreSalida, resultado, cantResultado)) {
                printf("Hecho: %d numeros guardados en '%s' (de mayor a menor):", cantResultado, nombreSalida);
                for (i = 0; i < cantResultado; i++) printf(" %d", resultado[i]);
                putchar('\n');
            } else {
                printf("No se pudo escribir '%s'.\n", nombreSalida);
            }
        }
        if (opcion == 4) printf("\n--- Se vuelven a pedir los ficheros ---\n\n");
    } while (opcion != 0);

    Finalizar();
    return 0;
}
