/* ============================================================================
 * PLANTILLA UNIFICADA: BLOQUEO WIN32 + VALIDACIONES TECLA POR TECLA CON PUNTEROS
 * Compilar: gcc -std=c11 -Wall -Wextra PLANTILLA_VALIDACIONES.c -o PLANTILLA_VALIDACIONES.exe
 * Compatible con: Dev-C++ (TDM-GCC), VS Code (MinGW/w64devkit) y g++ (-std=c++17).
 * Sin estructuras propias: todo el motor usa punteros (char *, const char *, HANDLE *).
 * ============================================================================ */
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <conio.h>

/* ==================== 1. BLOQUEO DE TECLADO Y POLITICAS ===================== */
#define PERMITIR_ALTGR 1
#define DOWN(vk)       ((GetAsyncKeyState(vk) & 0x8000) != 0)
#define POL            "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\"

/* Variables de estado del bloqueo:
 *   - g_pasada[256]: NO es una cola de teclas escritas (nunca se llena); es una tabla
 *     de 256 interruptores (1 por cada codigo de tecla virtual VK_* de Windows, 0..255).
 *     Recuerda si el KEYDOWN de esa tecla paso a Windows para dejar pasar su KEYUP.
 *   - g_mod: mascara de bits con el estado fisico real de los 5 modificadores bloqueados
 *     (0x01=LWin, 0x02=RWin, 0x04=LCtrl, 0x08=RCtrl, 0x10=LAlt).
 *   - g_ralt / g_ag_c / g_ag_m / g_ag_uso: controlan los 2 eventos de AltGr en espanol. */
static HHOOK  g_hook;
static HANDLE g_th, g_listo, g_guardia, g_evStop;
static DWORD  g_hilo;
static BOOL   g_pasada[256], g_ralt, g_ag_c, g_ag_m, g_ag_uso;
static BYTE   g_mod;

static const BOOL  POL_HKLM[] = { 0, 0, 0, 0, 0, 1, 1, 1, 1, 1 };
static const char *POL_RUTA[] = {
    POL "System", POL "System", POL "System", POL "Explorer", POL "Explorer",
    POL "System", POL "System", POL "System",
    "SOFTWARE\\Policies\\Microsoft\\Windows\\System",
    "SOFTWARE\\Microsoft\\Windows Embedded\\EmbeddedLogon"
};
static const char *POL_NOM[]  = {
    "DisableLockWorkstation", "DisableTaskMgr", "DisableChangePassword", "NoLogoff", "NoClose",
    "DisableLockWorkstation", "HideFastUserSwitching", "shutdownwithoutlogon",
    "DontDisplayNetworkSelectionUI", "BrandingNeutral"
};
static const DWORD POL_VAL[]  = { 1, 1, 1, 1, 1, 1, 1, 0, 1, 8 };

/* Genera un nombre unico por PID para los eventos Win32 que comunican al proceso guardia. */
static char *EvNom(char *b, const char *t, DWORD p) { sprintf(b, "Bloq_%s_%lu", t, (unsigned long)p); return b; }

/* Cierra un HANDLE y lo deja en NULL por referencia (HANDLE *) para evitar doble cierre. */
static void CerrarH(HANDLE *h) { if (*h) { CloseHandle(*h); *h = NULL; } }

/* Consulta el token de seguridad de Windows para saber si ya corre como Administrador. */
static BOOL EsAdmin(void) {
    HANDLE t = NULL; TOKEN_ELEVATION e; DWORD n = 0;
    BOOL r = OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &t)
          && GetTokenInformation(t, TokenElevation, &e, sizeof e, &n) && e.TokenIsElevated;
    CerrarH(&t);
    return r;
}

/* Relanza este mismo .exe oculto con permisos de Administrador ("runas") y devuelve
 * el handle del nuevo proceso en *proc (puntero de salida) para poder vigilarlo. */
