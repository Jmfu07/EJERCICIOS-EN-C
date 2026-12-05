/* 
 * JUAN MEDINA V-31708027
 *
 * Ejercicio 2: leer un vector de 10 numeros reales, calcular el promedio
 * e indicar cuantos elementos son mayores que el promedio y cuantos son
 * menores o iguales. Cada numero admite como maximo 6 caracteres al
 * escribirlo. Incluye bloqueo completo de atajos (Win+L, Ctrl+Alt+Supr,
 * Ctrl+C/V, Esc, Alt+F4). Se sale con la opcion 0.
 */
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <conio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N          10
#define MAX_CARACT 6
#define PERMITIR_ALTGR 1
#define DOWN(vk) ((GetAsyncKeyState(vk) & 0x8000) != 0)
#define POL "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\"

#define NUM_POL 14
static HHOOK  g_hook;
static HANDLE g_th, g_listo;
static DWORD  g_hilo, g_orig[NUM_POL];
static volatile LONG g_activo;
static BYTE   g_tecla[256], g_est[NUM_POL];

static const DWORD POL_CFG[NUM_POL] = { 1,1,1,1,1, 0x600,0x600,0x600, 0x101,0x101,0x500,0x101,0x108,0x100 };
static const char *POL_RUTA[NUM_POL] = {
    POL "System", POL "System", POL "System", POL "Explorer", POL "Explorer",
    "Software\\Microsoft\\Windows\\CurrentVersion\\GameDVR", "System\\GameConfigStore", "Software\\Microsoft\\GameBar",
    POL "System", POL "System", POL "System", "SOFTWARE\\Policies\\Microsoft\\Windows\\System",
    "SOFTWARE\\Microsoft\\Windows Embedded\\EmbeddedLogon", "SOFTWARE\\Policies\\Microsoft\\Windows\\GameDVR"
};
static const char *POL_NOM[NUM_POL] = {
    "DisableLockWorkstation", "DisableTaskMgr", "DisableChangePassword", "NoLogoff", "NoClose",
    "AppCaptureEnabled", "GameDVR_Enabled", "UseNexusForGameBarEnabled", "DisableLockWorkstation",
    "HideFastUserSwitching", "shutdownwithoutlogon", "DontDisplayNetworkSelectionUI", "BrandingNeutral", "AllowGameDVR"
};

static BOOL EsAdmin(void) {
    HANDLE t = NULL; TOKEN_ELEVATION e; DWORD n;
    BOOL r = OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &t)
          && GetTokenInformation(t, TokenElevation, &e, sizeof e, &n) && e.TokenIsElevated;
    if (t) CloseHandle(t);
    return r;
}

static BOOL Elevar(const char a[]) {
    char exe[MAX_PATH]; GetModuleFileNameA(NULL, exe, MAX_PATH);
    return (INT_PTR)ShellExecuteA(NULL, "runas", exe, a, NULL, SW_SHOWNORMAL) > 32;
}

static BOOL RegOp(HKEY r, const char k[], const char n[], DWORD *v, int op) {
    HKEY h = NULL; DWORD t = 0, s = sizeof(DWORD);
    LONG e = (op == 1 ? RegCreateKeyExA(r, k, 0, NULL, 0, KEY_SET_VALUE | KEY_WOW64_64KEY, NULL, &h, NULL)
                      : RegOpenKeyExA(r, k, 0, (op ? KEY_SET_VALUE : KEY_QUERY_VALUE) | KEY_WOW64_64KEY, &h));
    if (e) return FALSE;
    if (op == 0) e = (RegQueryValueExA(h, n, NULL, &t, (LPBYTE)v, &s) == 0 && t == REG_DWORD) ? 0 : 1;
    else if (op == 2) RegDeleteValueA(h, n);
    else RegSetValueExA(h, n, 0, REG_DWORD, (const BYTE *)v, s);
    RegCloseKey(h); return e == 0;
}

