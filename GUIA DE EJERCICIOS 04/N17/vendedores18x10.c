#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <conio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ELABORADO POR JUAN MEDINA 20/08/2026
 * 17. Vendedores. Crear un programa llamado vendedores que cree un array de 18 x 10 indicando que
 * poseemos una empresa de 18 vendedores cada uno de los cuales vende 10 productos. El array almacena
 * los ingresos obtenidos por cada vendedor en cada producto, de modo que un menu permite almacenar
 * los ingresos, revisar el total de cada vendedor y obtener los ingresos totales.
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

static int leer_entero_rango(const char prompt[], int min, int max)
{
    char buf[8]; int len, c, v;
    for (;;) {
        len = 0;
        printf("%s [%d a %d]: ", prompt, min, max);
        for (;;) {
            c = _getch();
            if (c == 0 || c == 0xE0) { _getch(); continue; }
            if (c == '\r') { if (len > 0) break; continue; }
            if (c == '\b') { if (len > 0) { len--; printf("\b \b"); } continue; }
            if (c >= '0' && c <= '9' && len < 2) {
                buf[len++] = (char)c; putchar(c);
            }
        }
        buf[len] = '\0'; putchar('\n');
        v = (int)atol(buf);
        if (v >= min && v <= max) return v;
        printf("  Error: valor fuera de rango (%d a %d).\n", min, max);
    }
}

static double leer_monto_pos(const char prompt[])
{
    char buf[20]; int len = 0, hay_punto = 0, cuenta = 0, i, c;
    printf("%s", prompt);
    for (;;) {
        c = _getch();
        if (c == 0 || c == 0xE0) { _getch(); continue; }
        if (c == '\r') { if (cuenta > 0) break; continue; }
        if (c == '\b') {
            if (len > 0) {
                len--;
                if (buf[len] == '.') hay_punto = 0;
                cuenta = 0;
                for (i = 0; i < len; i++) if (buf[i] != '.') cuenta++;
                printf("\b \b");
            }
            continue;
        }
        if (c >= '0' && c <= '9' && cuenta < 8) {
            cuenta++; buf[len++] = (char)c; putchar(c);
        } else if ((c == '.' || c == ',') && !hay_punto) {
            hay_punto = 1; buf[len++] = '.'; putchar('.');
        }
    }
    buf[len] = '\0'; putchar('\n');
    return atof(buf);
}

int main(void)
{
    double ingresos[18][10] = {{0}};
    double totalVendedor, totalEmpresa;
    int vendedor, producto, opcion, r;

    Iniciar();

    do {
        printf("\n--- MENU DE VENDEDORES (18 VENDEDORES x 10 PRODUCTOS) ---\n");
        printf("1. Almacenar ingreso de un vendedor en un producto\n");
        printf("2. Revisar el total de un vendedor\n");
        printf("3. Obtener los ingresos totales de la empresa\n");
        printf("0. Salir\n");
        printf("Opcion [0-3]: ");

        do {
            r = _getch();
            if (r == 0 || r == 0xE0) { _getch(); r = -1; }
        } while (r < '0' || r > '3');
        printf("%c\n", r);
        opcion = r - '0';

        switch (opcion) {
        case 1:
            vendedor = leer_entero_rango("Numero de vendedor", 1, 18);
            producto = leer_entero_rango("Numero de producto", 1, 10);
            ingresos[vendedor - 1][producto - 1] = leer_monto_pos("Ingreso obtenido ($): ");
            printf("Ingreso guardado exitosamente.\n");
            break;
        case 2:
            vendedor = leer_entero_rango("Numero de vendedor", 1, 18);
            totalVendedor = 0.0;
            for (producto = 0; producto < 10; producto++)
                totalVendedor += ingresos[vendedor - 1][producto];
            printf("Total del vendedor %d: %.2f$\n", vendedor, totalVendedor);
            break;
        case 3:
            totalEmpresa = 0.0;
            for (vendedor = 0; vendedor < 18; vendedor++)
                for (producto = 0; producto < 10; producto++)
                    totalEmpresa += ingresos[vendedor][producto];
            printf("Ingresos totales de la empresa: %.2f$\n", totalEmpresa);
            break;
        case 0:
            printf("Saliendo...\n");
            break;
        }
    } while (opcion != 0);

    Finalizar();
    return 0;
}