static BOOL Elevar(const char *args, HANDLE *proc) {
    char exe[MAX_PATH]; SHELLEXECUTEINFOA s;
    memset(&s, 0, sizeof s); GetModuleFileNameA(NULL, exe, MAX_PATH);
    s.cbSize = sizeof s; s.fMask = SEE_MASK_NOCLOSEPROCESS;
    s.lpVerb = "runas"; s.lpFile = exe; s.lpParameters = args; s.nShow = SW_HIDE;
    if (!ShellExecuteExA(&s) || !s.hProcess) { printf("Se requiere administrador (UAC cancelado).\nPulsa Enter.\n"); getchar(); return FALSE; }
    if (proc) *proc = s.hProcess; else { WaitForSingleObject(s.hProcess, INFINITE); CloseHandle(s.hProcess); }
    return TRUE;
}

/* Activa (on=TRUE) o borra (on=FALSE) un valor en el Registro; usa const void *d para aceptar DWORD o texto. */
static void RegVal(HKEY r, const char *k, const char *n, DWORD t, const void *d, DWORD s, BOOL on) {
    if (on) RegSetKeyValueA(r, k, n, t, d, s); else RegDeleteKeyValueA(r, k, n);
}

/* Recorre las tablas de politicas con 4 punteros sincronizados (sin usar indices). */
static void Politicas(BOOL on, BOOL soloUsr) {
    char exe[MAX_PATH], cmd[MAX_PATH + 16];
    const BOOL *hk = POL_HKLM; const char * const *ru = POL_RUTA;
    const char * const *nm = POL_NOM; const DWORD *vl = POL_VAL;
    const DWORD *fin = POL_VAL + (sizeof POL_VAL / sizeof *POL_VAL);
    if (!soloUsr) {
        GetModuleFileNameA(NULL, exe, MAX_PATH); sprintf(cmd, "\"%s\" limpiar", exe);
        RegVal(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\RunOnce",
               "BloqueoAtajos", REG_SZ, cmd, (DWORD)strlen(cmd) + 1, on);
    }
    for (; vl < fin; hk++, ru++, nm++, vl++)
        if (!(soloUsr && *hk))
            RegVal(*hk ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER, *ru, *nm, REG_DWORD, vl, sizeof(DWORD), on);
}

/* Proceso auxiliar oculto con permisos de Admin: mantiene activas las politicas cada 5 s
 * y, apenas el programa principal se cierra (incluso a la fuerza), limpia todo el Registro. */
static void Guardia(const char *arg) {
    char n[64]; DWORD pid = strtoul(arg, NULL, 10);
    HANDLE h[2], ok = OpenEventA(EVENT_MODIFY_STATE, FALSE, EvNom(n, "ok", pid));
    h[0] = OpenProcess(SYNCHRONIZE, FALSE, pid);
    h[1] = OpenEventA(SYNCHRONIZE, FALSE, EvNom(n, "stop", pid));
    Politicas(TRUE, FALSE);
    if (ok) { SetEvent(ok); CloseHandle(ok); }
    while (h[0] && h[1] && WaitForMultipleObjects(2, h, FALSE, 5000) == WAIT_TIMEOUT)
        Politicas(TRUE, FALSE);
    CerrarH(&h[0]); CerrarH(&h[1]);
    Politicas(FALSE, FALSE);
}

/* Limpia politicas y avisa al proceso Guardia usando intercambio atomico de punteros
 * (InterlockedExchangePointer) para que sea seguro si dos hilos cierran al mismo tiempo. */
static void Restaurar(void) {
    HANDLE g = (HANDLE)InterlockedExchangePointer((PVOID volatile *)&g_guardia, NULL);
    HANDLE s = (HANDLE)InterlockedExchangePointer((PVOID volatile *)&g_evStop, NULL);
    Politicas(FALSE, g != NULL);
    if (s) { if (g) SetEvent(s); CloseHandle(s); }
    if (g) { WaitForSingleObject(g, 5000); CloseHandle(g); }
}

static BOOL Permitida(DWORD v, BOOL con_altgr) {
    if ((v >= '0' && v <= '9') || (v >= 'A' && v <= 'Z') || (v >= VK_OEM_1 && v <= VK_OEM_8) || v == VK_OEM_102)
        return TRUE;
    if (con_altgr) return FALSE; /* Con AltGr solo pasan simbolos (bloquea AltGr+Enter/Flechas) */
    return v == VK_RETURN || v == VK_BACK || v == VK_SPACE || v == VK_DELETE || v == VK_CAPITAL
        || (v >= VK_LEFT && v <= VK_DOWN) || (v >= VK_NUMPAD0 && v <= VK_DIVIDE);
}

