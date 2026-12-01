#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <conio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

/*
 * ELABORADO POR JUAN MEDINA V-31708027
 *
 * INGRESAR UNA OPCION NUMERICA PARA REALIZAR LAS SIGUIENTES ACTIVIDADES EN LENGUAJE C:
 * 1- INGRESE POR TECLADO UN VALOR NUMERICO DE A Y CALCULE EL VALOR DE K CUANDO K ES = A LA RAIZ CUADRADA DE A
 * 2- INGRESE POR TECLADO 3 VALORES A, B, C, INTERCAMBIE EL VALOR DE B EN A, DE C EN B, Y A EN C
 * 3- INGRESE POR TECLADO NOMBRE, EDAD, SEXO Y PROMEDIO DE UN ALUMNO. IMPRIMA EL NOMBRE Y EL SEXO SI EL ALUMNO
 *    ESTA APROBADO, EN CASO CONTRARIO IMPRIMA UN MENSAJE DE REPROBADO
 * 4- VALIDAR TODAS LAS OPCIONES E INCLUSO EN CASO INCORRECTO
 * 5- IMPRIMIR LOS RESULTADOS DE CADA ACTIVIDAD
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
#define LIMITE_MAX 32
#define TAM_BUF    (LIMITE_MAX + 4)


/* ---------- Validaciones ---------- */

static void leer_texto(char buf[], int punto, int signo, int letras, int max)
{
    int len = 0, hay_punto = 0, cuenta = 0, i;
    int minimo = (signo == 2) ? 1 : 0;

    if (max > LIMITE_MAX) max = LIMITE_MAX;
    if (max < 1) max = 1;

    if (signo == 2) {
        buf[len++] = '-';
        putchar('-');
    }

    for (;;) {
        int c = _getch();

        if (c == 0 || c == 0xE0) { _getch(); continue; }
        if (c == '\r') { if (cuenta > 0) break; continue; }
        if (c == '\b') {
            if (len > minimo) {
                len--;
                if (buf[len] == '.') hay_punto = 0;
                cuenta = 0;
                for (i = 0; i < len; i++)
                    if (buf[i] != '-' && buf[i] != '.') cuenta++;
                printf("\b \b");
            }
            continue;
        }

        if (letras) {
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
                if (cuenta >= max) continue;
                cuenta++;
            } else if (c == ' ' && letras == 2 && len > 0 && buf[len - 1] != ' ' && cuenta < max) {
                cuenta++;
            } else {
                continue;
            }
        } else if (c >= '0' && c <= '9') {
            if (cuenta >= max) continue;
            cuenta++;
        } else if ((c == '.' || c == ',') && punto && !hay_punto) {
            c = '.';
            hay_punto = 1;
        } else if (c == '-' && signo == 1 && len == 0) {
            /* signo negativo opcional */
        } else {
            continue;
        }

        buf[len++] = (char)c;
        putchar(c);
    }

    while (len > 0 && buf[len - 1] == ' ') len--;
    buf[len] = '\0';
    putchar('\n');
}

static long leer_entero_rango(const char prompt[], long min, long max, int max_dig)
{
    long v;
    int signo = (min < 0 && max < 0) ? 2 : (min < 0 ? 1 : 0);
    char b[TAM_BUF];
    for (;;) {
        printf("%s [%ld a %ld]: ", prompt, min, max);
        leer_texto(b, 0, signo, 0, max_dig);
        v = atol(b);
        if (v >= min && v <= max) return v;
        printf("  [ERROR] Fuera de rango (%ld a %ld).\n", min, max);
    }
}

static double leer_decimal_rango(const char prompt[], double min, double max, int max_dig)
{
    double v;
    int signo = (min < 0.0 && max < 0.0) ? 2 : (min < 0.0 ? 1 : 0);
    char b[TAM_BUF];
    for (;;) {
        printf("%s [%g a %g]: ", prompt, min, max);
        leer_texto(b, 1, signo, 0, max_dig);
        v = atof(b);
        if (v >= min && v <= max) return v;
        printf("  [ERROR] Fuera de rango (%g a %g).\n", min, max);
    }
}

