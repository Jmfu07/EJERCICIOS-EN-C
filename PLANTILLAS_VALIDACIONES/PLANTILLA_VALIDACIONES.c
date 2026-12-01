/* ============================================================================
 * PLANTILLA UNIFICADA: BLOQUEO MULTI-WINDOWS + VALIDACIONES CARACTER A CARACTER
 * - Bloquea Win+L, Win+G (Xbox), Win+R, Win+E, Alt+Tab, Alt+F4, Ctrl+Alt+Supr,
 *   atajos de Windows Home/Pro y F1-F24, restaurando todo al cerrar el programa.
 * - Validaciones con _getch() sin struct, sin enum y sin punteros.
 * Compilar: gcc PLANTILLA_VALIDACIONES.c -o PLANTILLA_VALIDACIONES.exe
 * ============================================================================ */

#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <conio.h>

/* ==================== CONFIGURACION ====================
 * En numeros, '-' y '.' / ',' NO descuentan digitos (ej: 6 permite -999999.9) */
#define PERMITIR_ALTGR 1  /* 1 = deja usar AltGr (@ \ | # { } [ ] ~ en espanol) */

#define MAX_ENT_POS    6  /* entero positivo: hasta 999999 */
#define MAX_ENT_NEG    6  /* entero negativo fijo: hasta -999999 */
#define MAX_ENT        6  /* entero con signo opcional: -999999 a 999999 */
#define MAX_DEC_POS    6  /* decimal positivo (digitos utiles, sin contar '.') */
#define MAX_DEC_NEG    6  /* decimal negativo fijo */
#define MAX_DEC        6  /* decimal con signo opcional */
#define MAX_LETRAS     15 /* solo letras A-Z / a-z (sin espacios) */
#define MAX_TEXTO      30 /* letras con espacios simples (nombres/frases) */
#define MAX_CUALQ      30 /* cualquier caracter imprimible (letras, num, simbolos) */

#define LIM_MAX        64
#define TAM_BUF        (LIM_MAX + 4)
#define ES_LETRA(c)    (((c) >= 'a' && (c) <= 'z') || ((c) >= 'A' && (c) <= 'Z'))
#define DOWN(vk)       ((GetAsyncKeyState(vk) & 0x8000) != 0)
#define POL            "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\"

/* Modos 0..8 ordenados para deducir el signo con (modo % 3):
 *   modo % 3 == 0 -> positivo (sin '-')
 *   modo % 3 == 1 -> negativo fijo (coloca '-' al inicio y no deja borrarlo)
 *   modo % 3 == 2 -> signo '-' opcional solo en la posicion 0 */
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
#define POL_DEL 0xFFFFFFFFu

static HHOOK  g_hook;
static HANDLE g_th, g_listo;
static DWORD  g_hilo, g_orig[NUM_POL];
static volatile LONG g_activo;
static BOOL   g_pasada[256], g_winL, g_winR, g_altL, g_guardado[NUM_POL], g_existia[NUM_POL];

/* Tablas paralelas de politicas (sin struct):
 * - POL_HKLM:   0 = HKEY_CURRENT_USER, 1 = HKEY_LOCAL_MACHINE
 * - POL_EXISTE: 1 = tocar solo si la clave ya existe (claves Xbox en Win10/11; no ensucia Win7/8)
 * - POL_DEF:    valor por defecto si se recupera con "limpiar" tras un apagon (POL_DEL = borrar) */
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

/* Acceso unificado al Registro con KEY_WOW64_64KEY (sirve en 32 y 64 bits):
 * op: 0 = leer DWORD, 1 = crear/escribir, 2 = borrar valor, 3 = escribir solo si la clave existe */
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

/* Aplica (on=TRUE) respaldando antes el valor original, o restaura todo exactamente igual (on=FALSE) */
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

/* Lista blanca de teclas permitidas (bloquea F1-F24, Esc, Tab, ImprPant, multimedia, etc.) */
static BOOL Permitida(DWORD v) {
    return v == VK_RETURN || v == VK_BACK || v == VK_SPACE || v == VK_DELETE || v == VK_CAPITAL || v == VK_OEM_102
        || (v >= VK_LEFT && v <= VK_DOWN) || (v >= '0' && v <= '9') || (v >= 'A' && v <= 'Z')
        || (v >= VK_NUMPAD0 && v <= VK_DIVIDE) || (v >= VK_OEM_1 && v <= VK_OEM_8);
}

/* Gancho de bajo nivel: absorbe VK_LWIN, VK_RWIN y VK_LMENU sin llegar a Windows.
 * Asi bloquea Win+R, Win+E, Win+G (Xbox), Win+X/V/C/W/Z/Tab (Pro) y Alt+Tab/F4 mientras corre,
 * sin desincronizar ni danar Win+R o Win+E cuando el programa se cierra. */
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

