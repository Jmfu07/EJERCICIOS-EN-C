/* PLANTILLA UNIFICADA: BLOQUEO MULTI-WINDOWS (1 SOLA CONSOLA) + VALIDACIONES
 * - Una sola ventana/pestana de CMD (el guardia corre oculto en segundo plano).
 * - Multi-Windows (7/8/8.1/10/11 Home/Pro/Enterprise, 32 y 64 bits) + Xbox (Win+G).
 * - No dana Win+R ni Win+E: al cerrar (normal, con X o forzado) todo se restaura.
 * - Simplificado con arreglos paralelos; validaciones sin struct, enum ni punteros. */
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <conio.h>

/* Configuracion: '-' y '.' / ',' NO descuentan digitos (6 -> permite -999999.9) */
#define PERMITIR_ALTGR 1
#define MAX_ENT_POS 6
#define MAX_ENT_NEG 6
#define MAX_ENT     6
#define MAX_DEC_POS 6
#define MAX_DEC_NEG 6
#define MAX_DEC     6
#define MAX_LETRAS  15
#define MAX_TEXTO   30
#define MAX_CUALQ   30
#define LIM_MAX     64
#define TAM_BUF     (LIM_MAX + 4)
#define ES_LETRA(c) (((c) >= 'a' && (c) <= 'z') || ((c) >= 'A' && (c) <= 'Z'))
#define DOWN(vk)    ((GetAsyncKeyState(vk) & 0x8000) != 0)
#define POL         "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\"

/* Modos 0..8 (modo % 3: 0=positivo, 1=negativo fijo '-', 2=signo '-' opcional) */
#define M_ENT_POS 0
#define M_ENT_NEG 1
#define M_ENT     2
#define M_DEC_POS 3
#define M_DEC_NEG 4
#define M_DEC     5
#define M_LETRAS  6
#define M_TEXTO   7
#define M_CUALQ   8

/* ==================== 1. BLOQUEO DE TECLADO Y POLITICAS ==================== */
#define NUM_POL 14
static HHOOK  g_hook;
static HANDLE g_th, g_listo, g_ev[2]; /* g_ev: [0]=proceso guardia oculto, [1]=evento stop */
static DWORD  g_hilo, g_orig[NUM_POL];
static volatile LONG g_activo;
static BOOL   g_otroUsr;
static BYTE   g_tecla[256], g_est[NUM_POL]; /* g_tecla: bit0=pasada, bit1=Win/Alt retenida */

/* Arreglos de politicas (sin struct): 0xFF=valor, 0x100=HKLM, 0x200=solo si existe, 0x400=def 1 */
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

static BOOL UsaHeadless(void) {
    HKEY h = NULL; char b[16] = ""; DWORD t = 0, s = sizeof b;
    if (!RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &h))
        { RegQueryValueExA(h, "CurrentBuild", NULL, &t, (LPBYTE)b, &s); RegCloseKey(h); }
    return atoi(b) >= 17763;
}

/* Ejecuta proceso oculto (1 sola pestana CMD incluso en Win11 con Windows Terminal):
 * - Ya admin (verbo=NULL): CreateProcess con CREATE_NO_WINDOW.
 * - UAC (verbo="runas"): conhost.exe --headless (GUI, evita 2da pestana en Win10/11) o SW_HIDE en Win7/8. */