/* Hook global de bajo nivel:
 *   - Bloquea directo (return 1) Win, Ctrl fisico y Alt izq. para que explorer.exe
 *     jamas vea Win pulsado (corrige Win+L+A -> Win+A y colapso al pulsar las 4 teclas).
 *   - Lleva su propio estado fisico 'g_mod' porque Win+L limpia GetAsyncKeyState en Windows.
 *   - No inyecta keybd_event(0xE8), evitando tormentas reentrantes en la cola del hook. */
static LRESULT CALLBACK Hook(int c, WPARAM w, LPARAM l) {
    KBDLLHOOKSTRUCT *k = (KBDLLHOOKSTRUCT *)l;
    DWORD vk; BOOL abajo, ext, ag_ctrl, *pp, pasa; BYTE bit = 0;
    (void)w;
    if (c != HC_ACTION || (k->flags & LLKHF_INJECTED)) return CallNextHookEx(g_hook, c, w, l);
    vk = k->vkCode & 0xFF;
    if (vk == 0xFF) return 1;
    abajo   = !(k->flags & LLKHF_UP);
    ext     = (k->flags & LLKHF_EXTENDED) != 0;
    ag_ctrl = ((vk == VK_LCONTROL || vk == VK_CONTROL) && k->scanCode == 0x21D);
    pp      = g_pasada + vk;

    if      (vk == VK_LWIN)                                            bit = 0x01;
    else if (vk == VK_RWIN)                                            bit = 0x02;
    else if ((vk == VK_LCONTROL || vk == VK_CONTROL) && !ag_ctrl && !ext) bit = 0x04;
    else if (vk == VK_RCONTROL || (vk == VK_CONTROL && ext))           bit = 0x08;
    else if (vk == VK_LMENU    || (vk == VK_MENU && !ext))             bit = 0x10;
    if (bit) {
        if (abajo) { g_mod |= bit; return 1; }
        g_mod &= (BYTE)~bit;
        if (bit == 0x04 && g_ag_m) return 1; /* No soltar LCtrl en Windows mientras AltGr siga abajo */
        if (bit == 0x04 && g_ag_c) { g_ag_c = FALSE; return CallNextHookEx(g_hook, c, w, l); }
        return DOWN((int)vk) ? CallNextHookEx(g_hook, c, w, l) : 1;
    }

    if (ag_ctrl) {
        if (!abajo) {
            if (g_ag_c) { g_ag_c = FALSE; return CallNextHookEx(g_hook, c, w, l); }
            return (!g_ag_m && DOWN(VK_LCONTROL)) ? CallNextHookEx(g_hook, c, w, l) : 1;
        }
        if (PERMITIR_ALTGR && !g_mod) { g_ag_c = TRUE; return CallNextHookEx(g_hook, c, w, l); }
        return 1;
    }
    if (vk == VK_RMENU || (vk == VK_MENU && ext)) {
        g_ralt = abajo;
        if (!abajo) {
            if (g_ag_m) {
                g_ag_m = FALSE;
                if (!g_ag_uso) { keybd_event(0xE8, 0, 0, 0); keybd_event(0xE8, 0, KEYEVENTF_KEYUP, 0); }
                return CallNextHookEx(g_hook, c, w, l);
            }
            return DOWN(VK_RMENU) ? CallNextHookEx(g_hook, c, w, l) : 1;
        }
        if (PERMITIR_ALTGR && !g_mod) { g_ag_m = TRUE; g_ag_uso = FALSE; return CallNextHookEx(g_hook, c, w, l); }
        return 1;
    }

    if (vk == VK_SHIFT || vk == VK_LSHIFT || vk == VK_RSHIFT) {
        if (!abajo) {
            pasa = *pp; *pp = FALSE;
            return (pasa || DOWN((int)vk)) ? CallNextHookEx(g_hook, c, w, l) : 1;
        }
        if (g_mod) return 1;
        *pp = TRUE;
        return CallNextHookEx(g_hook, c, w, l);
    }

    if (!abajo) { pasa = *pp; *pp = FALSE; return pasa ? CallNextHookEx(g_hook, c, w, l) : 1; }
    if (g_mod || (g_ralt && (!PERMITIR_ALTGR || !g_ag_m)) || !Permitida(vk, g_ralt)) return 1;
    if (g_ag_m) g_ag_uso = TRUE;
    *pp = TRUE;
    return CallNextHookEx(g_hook, c, w, l);
}