/* Desactiva g_activo atomicamente para que Tick() no reescriba politicas al salir,
 * quita el gancho de teclado y restaura el Registro a su estado original */
void Finalizar(void) {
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

void Iniciar(void) {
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

/* ==================== 2. VALIDACIONES CARACTER POR CARACTER ====================
 * Usa _getch() para validar cada pulsacion antes de mostrarla en pantalla.
 * Escrito solo con arreglos e indices (sin struct, sin enum y sin punteros). */

/* Lee una tecla sin eco. Si es tecla especial (flechas, F1-F12, Supr -> 0 o 0xE0),
 * consume el segundo codigo que envia Windows y devuelve 0 para ignorarla. */
static int leer_tecla(void) {
    int c = _getch();
    if (c == 0 || c == 0xE0) { _getch(); return 0; }
    return c;
}

/* Comprueba si el caracter 'c' aparece dentro de la cadena 's' (sin importar mayus/minus) */
static int en_lista(const char s[], int c) {
    int i;
    for (i = 0; s[i] != '\0'; i++)
        if (toupper((unsigned char)s[i]) == toupper((unsigned char)c)) return 1;
    return 0;
}

/* Motor principal de lectura caracter a caracter:
 * - len:    posicion real en buf[] (incluyendo '-' y '.')
 * - cuenta: cantidad de digitos o caracteres utiles (por eso '-' y '.' no quitan digitos)
 * - hay_pto: evita que se escriban dos puntos decimales */
static void leer_tec(char buf[], int modo, int min, int max) {
    int len = 0, cuenta = 0, hay_pto = 0;
    int es_num = (modo <= M_DEC), con_pto = (modo >= M_DEC_POS && modo <= M_DEC);
    int signo = es_num ? (modo % 3) : 0, fijo = (signo == 1);

    if (es_num && !con_pto && max > 9) max = 9; /* maximo 9 digitos para no desbordar long */
    if (max > LIM_MAX) max = LIM_MAX;
    if (max < 1) max = 1;
    if (min < 1) min = 1;
    if (min > max) min = max;
    if (fijo) { buf[len++] = '-'; putchar('-'); } /* en modo negativo fijo escribe '-' de una vez */

    for (;;) {
        int c = leer_tecla();
        if (c == 0) continue;

        /* ENTER: ignora espacios finales y solo acepta si se alcanzo el minimo 'min' */
        if (c == '\r') {
            int eff = cuenta, t = len;
            if (modo >= M_TEXTO) while (t > 0 && buf[t - 1] == ' ') { t--; eff--; }
            if (eff >= min) break;
            continue;
        }

        /* BACKSPACE: borra en consola ("\b \b"), libera el '.' si se borro y protege '-' fijo */
        if (c == '\b') {
            if (len > fijo) {
                len--;
                if (es_num && buf[len] == '.') hay_pto = 0;
                else if (!(es_num && buf[len] == '-')) cuenta--;
                printf("\b \b");
            }
            continue;
        }

        /* Filtro por tipo de dato antes de guardar e imprimir el caracter */
        if (es_num) {
            if (c >= '0' && c <= '9') { if (cuenta >= max) continue; cuenta++; }
            else if ((c == '.' || c == ',') && con_pto && !hay_pto && cuenta < max) { c = '.'; hay_pto = 1; }
            else if (c == '-' && signo == 2 && len == 0) { /* '-' opcional solo al inicio */ }
            else continue;
        } else if (modo == M_LETRAS) {
            if (!ES_LETRA(c) || cuenta >= max) continue;
            cuenta++;
        } else if (modo == M_TEXTO) {
            if (ES_LETRA(c)) { if (cuenta >= max) continue; }
            else if (c == ' ') { if (len == 0 || buf[len - 1] == ' ' || cuenta >= max) continue; }
            else continue;
            cuenta++;
        } else {
            if (c < 32 || c > 126 || (c == ' ' && len == 0) || cuenta >= max) continue;
            cuenta++;
        }
        buf[len++] = (char)c;
        putchar(c);
    }
    if (modo >= M_TEXTO) while (len > 0 && buf[len - 1] == ' ') len--;
    buf[len] = '\0';
    putchar('\n');
}

/* Lecturas rapidas por cantidad maxima de digitos o caracteres */
long   leer_ent(int modo, int max) { char b[TAM_BUF]; leer_tec(b, modo, 1, max); return atol(b); }
double leer_dec(int modo, int max) { char b[TAM_BUF]; leer_tec(b, modo, 1, max); return atof(b); }

#define leer_ent_pos(max)      leer_ent(M_ENT_POS, (max))
#define leer_ent_neg(max)      leer_ent(M_ENT_NEG, (max))
#define leer_ent_sig(max)      leer_ent(M_ENT,     (max))
#define leer_dec_pos(max)      leer_dec(M_DEC_POS, (max))
#define leer_dec_neg(max)      leer_dec(M_DEC_NEG, (max))
#define leer_dec_sig(max)      leer_dec(M_DEC,     (max))
#define leer_letras(dest, max) leer_tec((dest), M_LETRAS, 1, (max))
#define leer_texto(dest, max)  leer_tec((dest), M_TEXTO,  1, (max))

/* Lee un entero validando rango [min, max] y eligiendo el modo de signo automaticamente */
long leer_entero(const char prompt[], long min, long max, int max_dig) {
    char b[TAM_BUF]; int modo = (min < 0 && max < 0) ? M_ENT_NEG : (min < 0 ? M_ENT : M_ENT_POS);
    for (;;) {
        long v; printf("%s [%ld a %ld]: ", prompt, min, max);
        leer_tec(b, modo, 1, max_dig); v = atol(b);
        if (v >= min && v <= max) return v;
        printf("  Fuera de rango (%ld a %ld).\n", min, max);
    }
}

/* Lee un decimal validando rango [min, max] (acepta tanto '.' como ',') */
double leer_decimal(const char prompt[], double min, double max, int max_dig) {
    char b[TAM_BUF]; int modo = (min < 0.0 && max < 0.0) ? M_DEC_NEG : (min < 0.0 ? M_DEC : M_DEC_POS);
    for (;;) {
        double v; printf("%s [%g a %g]: ", prompt, min, max);
        leer_tec(b, modo, 1, max_dig); v = atof(b);
        if (v >= min && v <= max) return v;
        printf("  Fuera de rango (%g a %g).\n", min, max);
    }
}

/* Lee una cadena validando longitud minima y maxima segun el modo (M_LETRAS, M_TEXTO, M_CUALQ) */
void leer_cadena(const char prompt[], char dest[], int min, int max, int modo) {
    printf("%s [%d a %d caracteres]: ", prompt, min, max);
    leer_tec(dest, modo, min, max);
}

/* Lee 1 solo caracter permitido (o cualquiera si permitidos es ""), confirmando con Enter */
char leer_caracter(const char prompt[], const char permitidos[]) {
    int c = 0, hay = 0, i;
    printf("%s [", prompt);
    if (permitidos[0] != '\0') for (i = 0; permitidos[i] != '\0'; i++) printf("%s%c", i == 0 ? "" : "/", permitidos[i]);
    else printf("1 caracter");
    printf("]: ");
    for (;;) {
        int k = leer_tecla();
        if (k == '\r' && hay) { putchar('\n'); return (char)c; }
        if (k == '\b' && hay) { hay = 0; printf("\b \b"); continue; }
        if (!hay && k >= 32 && k <= 126 && (permitidos[0] == '\0' || en_lista(permitidos, k))) { c = k; hay = 1; putchar(c); }
    }
}

/* Opciones de menu instantaneas (responden al tocar la tecla valida, sin pedir Enter) */
int leer_opcion_num(char min, char max) {
    for (;;) { int c = leer_tecla(); if (c >= min && c <= max) { printf("%c\n", c); return c - '0'; } }
}

char leer_opcion_letra(const char validas[]) {
    for (;;) { int c = leer_tecla(); if (c && en_lista(validas, c)) { c = toupper((unsigned char)c); printf("%c\n", c); return (char)c; } }
}

int desea_repetir(const char pregunta[]) {
    printf("%s (S/N): ", pregunta);
    return leer_opcion_letra("SN") == 'S';
}

/* ==================== 3. PROGRAMA PRINCIPAL ==================== */

int main(void) {
    char cad[TAM_BUF], ch;
    long ent;
    double dec;
    int opc;

    Iniciar();

    /* --- Ejemplo rapido de las validaciones (reemplaza por tu programa) --- */
    do {
        printf("\n1) Enteros  2) Decimales  3) Cadenas  4) Caracter/Letra  0) Salir: ");
        opc = leer_opcion_num('0', '4');
        if (opc == 1) {
            ent = leer_entero("Entero con rango", -1000, 1000, MAX_ENT);
            printf("  = %ld\n", ent);
        } else if (opc == 2) {
            dec = leer_decimal("Decimal con rango", -999.99, 999.99, MAX_DEC);
            printf("  = %g\n", dec);
        } else if (opc == 3) {
            leer_cadena("Letras y espacios", cad, 2, MAX_TEXTO, M_TEXTO);
            printf("  = \"%s\"\n", cad);
        } else if (opc == 4) {
            ch = leer_caracter("Caracter permitido", "SN");
            printf("  = '%c'\n", ch);
        }
    } while (opc != 0 && desea_repetir("Continuar?"));

    Finalizar();
    return 0;
}