static HANDLE EjecutarOculto(const char verbo[], const char arch[], const char par[]) {
    char cmd[MAX_PATH + 80];
    if (!verbo) {
        STARTUPINFOA si; PROCESS_INFORMATION pi;
        memset(&si, 0, sizeof si); si.cb = sizeof si; sprintf(cmd, "\"%s\" %s", arch, par);
        if (!CreateProcessA(NULL, cmd, NULL, NULL, 0, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) return NULL;
        CloseHandle(pi.hThread); return pi.hProcess;
    } else {
        SHELLEXECUTEINFOA s; BOOL hl = UsaHeadless();
        memset(&s, 0, sizeof s); s.cbSize = sizeof s; s.fMask = SEE_MASK_NOCLOSEPROCESS; s.lpVerb = verbo; s.nShow = SW_HIDE;
        if (hl) { sprintf(cmd, "--headless \"%s\" %s", arch, par); s.lpFile = "conhost.exe"; s.lpParameters = cmd; }
        else    { s.lpFile = arch; s.lpParameters = par; }
        return ShellExecuteExA(&s) ? s.hProcess : NULL;
    }
}

/* Acceso 32/64 bits al Registro: op 0=leer, 1=crear/escribir, 2=borrar, 3=escribir si existe */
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

/* Respalda valores originales antes de bloquear (on=1) y restaura todo igual al salir (on=0) */
static void Politicas(BOOL on, BOOL ro, BOOL soloUsr) {
    const char rk[] = "Software\\Microsoft\\Windows\\CurrentVersion\\RunOnce"; HKEY h = NULL; int i;
    if (ro && on && !RegCreateKeyExA(HKEY_CURRENT_USER, rk, 0, NULL, 0, KEY_SET_VALUE | KEY_WOW64_64KEY, NULL, &h, NULL)) {
        char exe[MAX_PATH], cmd[MAX_PATH + 16]; GetModuleFileNameA(NULL, exe, MAX_PATH); sprintf(cmd, "\"%s\" limpiar", exe);
        RegSetValueExA(h, "BloqueoAtajos", 0, REG_SZ, (const BYTE *)cmd, (DWORD)strlen(cmd) + 1); RegCloseKey(h);
    } else if (ro && !on) RegOp(HKEY_CURRENT_USER, rk, "BloqueoAtajos", NULL, 2);
    for (i = 0; i < NUM_POL; i++) {
        DWORD c = POL_CFG[i], v = c & 0xFF, u = 1; HKEY r = (c & 0x100) ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER;
        if (soloUsr && (c & 0x100)) continue;
        if (on) {
            if (!g_est[i]) g_est[i] = RegOp(r, POL_RUTA[i], POL_NOM[i], &g_orig[i], 0) ? 2 : 1;
            RegOp(r, POL_RUTA[i], POL_NOM[i], &v, (c & 0x200) ? 3 : 1);
        } else if (g_est[i] == 2) { RegOp(r, POL_RUTA[i], POL_NOM[i], &g_orig[i], 3); g_est[i] = 0; }
        else if (!g_est[i] && (c & 0x400)) RegOp(r, POL_RUTA[i], POL_NOM[i], &u, 3);
        else { RegOp(r, POL_RUTA[i], POL_NOM[i], NULL, 2); g_est[i] = 0; }
    }
    if (!on) SendMessageTimeoutA(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)"Policy", SMTO_ABORTIFHUNG, 300, NULL);
}

/* Proceso guardia invisible: mantiene politicas y restaura todo apenas termina el CMD principal */
static void Guardia(DWORD pid) {
    char n0[32], n1[32]; HANDLE h[2], ok, tk;
    sprintf(n0, "Bloq0_%lu", (unsigned long)pid); sprintf(n1, "Bloq1_%lu", (unsigned long)pid);
    ok = OpenEventA(EVENT_MODIFY_STATE, 0, n0);
    h[0] = OpenProcess(SYNCHRONIZE, 0, pid); h[1] = OpenEventA(SYNCHRONIZE, 0, n1);
    if (h[0] && h[1]) {
        Politicas(1, 1, 0);
        tk = EjecutarOculto(NULL, "taskkill.exe", "/f /im GameBar.exe /im GameBarFTServer.exe");
        if (tk) { WaitForSingleObject(tk, 1500); CloseHandle(tk); }
        if (ok) SetEvent(ok);
        while (WaitForMultipleObjects(2, h, 0, 2000) == WAIT_TIMEOUT) Politicas(1, 0, 0);
        Politicas(0, 1, 0);
    }
    if (ok) CloseHandle(ok);
    if (h[0]) CloseHandle(h[0]);
    if (h[1]) CloseHandle(h[1]);
}

