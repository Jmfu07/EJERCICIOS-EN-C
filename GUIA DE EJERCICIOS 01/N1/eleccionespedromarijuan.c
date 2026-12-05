#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <conio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ELABORADO POR JUAN MEDINA 07/08/2026
 * 1.- En una eleccion realizada en un municipio, se presentaron tres candidatos: Pedro, Maria y Juan.
 * Por cada votante se elaboro un registro asi: Cedula de Identidad y el valor del voto.
 *   - 1 = Pedro, 2 = Maria, 3 = Juan, cualquier otrobbopP:? digito = Voto nulo.
 * Se pide: a) Votos de cada candidato, b) Votos nulos, c) Quien gano las elecciones.
 * Utilizar el ciclo Haga-Mientras con respuesta al operador.
 */

#define PERMITIR_ALTGR 1
#define MAX_VOTANTES   1000
#define MAX_CED_MIN    6
#define MAX_CED_MAX    8
#define DOWN(vk)       ((GetAsyncKeyState(vk) & 0x8000) != 0)
#define POL            "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\"

/* ==================== BLOQUEO DE TECLADO Y POLITICAS ===================== */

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

/* ==================== VALIDACIONES Y LOGICA DEL EJERCICIO ================ */

static long leer_digitos_pos(int min_dig, int max_dig) {
    char buf[16]; int len = 0;
    for (;;) {
        int c = _getch();
        if (c == 0 || c == 0xE0) { _getch(); continue; }
        if (c == '\r') { if (len >= min_dig) break; continue; }
        if (c == '\b') { if (len > 0) { len--; printf("\b \b"); } continue; }
        if (c >= '0' && c <= '9' && len < max_dig) { buf[len++] = (char)c; putchar(c); }
    }
    buf[len] = '\0'; putchar('\n');
    return atol(buf);
}

static int leer_sn(void) {
    for (;;) {
        int c = _getch();
        if (c == 0 || c == 0xE0) { _getch(); continue; }
        if (c == 's' || c == 'S') { printf("S\n"); return 1; }
        if (c == 'n' || c == 'N') { printf("N\n"); return 0; }
    }
}

static int cedula_repetida(long cedula, const long cedulas[], int n) {
    int i;
    for (i = 0; i < n; i++)
        if (cedulas[i] == cedula) return 1;
    return 0;
}

static void mostrar_resultados(int pedro, int maria, int juan, int nulo) {
    int maxv = pedro;
    if (maria > maxv) maxv = maria;
    if (juan > maxv)  maxv = juan;

    printf("--------------------------------------------------------\n");
    printf("            RESULTADOS DE LAS ELECCIONES                \n");
    printf("--------------------------------------------------------\n");
    printf("- Votos para Pedro: %d\n", pedro);
    printf("- Votos para Maria: %d\n", maria);
    printf("- Votos para Juan:  %d\n", juan);
    printf("- Votos nulos:      %d\n", nulo);
    printf("--------------------------------------------------------\n");

    if (maxv == 0) {
        printf("- No hubo votos validos (todos fueron nulos).\n");
    } else if (pedro == maxv && maria == maxv && juan == maxv) {
        printf("- Triple empate entre Pedro, Maria y Juan (%d votos).\n", maxv);
    } else if (pedro == maxv && maria == maxv) {
        printf("- Empate entre Pedro y Maria (%d votos).\n", maxv);
    } else if (pedro == maxv && juan == maxv) {
        printf("- Empate entre Pedro y Juan (%d votos).\n", maxv);
    } else if (maria == maxv && juan == maxv) {
        printf("- Empate entre Maria y Juan (%d votos).\n", maxv);
    } else if (pedro == maxv) {
        printf("- Ganador: Pedro (%d votos).\n", pedro);
    } else if (maria == maxv) {
        printf("- Ganador: Maria (%d votos).\n", maria);
    } else {
        printf("- Ganador: Juan (%d votos).\n", juan);
    }
    printf("--------------------------------------------------------\n");
}

int main(void) {
    long cedula, cedulas[MAX_VOTANTES];
    int voto, pedro = 0, maria = 0, juan = 0, nulo = 0, num_votantes = 0, continuar;

    Iniciar();

    do {
        system("cls");
        printf("--------------------------------------------------------\n");
        printf("          SISTEMA DE VOTACION MUNICIPAL                 \n");
        printf("--------------------------------------------------------\n");

        for (;;) {
            printf("Ingrese su cedula (100000 a 39999999): ");
            cedula = leer_digitos_pos(MAX_CED_MIN, MAX_CED_MAX);
            if (cedula < 100000L || cedula >= 40000000L) {
                printf("  Error: Cedula fuera de rango (debe ser entre 100000 y 39999999).\n");
                continue;
            }
            if (cedula_repetida(cedula, cedulas, num_votantes)) {
                printf("  Error: La cedula %ld ya voto.\n", cedula);
                continue;
            }
            break;
        }
        cedulas[num_votantes++] = cedula;

        printf("\nPOR QUE CANDIDATO VOTA?\n");
        printf("  1. Pedro\n  2. Maria\n  3. Juan\n  Otro digito (0, 4..9) = Voto Nulo\n");
        printf("Ingrese su voto (1 digito): ");
        voto = (int)leer_digitos_pos(1, 1);

        switch (voto) {
        case 1: pedro++; printf(">> Voto registrado para Pedro.\n"); break;
        case 2: maria++; printf(">> Voto registrado para Maria.\n"); break;
        case 3: juan++;  printf(">> Voto registrado para Juan.\n");  break;
        default: nulo++; printf(">> Voto NULO registrado.\n");       break;
        }

        if (num_votantes >= MAX_VOTANTES) {
            printf("\nLimite maximo de %d votantes alcanzado.\n", MAX_VOTANTES);
            continuar = 0;
        } else {
            printf("\nDesea registrar otro votante? (S/N): ");
            continuar = leer_sn();
        }
    } while (continuar);

    system("cls");
    mostrar_resultados(pedro, maria, juan, nulo);
    printf("\nPresione cualquier tecla para salir...");
    _getch();

    Finalizar();
    return 0;
}