/* El hilo del hook NO escribe en el Registro para responder siempre en microsegundos
 * y evitar que Windows desactive el hook por timeout (300 ms) al pulsar muchas teclas. */
static VOID CALLBACK Tick(HWND h, UINT m, UINT_PTR i, DWORD t) {
    (void)h; (void)m; (void)i; (void)t;
    if (!g_mod && !g_ralt && !g_ag_c && !g_ag_m) {
        HHOOK x = SetWindowsHookExA(WH_KEYBOARD_LL, Hook, GetModuleHandle(NULL), 0);
        if (x) { UnhookWindowsHookEx(g_hook); g_hook = x; }
    }
}

/* Ignora Ctrl+C / Ctrl+Break, pero si cierran la ventana con la X ejecuta Restaurar(). */
static BOOL WINAPI Cierre(DWORD e) { if (e == CTRL_C_EVENT || e == CTRL_BREAK_EVENT) return TRUE; Restaurar(); return FALSE; }

/* Hilo exclusivo de maxima prioridad para el Hook: necesita su propio bucle GetMessage()
 * para que el bloqueo nunca se congele mientras main() espera teclas en _getch(). */
static DWORD WINAPI Hilo(LPVOID p) {
    MSG m; (void)p; g_hilo = GetCurrentThreadId();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    SetTimer(NULL, 0, 20000, Tick);
    Politicas(TRUE, g_guardia != NULL);
    g_hook = SetWindowsHookExA(WH_KEYBOARD_LL, Hook, GetModuleHandle(NULL), 0);
    SetEvent(g_listo);
    while (g_hook && GetMessage(&m, NULL, 0, 0) > 0) DispatchMessage(&m);
    if (g_hook) { UnhookWindowsHookEx(g_hook); g_hook = NULL; }
    Restaurar(); return 0;
}

static BOOL LanzarGuardia(void) {
    char n[64], args[48]; DWORD pid = GetCurrentProcessId(); BOOL ok;
    HANDLE h[2], evOk = CreateEventA(NULL, TRUE, FALSE, EvNom(n, "ok", pid));
    g_evStop = CreateEventA(NULL, TRUE, FALSE, EvNom(n, "stop", pid));
    sprintf(args, "guardia %lu", (unsigned long)pid);
    if (!Elevar(args, &g_guardia)) { CloseHandle(evOk); return FALSE; }
    h[0] = evOk; h[1] = g_guardia;
    ok = (WaitForMultipleObjects(2, h, FALSE, 120000) == WAIT_OBJECT_0);
    CloseHandle(evOk);
    if (!ok) { printf("La ayuda de administrador no confirmo a tiempo.\nPulsa Enter.\n"); getchar(); }
    return ok;
}

void Finalizar(void) {
    if (!g_th) return;
    PostThreadMessage(g_hilo, WM_QUIT, 0, 0);
    WaitForSingleObject(g_th, 8000);
    CerrarH(&g_th);
}

void Iniciar(void) {
    DWORD modo; HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    if (__argc > 1 && !strcmp(__argv[1], "guardia")) { Guardia(__argc > 2 ? __argv[2] : ""); ExitProcess(0); }
    if (__argc > 1 && !strcmp(__argv[1], "limpiar")) { if (EsAdmin()) Politicas(FALSE, FALSE); else Elevar("limpiar", NULL); ExitProcess(0); }
    if (g_th) return;
    if (!EsAdmin() && !LanzarGuardia()) { Restaurar(); printf("Error al instalar el bloqueo.\n"); getchar(); ExitProcess(1); }
    SetConsoleCtrlHandler(Cierre, TRUE);
    if (GetConsoleMode(in, &modo)) SetConsoleMode(in, (modo | ENABLE_EXTENDED_FLAGS) & ~ENABLE_QUICK_EDIT_MODE);
    FlushConsoleInputBuffer(in); /* Limpia teclas pulsadas antes de iniciar */
    g_mod = 0; g_ralt = g_ag_c = g_ag_m = g_ag_uso = FALSE; memset(g_pasada, 0, sizeof g_pasada);
    g_listo = CreateEvent(NULL, FALSE, FALSE, NULL);
    g_th = CreateThread(NULL, 0, Hilo, NULL, 0, NULL);
    WaitForSingleObject(g_listo, 5000); CerrarH(&g_listo);
    if (!g_hook) { CerrarH(&g_th); Restaurar(); printf("Error al bloquear.\n"); getchar(); ExitProcess(1); }
    atexit(Finalizar);
}