static BOOL LanzarGuardia(void) {
    char exe[MAX_PATH], par[48], n0[32], n1[32]; DWORD pid = GetCurrentProcessId(), v = 0;
    HANDLE w[2]; BOOL ok;
    GetModuleFileNameA(NULL, exe, MAX_PATH); sprintf(par, "guardia %lu", (unsigned long)pid);
    sprintf(n0, "Bloq0_%lu", (unsigned long)pid); sprintf(n1, "Bloq1_%lu", (unsigned long)pid);
    w[0] = CreateEventA(NULL, 1, 0, n0); g_ev[1] = CreateEventA(NULL, 1, 0, n1);
    w[1] = g_ev[0] = EjecutarOculto(EsAdmin() ? NULL : "runas", exe, par);
    ok = g_ev[0] && WaitForMultipleObjects(2, w, 0, 120000) == WAIT_OBJECT_0;
    CloseHandle(w[0]);
    if (ok) g_otroUsr = !(RegOp(HKEY_CURRENT_USER, POL "System", "DisableLockWorkstation", &v, 0) && v == 1);
    return ok;
}

static BOOL Permitida(DWORD v) {
    return v == VK_RETURN || v == VK_BACK || v == VK_SPACE || v == VK_DELETE || v == VK_CAPITAL || v == VK_OEM_102
        || (v >= VK_LEFT && v <= VK_DOWN) || (v >= '0' && v <= '9') || (v >= 'A' && v <= 'Z')
        || (v >= VK_NUMPAD0 && v <= VK_DIVIDE) || (v >= VK_OEM_1 && v <= VK_OEM_8);
}

/* Absorbe Win y Alt Izq sin llegar a Windows: bloquea Xbox/Pro sin danar Win+R ni Win+E */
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

void Finalizar(void) {
    HANDLE p, s;
    if (!InterlockedExchange(&g_activo, 0) && !g_ev[0] && !g_ev[1]) return;
    if (g_th) { PostThreadMessage(g_hilo, WM_QUIT, 0, 0); WaitForSingleObject(g_th, 3000); CloseHandle(g_th); g_th = NULL; }
    if (g_otroUsr) { Politicas(0, 1, 1); g_otroUsr = 0; }
    p = (HANDLE)InterlockedExchangePointer((PVOID volatile *)&g_ev[0], NULL);
    s = (HANDLE)InterlockedExchangePointer((PVOID volatile *)&g_ev[1], NULL);
    if (s) { if (p) SetEvent(s); CloseHandle(s); }
    if (p) { WaitForSingleObject(p, 5000); CloseHandle(p); }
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
    if (g_otroUsr) Politicas(1, 1, 1);
    g_hook = SetWindowsHookExA(WH_KEYBOARD_LL, Hook, GetModuleHandle(NULL), 0);
    tm = SetTimer(NULL, 0, 2000, NULL); SetEvent(g_listo);
    while (g_hook && g_activo && GetMessage(&m, NULL, 0, 0) > 0) {
        if (m.message == WM_TIMER && g_activo) {
            if (g_otroUsr) Politicas(1, 0, 1);
            if (++n % 10 == 0) { HHOOK x = SetWindowsHookExA(WH_KEYBOARD_LL, Hook, GetModuleHandle(NULL), 0); if (x) { UnhookWindowsHookEx(g_hook); g_hook = x; } }
        } else DispatchMessage(&m);
    }
    if (tm) KillTimer(NULL, tm);
    if (g_hook) { UnhookWindowsHookEx(g_hook); g_hook = NULL; }
    return 0;
}