static void Politicas(BOOL on, BOOL ro) {
    const char rk[] = "Software\\Microsoft\\Windows\\CurrentVersion\\RunOnce"; HKEY h = NULL; int i;
    if (ro && on && !RegCreateKeyExA(HKEY_CURRENT_USER, rk, 0, NULL, 0, KEY_SET_VALUE | KEY_WOW64_64KEY, NULL, &h, NULL)) {
        char exe[MAX_PATH], cmd[MAX_PATH + 16]; GetModuleFileNameA(NULL, exe, MAX_PATH); sprintf(cmd, "\"%s\" limpiar", exe);
        RegSetValueExA(h, "BloqueoAtajos", 0, REG_SZ, (const BYTE *)cmd, (DWORD)strlen(cmd) + 1); RegCloseKey(h);
    } else if (ro && !on) RegOp(HKEY_CURRENT_USER, rk, "BloqueoAtajos", NULL, 2);
    for (i = 0; i < NUM_POL; i++) {
        DWORD c = POL_CFG[i], v = c & 0xFF, u = 1; HKEY r = (c & 0x100) ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER;
        if (on) {
            if (!g_est[i]) g_est[i] = RegOp(r, POL_RUTA[i], POL_NOM[i], &g_orig[i], 0) ? 2 : 1;
            RegOp(r, POL_RUTA[i], POL_NOM[i], &v, (c & 0x200) ? 3 : 1);
        } else if (g_est[i] == 2) { RegOp(r, POL_RUTA[i], POL_NOM[i], &g_orig[i], 3); g_est[i] = 0; }
        else if (!g_est[i] && (c & 0x400)) RegOp(r, POL_RUTA[i], POL_NOM[i], &u, 3);
        else { RegOp(r, POL_RUTA[i], POL_NOM[i], NULL, 2); g_est[i] = 0; }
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
    BOOL ab = (w == WM_KEYDOWN || w == WM_SYSKEYDOWN), ag, win, alt, ctl, p;
    if (c != HC_ACTION || !g_activo || (k->flags & LLKHF_INJECTED)) return CallNextHookEx(g_hook, c, w, l);
    if (vk == 0xFF) return 1;
    if (vk == VK_LWIN || vk == VK_RWIN || vk == VK_LMENU || vk == VK_MENU || (!PERMITIR_ALTGR && vk == VK_RMENU)) {
        g_tecla[vk] = (BYTE)(ab ? (g_tecla[vk] | 2) : (g_tecla[vk] & ~2));
        if (!ab && (g_tecla[vk] & 1)) { g_tecla[vk] = 0; return CallNextHookEx(g_hook, c, w, l); }
        return 1;
    }
    if (vk == VK_RMENU || vk == VK_SHIFT || vk == VK_CONTROL || (vk >= VK_LSHIFT && vk <= VK_RCONTROL))
        return CallNextHookEx(g_hook, c, w, l);
    if (!ab) { p = g_tecla[vk] & 1; g_tecla[vk] = 0; return p ? CallNextHookEx(g_hook, c, w, l) : 1; }
    ag  = PERMITIR_ALTGR && DOWN(VK_RMENU);
    win = ((g_tecla[VK_LWIN] | g_tecla[VK_RWIN]) & 2) || DOWN(VK_LWIN) || DOWN(VK_RWIN);
    alt = ((g_tecla[VK_LMENU] | g_tecla[VK_MENU]) & 2) || DOWN(VK_LMENU) || (!ag && DOWN(VK_MENU));
    ctl = !ag && (DOWN(VK_CONTROL) || DOWN(VK_LCONTROL) || DOWN(VK_RCONTROL));
    if (win || alt || ctl || (ag && vk == VK_SPACE) || !Permitida(vk)) return 1;
    g_tecla[vk] = 1;
    return CallNextHookEx(g_hook, c, w, l);
}

static void Finalizar(void) {
    if (!InterlockedExchange(&g_activo, 0)) return;
    if (g_th) { PostThreadMessage(g_hilo, WM_QUIT, 0, 0); WaitForSingleObject(g_th, 5000); CloseHandle(g_th); g_th = NULL; }
    Politicas(FALSE, TRUE);
}

static BOOL WINAPI Cierre(DWORD e) {
    if (e == CTRL_C_EVENT || e == CTRL_BREAK_EVENT) return TRUE;
    Finalizar(); return FALSE;
}

static DWORD WINAPI Hilo(LPVOID p) {
    MSG m; int n = 0; UINT_PTR tm; (void)p; g_hilo = GetCurrentThreadId();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    memset(g_tecla, 0, sizeof g_tecla);
    g_tecla[VK_LWIN] = DOWN(VK_LWIN); g_tecla[VK_RWIN] = DOWN(VK_RWIN); g_tecla[VK_LMENU] = DOWN(VK_LMENU);
    Politicas(TRUE, TRUE);
    ShellExecuteA(NULL, "open", "taskkill.exe", "/f /im GameBar.exe /im GameBarFTServer.exe", NULL, SW_HIDE);
    g_hook = SetWindowsHookExA(WH_KEYBOARD_LL, Hook, GetModuleHandle(NULL), 0);
    tm = SetTimer(NULL, 0, 2000, NULL); SetEvent(g_listo);
    while (g_hook && g_activo && GetMessage(&m, NULL, 0, 0) > 0) {
        if (m.message == WM_TIMER && g_activo) {
            Politicas(TRUE, FALSE);
            if (++n % 10 == 0) { HHOOK x = SetWindowsHookExA(WH_KEYBOARD_LL, Hook, GetModuleHandle(NULL), 0); if (x) { UnhookWindowsHookEx(g_hook); g_hook = x; } }
        } else DispatchMessage(&m);
    }
    if (tm) KillTimer(NULL, tm);
    if (g_hook) { UnhookWindowsHookEx(g_hook); g_hook = NULL; }
    return 0;
}

static void Iniciar(void) {
    DWORD modo; HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    if (__argc > 1 && !strcmp(__argv[1], "limpiar")) { if (EsAdmin()) Politicas(FALSE, TRUE); else Elevar("limpiar"); ExitProcess(0); }
    if (g_th) return;
    if (!EsAdmin()) { if (Elevar("")) ExitProcess(0); printf("Se requiere administrador.\n"); getchar(); ExitProcess(1); }
    InterlockedExchange(&g_activo, 1); SetConsoleCtrlHandler(Cierre, TRUE);
    if (GetConsoleMode(in, &modo)) SetConsoleMode(in, (modo | ENABLE_EXTENDED_FLAGS) & ~ENABLE_QUICK_EDIT_MODE);
    g_listo = CreateEvent(NULL, FALSE, FALSE, NULL);
    g_th = CreateThread(NULL, 0, Hilo, NULL, 0, NULL);
    WaitForSingleObject(g_listo, 5000); CloseHandle(g_listo); g_listo = NULL;
    if (!g_hook) { Finalizar(); printf("Error al bloquear.\n"); getchar(); ExitProcess(1); }
    atexit(Finalizar);
}

static double leer_real(void)
{
    char buf[MAX_CARACT + 1];
    int len = 0, hay_punto = 0, hay_digito = 0, i;

    for (;;) {
        int c = _getch();

        if (c == 0 || c == 0xE0) {
            _getch();
            continue;
        }
        if (c == '\r') {
            if (hay_digito) break;
            continue;
        }
        if (c == '\b') {
            if (len > 0) {
                len--;
                if (buf[len] == '.') hay_punto = 0;
                hay_digito = 0;
                for (i = 0; i < len; i++)
                    if (buf[i] >= '0' && buf[i] <= '9') hay_digito = 1;
                printf("\b \b");
            }
            continue;
        }

        if (len >= MAX_CARACT)
            continue;

        if (c >= '0' && c <= '9') {
            hay_digito = 1;
        } else if ((c == '.' || c == ',') && !hay_punto) {
            c = '.';
            hay_punto = 1;
        } else if (c == '-' && len == 0) {
            /* signo negativo solo al inicio */
        } else {
            continue;
        }

        buf[len++] = (char)c;
        putchar(c);
    }

    buf[len] = '\0';
    putchar('\n');
    return atof(buf);
}

int main(void)
{
    int opcion, i;
    double v[N], suma, promedio;
    int mayores, menores_iguales, repetir;
    int r;

    Iniciar();

    printf("Bloqueo activo: Win+L, Ctrl+Alt+Supr, Ctrl+C/V, Esc, etc. deshabilitados.\n");

    do {
        printf("\n===== VECTOR DE %d NUMEROS REALES =====\n", N);
        printf("1. Ingresar vector y calcular\n");
        printf("0. Salir\n");
        printf("Opcion: ");

        do {
            r = _getch();
            if (r == 0 || r == 0xE0) { _getch(); r = -1; }
        } while (r != '0' && r != '1');
        printf("%c\n", r);
        opcion = r - '0';

        switch (opcion) {
        case 1:
            do {
                suma = 0.0;
                mayores = 0;
                menores_iguales = 0;

                printf("Escribe %d numeros reales (maximo %d caracteres cada uno):\n", N, MAX_CARACT);
                for (i = 0; i < N; i++) {
                    printf("Elemento %d: ", i + 1);
                    v[i] = leer_real();
                    suma += v[i];
                }

                promedio = suma / N;

                for (i = 0; i < N; i++) {
                    if (v[i] > promedio)
                        mayores++;
                    else
                        menores_iguales++;
                }

                printf("\nPromedio: %.2f\n", promedio);
                printf("Mayores que el promedio: %d\n", mayores);
                printf("Menores o iguales al promedio: %d\n", menores_iguales);

                printf("\nDesea volver a ingresar %d numeros reales? (S/N): ", N);
                do {
                    r = _getch();
                    if (r == 0 || r == 0xE0) { _getch(); r = -1; }
                } while (r != 's' && r != 'S' && r != 'n' && r != 'N');
                printf("%c\n", r);
                repetir = (r == 's' || r == 'S');
            } while (repetir);
            break;
        case 0:
            printf("Saliendo...\n");
            Finalizar();
            break;
        }
    } while (opcion != 0);

    return 0;
}