/* ==================== 2. VALIDACIONES TECLA POR TECLA (CON PUNTEROS) ======== */
#define LIM_MAX  64
#define TAM_BUF  (LIM_MAX + 4)

/* El orden importa: (modo % 3) codifica el signo -> 0=positivo, 1=negativo fijo, 2=con signo */
enum { M_ENT_POS, M_ENT_NEG, M_ENT, M_DEC_POS, M_DEC_NEG, M_DEC, M_LETRAS, M_TEXTO, M_CUALQ };

/* Lee 1 tecla sin eco. Si es prefijo extendido (0 o 0xE0 como flechas/Supr) y
 * hay segundo byte en cola (_kbhit), lo descarta y devuelve 0 sin bloquearse. */
static int leer_tecla(void) {
    int c = _getch();
    if ((c == 0 || c == 0xE0) && _kbhit()) { _getch(); return 0; }
    return c;
}

/* Busca 'c' en 's' ignorando mayusculas/minusculas y devuelve un PUNTERO al
 * caracter canonico dentro de 's' (o NULL si no pertenece a la lista). */
static const char *en_lista(const char *s, int c) {
    for (; s && *s; s++)
        if (toupper((unsigned char)*s) == toupper((unsigned char)c)) return s;
    return NULL;
}

/* Motor central tecla por tecla basado en puntero cursor (char *p):
 *   - 'buf' es el inicio del arreglo; 'p' apunta a la siguiente celda libre.
 *   - 'ini' marca el limite izquierdo de Backspace (protege el '-' fijo).
 *   - Reglas numericas blindadas:
 *       * Impide escribir '.' sin digito previo (obliga "0.5", no ".5" ni "-.5").
 *       * Impide confirmar con Enter si termina en '.' ("5.") o si en modo
 *         negativo fijo el valor es cero ("-0" o "-0.00"). */
static void leer_tec(char *buf, int modo, int min, int max) {
    char *p = buf, *ini;
    int cuenta = 0, hay_pto = 0, es_num = (modo <= M_DEC);
    int con_pto = (modo >= M_DEC_POS && modo <= M_DEC), signo = es_num ? (modo % 3) : 0, fijo = (signo == 1);

    if (max > LIM_MAX) max = LIM_MAX; else if (max < 1) max = 1;
    if (min < 1) min = 1; else if (min > max) min = max;
    if (fijo) { *p++ = '-'; putchar('-'); }
    ini = p;

    for (;;) {
        int c = leer_tecla();
        unsigned char uc = (unsigned char)c;
        if (!c) continue;
        if (c == '\r') {
            char *t = p; int eff = cuenta;
            if (es_num && p > ini && *(p - 1) == '.') continue; /* No permite terminar en '.' */
            if (fijo) { /* En negativo fijo exige al menos un digito distinto de '0' */
                const char *q = ini; int no_cero = 0;
                for (; q < p; q++) if (*q >= '1' && *q <= '9') { no_cero = 1; break; }
                if (!no_cero) continue;
            }
            if (modo >= M_TEXTO) while (t > buf && *(t - 1) == ' ') { t--; eff--; }
            if (eff >= min) { p = t; break; }
            continue;
        }
        if (c == '\b') {
            if (p > ini) {
                --p;
                if (es_num && *p == '.') hay_pto = 0;
                else if (!es_num || *p != '-') cuenta--;
                printf("\b \b");
            }
            continue;
        }
        if (es_num) {
            if (isdigit(uc)) {
                if (cuenta >= max || (modo == M_ENT_NEG && p == ini && c == '0')) continue;
                cuenta++;
            } else if ((c == '.' || c == ',') && con_pto && !hay_pto && cuenta > 0 && *(p - 1) != '-' && cuenta < max) {
                c = '.'; hay_pto = 1;
            } else if (!(c == '-' && signo == 2 && p == buf)) continue;
        } else {
            int ok = (modo == M_LETRAS) ? isalpha(uc)
                   : (modo == M_TEXTO)  ? (isalpha(uc) || (c == ' ' && p > buf && *(p - 1) != ' '))
                   : (isprint(uc) && !(c == ' ' && p == buf));
            if (!ok || cuenta >= max) continue;
            cuenta++;
        }
        *p++ = (char)c; putchar(c);
    }
    *p = '\0'; putchar('\n');
}