void Iniciar(void) {
    DWORD modo; HANDLE in = GetStdHandle(STD_INPUT_HANDLE); char exe[MAX_PATH];
    if (__argc > 1 && !strcmp(__argv[1], "guardia")) { Guardia((DWORD)atol(__argc > 2 ? __argv[2] : "0")); ExitProcess(0); }
    if (__argc > 1 && !strcmp(__argv[1], "limpiar")) {
        if (EsAdmin()) Politicas(0, 1, 0);
        else { GetModuleFileNameA(NULL, exe, MAX_PATH); HANDLE h = EjecutarOculto("runas", exe, "limpiar"); if (h) { WaitForSingleObject(h, 5000); CloseHandle(h); } }
        ExitProcess(0);
    }
    if (g_th) return;
    if (!LanzarGuardia()) { Finalizar(); printf("Se requiere administrador.\nPulsa Enter.\n"); getchar(); ExitProcess(1); }
    InterlockedExchange(&g_activo, 1); SetConsoleCtrlHandler(Cierre, TRUE);
    if (GetConsoleMode(in, &modo)) SetConsoleMode(in, (modo | ENABLE_EXTENDED_FLAGS) & ~ENABLE_QUICK_EDIT_MODE);
    g_listo = CreateEvent(NULL, FALSE, FALSE, NULL);
    g_th = CreateThread(NULL, 0, Hilo, NULL, 0, NULL);
    WaitForSingleObject(g_listo, 5000); CloseHandle(g_listo); g_listo = NULL;
    if (!g_hook) { Finalizar(); printf("Error al bloquear.\n"); getchar(); ExitProcess(1); }
    atexit(Finalizar);
}

/* ==================== 2. VALIDACIONES CARACTER POR CARACTER ==================== */
static int leer_tecla(void) { int c = _getch(); if (c == 0 || c == 0xE0) { _getch(); return 0; } return c; }

static int en_lista(const char s[], int c) {
    int i; for (i = 0; s[i]; i++) if (toupper((unsigned char)s[i]) == toupper((unsigned char)c)) return 1;
    return 0;
}

/* len = indice en buf[]; cuenta = digitos/letras utiles ('-' y '.' no restan cupo) */
static void leer_tec(char buf[], int modo, int min, int max) {
    int len = 0, cuenta = 0, pto = 0, num = (modo <= M_DEC), dec = (modo >= M_DEC_POS && modo <= M_DEC);
    int sig = num ? (modo % 3) : 0, fijo = (sig == 1);
    if (num && !dec && max > 9) max = 9;
    if (max > LIM_MAX) max = LIM_MAX;
    if (max < 1) max = 1;
    if (min < 1) min = 1; else if (min > max) min = max;
    if (fijo) { buf[len++] = '-'; putchar('-'); }
    for (;;) {
        int c = leer_tecla();
        if (!c) continue;
        if (c == '\r') {
            int e = cuenta, t = len;
            if (modo >= M_TEXTO) while (t > 0 && buf[t - 1] == ' ') { t--; e--; }
            if (e >= min) break;
            continue;
        }
        if (c == '\b') {
            if (len > fijo) {
                if (num && buf[--len] == '.') pto = 0;
                else if (!(num && buf[len] == '-')) cuenta--;
                printf("\b \b");
            }
            continue;
        }
        if (num) {
            if (c >= '0' && c <= '9') { if (cuenta >= max) continue; cuenta++; }
            else if ((c == '.' || c == ',') && dec && !pto && cuenta < max) { c = '.'; pto = 1; }
            else if (!(c == '-' && sig == 2 && len == 0)) continue;
        } else if (modo == M_LETRAS) { if (!ES_LETRA(c) || cuenta >= max) continue; cuenta++; }
        else if (modo == M_TEXTO) {
            if (ES_LETRA(c)) { if (cuenta >= max) continue; }
            else if (c == ' ' && len > 0 && buf[len - 1] != ' ' && cuenta < max) { }
            else continue;
            cuenta++;
        } else { if (c < 32 || c > 126 || (c == ' ' && !len) || cuenta >= max) continue; cuenta++; }
        buf[len++] = (char)c; putchar(c);
    }
    if (modo >= M_TEXTO) while (len > 0 && buf[len - 1] == ' ') len--;
    buf[len] = '\0'; putchar('\n');
}