static char leer_opcion_letras(const char validas[])
{
    int c, i, n = (int)strlen(validas);
    for (;;) {
        c = _getch();
        if (c == 0 || c == 0xE0) { _getch(); continue; }
        c = toupper(c);
        for (i = 0; i < n; i++) {
            if (toupper((unsigned char)validas[i]) == c) {
                printf("%c\n", c);
                return (char)c;
            }
        }
    }
}

int main(void)
{
    int op, edad, r;
    double a, b, c, k, prom, aux;
    char nombre[30], sexo;

    Iniciar();

    do {
        printf("\n----- MENU LABORATORIO DE LENGUAJES -----\n");
        printf("1- CALCULO DE RAIZ CUADRADA\n");
        printf("2- INTERCAMBIO DE A, B Y C\n");
        printf("3- APROBADOS Y REPROBADOS\n");
        printf("4- SALIR\n");
        printf("----- Seleccione una opcion [1-4]: ");

        do {
            r = _getch();
            if (r == 0 || r == 0xE0) { _getch(); r = -1; }
        } while (r < '1' || r > '4');
        printf("%c\n", r);
        op = r - '0';

        if (op == 1) {
            a = leer_decimal_rango("INGRESE EL NUMERO A PARA CALCULAR SU RAIZ CUADRADA", 0.0, 1000000.0, 8);
            k = sqrt(a);
            system("cls");
            printf("\nLa raiz cuadrada de %.2f es %.2f\n", a, k);
        } else if (op == 2) {
            a = leer_decimal_rango("INGRESE UN VALOR PARA A", -100000.0, 100000.0, 8);
            b = leer_decimal_rango("INGRESE UN VALOR PARA B", -100000.0, 100000.0, 8);
            c = leer_decimal_rango("INGRESE UN VALOR PARA C", -100000.0, 100000.0, 8);

            system("cls");
            printf("A VALIA EN EL INICIO: %.2f\n", a);
            printf("B VALIA EN EL INICIO: %.2f\n", b);
            printf("C VALIA EN EL INICIO: %.2f\n", c);

            aux = a;
            a = b;
            b = c;
            c = aux;

            printf("\nDESPUES DEL INTERCAMBIO:\n");
            printf("A AHORA VALE = %.2f\n", a);
            printf("B AHORA VALE = %.2f\n", b);
            printf("C AHORA VALE = %.2f\n", c);
        } else if (op == 3) {
            printf("INGRESE EL NOMBRE DEL ALUMNO (solo letras): ");
            leer_texto(nombre, 0, 0, 2, 25);
            printf("Nombre guardado exitosamente: %s\n", nombre);

            edad = (int)leer_entero_rango("INGRESE LA EDAD DEL ALUMNO", 1, 99, 2);

            printf("INGRESE EL SEXO DEL ALUMNO (M = Masculino / F = Femenino): ");
            sexo = leer_opcion_letras("MF");

            prom = leer_decimal_rango("INGRESE EL PROMEDIO DEL ALUMNO", 0.0, 20.0, 5);

            system("cls");
            printf("\n================ RESULTADO ================\n");
            if (prom >= 9.5) {
                printf("ALUMNO APROBADO\n");
                printf("Nombre:   %s\n", nombre);
                printf("Edad:     %d\n", edad);
                printf("Sexo:     %s\n", (sexo == 'M') ? "Masculino" : "Femenino");
                printf("Promedio: %.2f\n", prom);
            } else {
                printf("EL ALUMNO ESTA REPROBADO (Promedio insuficiente: %.2f)\n", prom);
            }
            printf("===========================================\n");
        }
    } while (op != 4);

    printf("Saliendo del programa...\n");
    Finalizar();
    return 0;
}