/* Funcion unificada de lectura numerica con rango:
 *   - Si es_dec == 0 muestra limites enteros exactos (%ld) sin notacion cientifica.
 *   - Si es_dec == 1 muestra hasta 10 cifras significativas limpias (%.10g).
 *   - Verifica fin de cadena con puntero 'fin' y desbordamiento con 'errno'. */
static double leer_num(const char *prompt, double min, double max, int max_dig, int es_dec) {
    char b[TAM_BUF], *fin = NULL;
    int modo = (es_dec ? M_DEC_POS : M_ENT_POS) + ((min < 0.0 && max < 0.0) ? 1 : (min < 0.0 ? 2 : 0));
    for (;;) {
        double v;
        if (es_dec) printf("%s [%.10g a %.10g]: ", prompt, min, max);
        else        printf("%s [%ld a %ld]: ", prompt, (long)min, (long)max);
        leer_tec(b, modo, 1, max_dig);
        errno = 0;
        v = es_dec ? strtod(b, &fin) : (double)strtol(b, &fin, 10);
        if (errno == 0 && fin != b && *fin == '\0' && v >= min && v <= max) return v;
        if (es_dec) printf("  Fuera de rango (%.10g a %.10g).\n", min, max);
        else        printf("  Fuera de rango (%ld a %ld).\n", (long)min, (long)max);
    }
}

static double leer_num_libre(int modo, int max) {
    char b[TAM_BUF]; leer_tec(b, modo, 1, max);
    return (modo >= M_DEC_POS) ? strtod(b, NULL) : (double)strtol(b, NULL, 10);
}

/* --- Sub-bloque A: Numeros (en '-' y '.' NO cuentan como digito) ---
 * Las macros (#define) son atajos que el preprocesador reemplaza antes de compilar
 * para evitar escribir funciones repetidas; los parentesis protegen expresiones. */
#define MAX_ENT_POS 6
#define MAX_ENT_NEG 6
#define MAX_ENT     6
#define MAX_DEC_POS 6
#define MAX_DEC_NEG 6
#define MAX_DEC     6

#define leer_ent_pos(max)             ((long)leer_num_libre(M_ENT_POS, (max)))
#define leer_ent_neg(max)             ((long)leer_num_libre(M_ENT_NEG, (max)))
#define leer_ent_sig(max)             ((long)leer_num_libre(M_ENT,     (max)))
#define leer_dec_pos(max)             leer_num_libre(M_DEC_POS, (max))
#define leer_dec_neg(max)             leer_num_libre(M_DEC_NEG, (max))
#define leer_dec_sig(max)             leer_num_libre(M_DEC,     (max))
#define leer_entero(pr, mn, mx, dig)  ((long)leer_num((pr), (double)(mn), (double)(mx), (dig), 0))
#define leer_decimal(pr, mn, mx, dig) leer_num((pr), (mn), (mx), (dig), 1)
#define leer_op_num(min, max)         leer_opcion_num((min), (max))

int leer_opcion_num(char min, char max) {
    for (;;) { int c = leer_tecla(); if (c >= min && c <= max) { printf("%c\n", c); return c - '0'; } }
}

/* --- Sub-bloque B: Cadenas y caracteres --- */
#define MAX_LETRAS 15
#define MAX_TEXTO  30
#define MAX_CUALQ  30

#define leer_letras(dest, max)        leer_tec((dest), M_LETRAS, 1, (max))
#define leer_texto(dest, max)         leer_tec((dest), M_TEXTO,  1, (max))