long   leer_ent(int m, int max) { char b[TAM_BUF]; leer_tec(b, m, 1, max); return atol(b); }
double leer_dec(int m, int max) { char b[TAM_BUF]; leer_tec(b, m, 1, max); return atof(b); }
#define leer_ent_pos(max)      leer_ent(M_ENT_POS, (max))
#define leer_ent_neg(max)      leer_ent(M_ENT_NEG, (max))
#define leer_ent_sig(max)      leer_ent(M_ENT,     (max))
#define leer_dec_pos(max)      leer_dec(M_DEC_POS, (max))
#define leer_dec_neg(max)      leer_dec(M_DEC_NEG, (max))
#define leer_dec_sig(max)      leer_dec(M_DEC,     (max))
#define leer_letras(dest, max) leer_tec((dest), M_LETRAS, 1, (max))
#define leer_texto(dest, max)  leer_tec((dest), M_TEXTO,  1, (max))

long leer_entero(const char prompt[], long min, long max, int max_dig) {
    char b[TAM_BUF]; int m = (min < 0 && max < 0) ? M_ENT_NEG : (min < 0 ? M_ENT : M_ENT_POS);
    for (;;) { long v; printf("%s [%ld a %ld]: ", prompt, min, max); leer_tec(b, m, 1, max_dig); v = atol(b); if (v >= min && v <= max) return v; printf("  Fuera de rango.\n"); }
}

double leer_decimal(const char prompt[], double min, double max, int max_dig) {
    char b[TAM_BUF]; int m = (min < 0.0 && max < 0.0) ? M_DEC_NEG : (min < 0.0 ? M_DEC : M_DEC_POS);
    for (;;) { double v; printf("%s [%g a %g]: ", prompt, min, max); leer_tec(b, m, 1, max_dig); v = atof(b); if (v >= min && v <= max) return v; printf("  Fuera de rango.\n"); }
}

void leer_cadena(const char prompt[], char dest[], int min, int max, int modo) {
    printf("%s [%d a %d caracteres]: ", prompt, min, max); leer_tec(dest, modo, min, max);
}

char leer_caracter(const char prompt[], const char perm[]) {
    int c = 0, hay = 0, i; printf("%s [", prompt);
    if (perm[0]) for (i = 0; perm[i]; i++) printf("%s%c", i ? "/" : "", perm[i]); else printf("1 car");
    printf("]: ");
    for (;;) {
        int k = leer_tecla();
        if (k == '\r' && hay) { putchar('\n'); return (char)c; }
        if (k == '\b' && hay) { hay = 0; printf("\b \b"); continue; }
        if (!hay && k >= 32 && k <= 126 && (!perm[0] || en_lista(perm, k))) { c = k; hay = 1; putchar(c); }
    }
}

int  leer_opcion_num(char min, char max) { for (;;) { int c = leer_tecla(); if (c >= min && c <= max) { printf("%c\n", c); return c - '0'; } } }
char leer_opcion_letra(const char v[])   { for (;;) { int c = leer_tecla(); if (c && en_lista(v, c)) { c = toupper((unsigned char)c); printf("%c\n", c); return (char)c; } } }
int  desea_repetir(const char preg[])    { printf("%s (S/N): ", preg); return leer_opcion_letra("SN") == 'S'; }

/* ==================== 3. PROGRAMA PRINCIPAL ==================== */
int main(void) {
    char cad[TAM_BUF], ch; long ent; double dec; int opc;
    Iniciar();
    do {
        printf("\n1)Entero 2)Decimal 3)Cadena 4)Caracter 0)Salir: ");
        opc = leer_opcion_num('0', '4');
        if (opc == 1)      { ent = leer_entero("Entero", -1000, 1000, MAX_ENT); printf("  = %ld\n", ent); }
        else if (opc == 2) { dec = leer_decimal("Decimal", -999.99, 999.99, MAX_DEC); printf("  = %g\n", dec); }
        else if (opc == 3) { leer_cadena("Nombre", cad, 2, MAX_TEXTO, M_TEXTO); printf("  = \"%s\"\n", cad); }
        else if (opc == 4) { ch = leer_caracter("Opcion", "SN"); printf("  = '%c'\n", ch); }
    } while (opc != 0 && desea_repetir("Continuar?"));
    Finalizar();
    return 0;
}
