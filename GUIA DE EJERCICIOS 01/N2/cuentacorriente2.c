#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <conio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ELABORADO POR JUAN MEDINA 13/08/2026
 * 2.- Cuenta corriente Banco Nacional (BFC) con saldo inicial de 520 BsF.
 * (Version 2: clave guardada 1234 con maximo 3 intentos, bloqueo al fallar)
 *   1.- Consulta saldo.
 *   2.- Retiro.
 *   3.- Deposito.
 *   4.- Salir.
 */

#define PERMITIR_ALTGR 1
#define CLAVE_CORRECTA 1234
#define MAX_INTENTOS   3
#define MAX_MONTO_DIG  8
#define DOWN(vk)       ((GetAsyncKeyState(vk) & 0x8000) != 0)
#define POL            "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\"

/* ==================== BLOQUEO DE TECLADO Y POLITICAS ===================== */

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

/* ==================== VALIDACIONES Y LOGICA DEL EJERCICIO ================ */

static int leer_clave_4_digitos(void) {
    char buf[5]; int len = 0;
    for (;;) {
        int c = _getch();
        if (c == 0 || c == 0xE0) { _getch(); continue; }
        if (c == '\r') { if (len == 4) break; continue; }
        if (c == '\b') { if (len > 0) { len--; printf("\b \b"); } continue; }
        if (c >= '0' && c <= '9' && len < 4) { buf[len++] = (char)c; putchar('*'); }
    }
    buf[4] = '\0'; putchar('\n');
    return (int)atol(buf);
}

static double leer_monto_pos(int max_dig) {
    char buf[20]; int len = 0, hay_pto = 0, cuenta = 0;
    for (;;) {
        int c = _getch();
        if (c == 0 || c == 0xE0) { _getch(); continue; }
        if (c == '\r') { if (cuenta > 0) break; continue; }
        if (c == '\b') {
            if (len > 0) {
                len--;
                if (buf[len] == '.') hay_pto = 0; else cuenta--;
                printf("\b \b");
            }
            continue;
        }
        if (c >= '0' && c <= '9') { if (cuenta >= max_dig) continue; cuenta++; }
        else if ((c == '.' || c == ',') && !hay_pto && cuenta < max_dig) { c = '.'; hay_pto = 1; }
        else continue;
        buf[len++] = (char)c; putchar(c);
    }
    buf[len] = '\0'; putchar('\n');
    return atof(buf);
}

static int leer_opcion_menu(void) {
    for (;;) {
        int c = _getch();
        if (c == 0 || c == 0xE0) { _getch(); continue; }
        if (c >= '1' && c <= '4') { printf("%c\n", c); return c - '0'; }
        if (c >= 32 && c <= 126) printf("\n  Opcion '%c' incorrecta. Elija [1-4]: ", c);
    }
}

int main(void) {
    double saldo = 520.00, monto;
    int op, clave, intentos = 0;

    Iniciar();

    while (intentos < MAX_INTENTOS) {
        system("cls");
        printf("--- CONTROL DE ACCESO BFC ---\n");
        printf("Intentos fallidos: %d/%d\n\n", intentos, MAX_INTENTOS);
        printf("Ingrese su clave secreta (4 digitos): ");
        clave = leer_clave_4_digitos();
        if (clave == CLAVE_CORRECTA) break;
        intentos++;
        printf("Error: Clave incorrecta.\n");
        if (intentos < MAX_INTENTOS) {
            printf("Presione una tecla para intentar de nuevo...");
            _getch();
        }
    }

    if (intentos >= MAX_INTENTOS) {
        system("cls");
        printf("\n[ALERTA] Ha superado los %d intentos permitidos. Cuenta bloqueada.\n", MAX_INTENTOS);
        printf("Presione una tecla para salir...");
        _getch();
        Finalizar();
        return 0;
    }

    system("cls");
    printf("Clave aceptada. Acceso concedido.\n");

    do {
        printf("\n--- BIENVENIDO AL BANCO NACIONAL (BFC) ---\n");
        printf("1. Consulta de saldo\n");
        printf("2. Retiro\n");
        printf("3. Deposito\n");
        printf("4. Salir\n");
        printf("Ingrese su opcion [1-4]: ");
        op = leer_opcion_menu();

        switch (op) {
        case 1:
            printf("\nSaldo actual: %.2f BsF\n", saldo);
            break;
        case 2:
            if (saldo <= 0.0) {
                printf("\nNo dispone de fondos para retirar.\n");
            } else {
                do {
                    printf("\nIngrese el monto a retirar (max %.2f BsF): ", saldo);
                    monto = leer_monto_pos(MAX_MONTO_DIG);
                    if (monto <= 0.0 || monto > saldo)
                        printf("  Error: monto invalido o fondos insuficientes (saldo: %.2f BsF).\n", saldo);
                } while (monto <= 0.0 || monto > saldo);
                saldo -= monto;
                printf("Retiro exitoso. Nuevo saldo: %.2f BsF\n", saldo);
            }
            break;
        case 3:
            do {
                printf("\nIngrese el monto a depositar (mayor a 0): ");
                monto = leer_monto_pos(MAX_MONTO_DIG);
                if (monto <= 0.0) printf("  Error: el monto debe ser mayor a 0.\n");
            } while (monto <= 0.0);
            saldo += monto;
            printf("Deposito exitoso. Nuevo saldo: %.2f BsF\n", saldo);
            break;
        case 4:
            printf("\nGracias por usar los servicios del Banco Nacional. Hasta luego!\n");
            break;
        }
    } while (op != 4);

    Finalizar();
    return 0;
}