void leer_cadena(const char *prompt, char *dest, int min, int max, int modo) {
    printf("%s [%d a %d caracteres]: ", prompt, min, max);
    leer_tec(dest, modo, min, max);
}

/* Si 'permitidos' tiene lista (ej: "SN") y el usuario escribe 's', en_lista()
 * devuelve el puntero al 'S' de "SN", normalizando mayusculas automaticamente. */
char leer_caracter(const char *prompt, const char *permitidos) {
    int c = 0; const char *p, *m;
    printf("%s [", prompt);
    if (permitidos && *permitidos) for (p = permitidos; *p; p++) printf("%s%c", p == permitidos ? "" : "/", *p);
    else printf("1 caracter");
    printf("]: ");
    for (;;) {
        int k = leer_tecla();
        if (k == '\r' && c) { putchar('\n'); return (char)c; }
        if (k == '\b' && c) { c = 0; printf("\b \b"); continue; }
        if (!c && isprint((unsigned char)k)) {
            if (permitidos && *permitidos) { m = en_lista(permitidos, k); if (!m) continue; k = (unsigned char)*m; }
            c = k; putchar(c);
        }
    }
}

char leer_opcion_letra(const char *val) {
    for (;;) { const char *m = en_lista(val, leer_tecla()); if (m) { printf("%c\n", *m); return *m; } }
}

int desea_repetir(const char *preg) { printf("%s (S/N): ", preg); return leer_opcion_letra("SN") == 'S'; }

/* ==================== 3. PROGRAMA DE PRUEBA ================================= */

int main(void) {
    char cad[TAM_BUF], ch; long ent; double dec; int opc;
    Iniciar();
    do {
        printf("\n=== MENU DE PRUEBAS (Bloqueo activo, validaciones con punteros) ===\n");
        printf("1) Enteros  2) Decimales  3) Cadenas  4) Caracter/Letras  0) Salir\nOpcion: ");
        opc = leer_opcion_num('0', '4');
        if (opc == 1) {
            printf("Entero positivo (max %d dig): ", MAX_ENT_POS); ent = leer_ent_pos(MAX_ENT_POS); printf("  -> %ld\n", ent);
            printf("Entero negativo (max %d dig): ", MAX_ENT_NEG); ent = leer_ent_neg(MAX_ENT_NEG); printf("  -> %ld\n", ent);
            printf("Entero con signo (max %d dig): ", MAX_ENT);    ent = leer_ent_sig(MAX_ENT);     printf("  -> %ld\n", ent);
            ent = leer_entero("Entero con rango", -1000, 1000, MAX_ENT); printf("  -> %ld\n", ent);
        } else if (opc == 2) {
            printf("Decimal positivo (max %d dig): ", MAX_DEC_POS); dec = leer_dec_pos(MAX_DEC_POS); printf("  -> %g\n", dec);
            printf("Decimal negativo (max %d dig): ", MAX_DEC_NEG); dec = leer_dec_neg(MAX_DEC_NEG); printf("  -> %g\n", dec);
            printf("Decimal con signo (max %d dig): ", MAX_DEC);    dec = leer_dec_sig(MAX_DEC);     printf("  -> %g\n", dec);
            dec = leer_decimal("Decimal con rango", -999.99, 999.99, MAX_DEC); printf("  -> %g\n", dec);
        } else if (opc == 3) {
            printf("Solo letras (max %d): ", MAX_LETRAS); leer_letras(cad, MAX_LETRAS); printf("  -> \"%s\"\n", cad);
            leer_cadena("Letras y espacios", cad, 2, MAX_TEXTO, M_TEXTO); printf("  -> \"%s\"\n", cad);
            leer_cadena("Texto libre (@ # $ %% / + -)", cad, 1, MAX_CUALQ, M_CUALQ); printf("  -> \"%s\"\n", cad);
        } else if (opc == 4) {
            ch = leer_caracter("Caracter permitido", "SN"); printf("  -> '%c'\n", ch);
            printf("Elige letra instantanea (A/B/V): "); ch = leer_opcion_letra("ABV"); printf("  -> '%c'\n", ch);
        }
    } while (opc != 0 && desea_repetir("Volver al menu?"));
    Finalizar();
    return 0;
}
