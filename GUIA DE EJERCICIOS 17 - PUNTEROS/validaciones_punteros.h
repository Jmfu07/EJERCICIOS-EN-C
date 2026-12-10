/* ============================================================================
 * validaciones_punteros.h
 *
 * Modulo reutilizable para la GUIA DE EJERCICIOS 17 (PUNTEROS):
 *   1) Bloqueo de teclado y politicas de Windows (Win32 API), basado en
 *      PLANTILLAS_VALIDACIONES/PLANTILLA_VALIDACIONES.c.
 *   2) Validaciones tecla por tecla mejoradas con punteros reales:
 *      - Uso de puntero cursor (char *p) en lugar de indices para escribir,
 *        borrar con Backspace y recortar espacios al final del bufer.
 *      - Validacion de enteros y decimales devolviendo el dato por referencia
 *        (int *dest / double *dest) y verificando el fin de conversion con
 *        strtol / strtod (char *fin) + errno.
 *
 * Compatible con gcc (-std=c11) y g++ (-std=c++17) en Windows (MinGW / Dev-C++).
 * ============================================================================ */
#ifndef VALIDACIONES_PUNTEROS_H
#define VALIDACIONES_PUNTEROS_H

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <conio.h>

/* ==================== CONFIGURACION Y MODOS DE LECTURA ====================== */
#define VP_PERMITIR_ALTGR 1
#define VP_LIM_MAX        78
#define VP_TAM_BUF        (VP_LIM_MAX + 4)
#define VP_DOWN(vk)       ((GetAsyncKeyState(vk) & 0x8000) != 0)
#define VP_POL            "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\"

enum {
    VP_ENT_POS,   /* Solo digitos (entero >= 0)                             */
    VP_ENT_NEG,   /* Signo '-' fijo al inicio + digitos (entero <= 0)       */
    VP_ENT,       /* Entero con signo '-' opcional al inicio                */
    VP_DEC_POS,   /* Decimal >= 0 (acepta '.' o ',' y lo normaliza a '.')   */
    VP_DEC_NEG,   /* Decimal negativo con '-' fijo al inicio                */
    VP_DEC,       /* Decimal con signo '-' opcional                         */
    VP_LETRAS,    /* Solo letras A-Z / a-z                                  */
    VP_TEXTO,     /* Letras y espacios simples (sin doble espacio inicial)  */
    VP_CUALQ      /* Cualquier caracter ASCII imprimible (32..126)          */
};

/* ============================================================================
 * SECCION 1: BLOQUEO DE TECLADO Y POLITICAS DE WINDOWS (Win32)
 * ============================================================================ */

static HHOOK  vp_hook    = NULL;
static HANDLE vp_th      = NULL;
static HANDLE vp_listo   = NULL;
static HANDLE vp_guardia = NULL;
static HANDLE vp_evStop  = NULL;
static DWORD  vp_hilo    = 0;
static BOOL   vp_pasada[256], vp_ralt = FALSE, vp_ag_c = FALSE, vp_ag_m = FALSE, vp_ag_uso = FALSE;
static BYTE   vp_mod     = 0; /* 0x01=LWin, 0x02=RWin, 0x04=LCtrl, 0x08=RCtrl, 0x10=LAlt */

static const BOOL  VP_POL_HKLM[] = { 0, 0, 0, 0, 0, 1, 1, 1, 1, 1 };
static const char *VP_POL_RUTA[] = {
    VP_POL "System", VP_POL "System", VP_POL "System", VP_POL "Explorer", VP_POL "Explorer",
    VP_POL "System", VP_POL "System", VP_POL "System",
    "SOFTWARE\\Policies\\Microsoft\\Windows\\System",
    "SOFTWARE\\Microsoft\\Windows Embedded\\EmbeddedLogon"
};
static const char *VP_POL_NOM[]  = {
    "DisableLockWorkstation", "DisableTaskMgr", "DisableChangePassword", "NoLogoff", "NoClose",
    "DisableLockWorkstation", "HideFastUserSwitching", "shutdownwithoutlogon",
    "DontDisplayNetworkSelectionUI", "BrandingNeutral"
};
static const DWORD VP_POL_VAL[]  = { 1, 1, 1, 1, 1, 1, 1, 0, 1, 8 };

/* Construye el nombre unico de un evento Win32 en el bufer apuntado por b. */
static char *vp_ev_nom(char *b, const char *tipo, DWORD pid) {
    sprintf(b, "Bloq_%s_%lu", tipo, (unsigned long)pid);
    return b;
}

/* Verifica si el proceso actual ya se ejecuta con privilegios de Administrador. */
static BOOL vp_es_admin(void) {
    HANDLE t = NULL;
    TOKEN_ELEVATION e;
    DWORD n = 0;
    BOOL r = OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &t)
          && GetTokenInformation(t, TokenElevation, &e, sizeof e, &n)
          && e.TokenIsElevated;
    if (t) CloseHandle(t);
    return r;
}

/* Relanza el ejecutable con UAC ("runas").
 * Usa HANDLE *proc (puntero de salida) para devolver el handle del proceso hijo
 * al llamador cuando este necesita monitorearlo. */
static BOOL vp_elevar(const char *args, HANDLE *proc) {
    char exe[MAX_PATH];
    SHELLEXECUTEINFOA s;
    memset(&s, 0, sizeof s);
    GetModuleFileNameA(NULL, exe, MAX_PATH);
    s.cbSize = sizeof s;
    s.fMask = SEE_MASK_NOCLOSEPROCESS;
    s.lpVerb = "runas";
    s.lpFile = exe;
    s.lpParameters = args;
    s.nShow = SW_HIDE;
    if (!ShellExecuteExA(&s) || !s.hProcess) {
        printf("Se requiere administrador (UAC cancelado).\nPulsa Enter.\n");
        getchar();
        return FALSE;
    }
    if (proc) {
        *proc = s.hProcess;
    } else {
        WaitForSingleObject(s.hProcess, INFINITE);
        CloseHandle(s.hProcess);
    }
    return TRUE;
}

/* Escribe o elimina un valor en el Registro de Windows.
 * Recibe const void *datos porque RegSetKeyValueA acepta tanto DWORD como cadenas. */
static void vp_reg_val(HKEY r, const char *k, const char *n, DWORD t, const void *d, DWORD s, BOOL on) {
    if (on) RegSetKeyValueA(r, k, n, t, d, s);
    else    RegDeleteKeyValueA(r, k, n);
}

/* Activa o restaura las politicas de Windows (TaskMgr, Win+L, cierre de sesion, etc.)
 * y deja un comando RunOnce de respaldo por si el equipo se apaga inesperadamente. */
static void vp_politicas(BOOL on, BOOL soloUsr) {
    char exe[MAX_PATH], cmd[MAX_PATH + 16];
    size_t i;
    if (!soloUsr) {
        GetModuleFileNameA(NULL, exe, MAX_PATH);
        sprintf(cmd, "\"%s\" limpiar", exe);
        vp_reg_val(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\RunOnce",
                   "BloqueoAtajos", REG_SZ, cmd, (DWORD)strlen(cmd) + 1, on);
    }
    for (i = 0; i < sizeof VP_POL_VAL / sizeof *VP_POL_VAL; i++) {
        if (!(soloUsr && VP_POL_HKLM[i])) {
            vp_reg_val(VP_POL_HKLM[i] ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER,
                       VP_POL_RUTA[i], VP_POL_NOM[i], REG_DWORD, &VP_POL_VAL[i], sizeof(DWORD), on);
        }
    }
}

/* Proceso guardia elevado: activa politicas y espera a que el programa principal
 * termine (o reciba senal de parada) para restaurar siempre el Registro. */
static void vp_guardia_proc(const char *arg) {
    char n[64];
    DWORD pid = strtoul(arg, NULL, 10);
    HANDLE h[2];
    HANDLE ok = OpenEventA(EVENT_MODIFY_STATE, FALSE, vp_ev_nom(n, "ok", pid));
    h[0] = OpenProcess(SYNCHRONIZE, FALSE, pid);
    h[1] = OpenEventA(SYNCHRONIZE, FALSE, vp_ev_nom(n, "stop", pid));
    vp_politicas(TRUE, FALSE);
    if (ok) { SetEvent(ok); CloseHandle(ok); }
    while (h[0] && h[1] && WaitForMultipleObjects(2, h, FALSE, 5000) == WAIT_TIMEOUT)
        vp_politicas(TRUE, FALSE);
    if (h[0]) CloseHandle(h[0]);
    if (h[1]) CloseHandle(h[1]);
    vp_politicas(FALSE, FALSE);
}

/* Restaura politicas y avisa al proceso guardia de forma atomica usando
 * InterlockedExchangePointer para evitar que dos hilos limpien el mismo handle. */
static void vp_restaurar(void) {
    HANDLE g = (HANDLE)InterlockedExchangePointer((PVOID volatile *)&vp_guardia, NULL);
    HANDLE s = (HANDLE)InterlockedExchangePointer((PVOID volatile *)&vp_evStop, NULL);
    vp_politicas(FALSE, g != NULL);
    if (s) { if (g) SetEvent(s); CloseHandle(s); }
    if (g) { WaitForSingleObject(g, 5000); CloseHandle(g); }
}

/* Lista blanca de teclas permitidas mientras el bloqueo esta activo. */
static BOOL vp_tecla_permitida(DWORD v, BOOL con_altgr) {
    if ((v >= '0' && v <= '9') || (v >= 'A' && v <= 'Z')
        || (v >= VK_OEM_1 && v <= VK_OEM_8) || v == VK_OEM_102)
        return TRUE;
    if (con_altgr) return FALSE;
    return v == VK_RETURN || v == VK_BACK || v == VK_SPACE || v == VK_DELETE
        || v == VK_CAPITAL || (v >= VK_LEFT && v <= VK_DOWN)
        || (v >= VK_NUMPAD0 && v <= VK_DIVIDE);
}

/* Hook global de teclado (WH_KEYBOARD_LL):
 *   - Absorbe (return 1) Win, Ctrl fisico y Alt izq. para que explorer.exe
 *     nunca vea Win pulsado (evita Win+L+A -> Win+A y fallos al pulsar las 4 teclas).
 *   - Mantiene estado fisico propio en vp_mod porque Win+L altera GetAsyncKeyState. */
static LRESULT CALLBACK vp_hook_proc(int c, WPARAM w, LPARAM l) {
    KBDLLHOOKSTRUCT *k = (KBDLLHOOKSTRUCT *)l;
    DWORD vk; BOOL abajo, ext, ag_ctrl, *pp, pasa; BYTE bit = 0;
    (void)w;
    if (c != HC_ACTION || (k->flags & LLKHF_INJECTED)) return CallNextHookEx(vp_hook, c, w, l);
    vk = k->vkCode & 0xFF;
    if (vk == 0xFF) return 1;
    abajo   = !(k->flags & LLKHF_UP);
    ext     = (k->flags & LLKHF_EXTENDED) != 0;
    ag_ctrl = ((vk == VK_LCONTROL || vk == VK_CONTROL) && k->scanCode == 0x21D);
    pp      = vp_pasada + vk;

    if      (vk == VK_LWIN)                                            bit = 0x01;
    else if (vk == VK_RWIN)                                            bit = 0x02;
    else if ((vk == VK_LCONTROL || vk == VK_CONTROL) && !ag_ctrl && !ext) bit = 0x04;
    else if (vk == VK_RCONTROL || (vk == VK_CONTROL && ext))           bit = 0x08;
    else if (vk == VK_LMENU    || (vk == VK_MENU && !ext))             bit = 0x10;
    if (bit) {
        if (abajo) { vp_mod |= bit; return 1; }
        vp_mod &= (BYTE)~bit;
        if (bit == 0x04 && vp_ag_m) return 1;
        if (bit == 0x04 && vp_ag_c) { vp_ag_c = FALSE; return CallNextHookEx(vp_hook, c, w, l); }
        return VP_DOWN((int)vk) ? CallNextHookEx(vp_hook, c, w, l) : 1;
    }

    if (ag_ctrl) {
        if (!abajo) {
            if (vp_ag_c) { vp_ag_c = FALSE; return CallNextHookEx(vp_hook, c, w, l); }
            return (!vp_ag_m && VP_DOWN(VK_LCONTROL)) ? CallNextHookEx(vp_hook, c, w, l) : 1;
        }
        if (VP_PERMITIR_ALTGR && !vp_mod) { vp_ag_c = TRUE; return CallNextHookEx(vp_hook, c, w, l); }
        return 1;
    }
    if (vk == VK_RMENU || (vk == VK_MENU && ext)) {
        vp_ralt = abajo;
        if (!abajo) {
            if (vp_ag_m) {
                vp_ag_m = FALSE;
                if (!vp_ag_uso) { keybd_event(0xE8, 0, 0, 0); keybd_event(0xE8, 0, KEYEVENTF_KEYUP, 0); }
                return CallNextHookEx(vp_hook, c, w, l);
            }
            return VP_DOWN(VK_RMENU) ? CallNextHookEx(vp_hook, c, w, l) : 1;
        }
        if (VP_PERMITIR_ALTGR && !vp_mod) { vp_ag_m = TRUE; vp_ag_uso = FALSE; return CallNextHookEx(vp_hook, c, w, l); }
        return 1;
    }

    if (vk == VK_SHIFT || vk == VK_LSHIFT || vk == VK_RSHIFT) {
        if (!abajo) {
            pasa = *pp; *pp = FALSE;
            return (pasa || VP_DOWN((int)vk)) ? CallNextHookEx(vp_hook, c, w, l) : 1;
        }
        if (vp_mod) return 1;
        *pp = TRUE;
        return CallNextHookEx(vp_hook, c, w, l);
    }

    if (!abajo) { pasa = *pp; *pp = FALSE; return pasa ? CallNextHookEx(vp_hook, c, w, l) : 1; }
    if (vp_mod || (vp_ralt && (!VP_PERMITIR_ALTGR || !vp_ag_m)) || !vp_tecla_permitida(vk, vp_ralt))
        return 1;
    if (vp_ag_m) vp_ag_uso = TRUE;
    *pp = TRUE;
    return CallNextHookEx(vp_hook, c, w, l);
}

/* Temporizador ligero sin escritura en Registro para no frenar el hilo del hook. */
static VOID CALLBACK vp_tick(HWND h, UINT m, UINT_PTR i, DWORD t) {
    (void)h; (void)m; (void)i; (void)t;
    if (!vp_mod && !vp_ralt && !vp_ag_c && !vp_ag_m) {
        HHOOK x = SetWindowsHookExA(WH_KEYBOARD_LL, vp_hook_proc, GetModuleHandle(NULL), 0);
        if (x) { UnhookWindowsHookEx(vp_hook); vp_hook = x; }
    }
}

/* Intercepta Ctrl+C / Ctrl+Break y asegura restaurar politicas si se cierra la consola. */
static BOOL WINAPI vp_cierre(DWORD e) {
    if (e == CTRL_C_EVENT || e == CTRL_BREAK_EVENT) return TRUE;
    vp_restaurar();
    return FALSE;
}

/* Hilo dedicado que instala el hook y mantiene el bucle de mensajes Win32. */
static DWORD WINAPI vp_hilo_proc(LPVOID p) {
    MSG m;
    (void)p;
    vp_hilo = GetCurrentThreadId();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    SetTimer(NULL, 0, 20000, vp_tick);
    vp_politicas(TRUE, vp_guardia != NULL);
    vp_hook = SetWindowsHookExA(WH_KEYBOARD_LL, vp_hook_proc, GetModuleHandle(NULL), 0);
    SetEvent(vp_listo);
    while (vp_hook && GetMessage(&m, NULL, 0, 0) > 0) DispatchMessage(&m);
    if (vp_hook) { UnhookWindowsHookEx(vp_hook); vp_hook = NULL; }
    vp_restaurar();
    return 0;
}

/* Lanza el proceso guardia elevado y espera su confirmacion. */
static BOOL vp_lanzar_guardia(void) {
    char n[64], args[48];
    DWORD pid = GetCurrentProcessId();
    BOOL ok;
    HANDLE h[2];
    HANDLE evOk = CreateEventA(NULL, TRUE, FALSE, vp_ev_nom(n, "ok", pid));
    vp_evStop = CreateEventA(NULL, TRUE, FALSE, vp_ev_nom(n, "stop", pid));
    sprintf(args, "guardia %lu", (unsigned long)pid);
    if (!vp_elevar(args, &vp_guardia)) { CloseHandle(evOk); return FALSE; }
    h[0] = evOk;
    h[1] = vp_guardia;
    ok = (WaitForMultipleObjects(2, h, FALSE, 120000) == WAIT_OBJECT_0);
    CloseHandle(evOk);
    if (!ok) { printf("La ayuda de administrador no confirmo a tiempo.\nPulsa Enter.\n"); getchar(); }
    return ok;
}

/* Desinstala el hook, detiene el hilo y restaura todas las politicas de Windows. */
static void Finalizar(void) {
    if (!vp_th) return;
    PostThreadMessage(vp_hilo, WM_QUIT, 0, 0);
    WaitForSingleObject(vp_th, 8000);
    CloseHandle(vp_th);
    vp_th = NULL;
}

/* Activa el bloqueo de teclado/Windows al inicio de main() y registra Finalizar()
 * con atexit() para garantizar que el sistema siempre se restaure al salir. */
static void Iniciar(void) {
    DWORD modo;
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    if (__argc > 1 && !strcmp(__argv[1], "guardia")) {
        vp_guardia_proc(__argc > 2 ? __argv[2] : "");
        ExitProcess(0);
    }
    if (__argc > 1 && !strcmp(__argv[1], "limpiar")) {
        if (vp_es_admin()) vp_politicas(FALSE, FALSE);
        else vp_elevar("limpiar", NULL);
        ExitProcess(0);
    }
    if (vp_th) return;
    if (!vp_es_admin() && !vp_lanzar_guardia()) {
        vp_restaurar();
        printf("Error al instalar el bloqueo.\n");
        getchar();
        ExitProcess(1);
    }
    SetConsoleCtrlHandler(vp_cierre, TRUE);
    if (GetConsoleMode(in, &modo)) {
        SetConsoleMode(in, (modo | ENABLE_EXTENDED_FLAGS) & ~ENABLE_QUICK_EDIT_MODE);
    }
    FlushConsoleInputBuffer(in);
    vp_mod = 0; vp_ralt = vp_ag_c = vp_ag_m = vp_ag_uso = FALSE;
    memset(vp_pasada, 0, sizeof vp_pasada);
    vp_listo = CreateEvent(NULL, FALSE, FALSE, NULL);
    vp_th = CreateThread(NULL, 0, vp_hilo_proc, NULL, 0, NULL);
    WaitForSingleObject(vp_listo, 5000);
    CloseHandle(vp_listo);
    vp_listo = NULL;
    if (!vp_hook) {
        if (vp_th) { CloseHandle(vp_th); vp_th = NULL; }
        vp_restaurar();
        printf("Error al bloquear.\n");
        getchar();
        ExitProcess(1);
    }
    atexit(Finalizar);
}

/* ============================================================================
 * SECCION 2: VALIDACIONES TECLA POR TECLA MEJORADAS CON PUNTEROS
 * ============================================================================ */

/* Lee una tecla sin eco descartando prefijos extendidos (flechas, F1..F12). */
static int vp_leer_tecla(void) {
    int c = _getch();
    if ((c == 0 || c == 0xE0) && _kbhit()) { _getch(); return 0; }
    return c;
}

/* Recorre la cadena 'lista' avanzando el puntero 's' hasta '\0' para verificar
 * si el caracter 'c' pertenece al conjunto permitido (sin distinguir mayusculas). */
static inline int vp_en_lista(const char *s, int c) {
    for (; s && *s; s++) {
        if (toupper((unsigned char)*s) == toupper((unsigned char)c)) return 1;
    }
    return 0;
}

/* Motor de lectura tecla por tecla basado en puntero cursor:
 *   - 'buf' apunta al inicio del arreglo donde se guarda el texto.
 *   - 'p' (cursor) apunta siempre a la siguiente posicion libre en 'buf'.
 *   - 'inicio_edit' marca hasta donde puede retroceder Backspace (no borra '-' fijo).
 * Al usar punteros reales evitamos manejar indices sueltos y garantizamos que
 * nunca escribimos fuera de 'buf'. */
static inline void leer_tec_ptr(char *buf, int modo, int min, int max) {
    char *p = buf;
    char *inicio_edit;
    int cuenta = 0, hay_pto = 0;
    int es_num  = (modo <= VP_DEC);
    int con_pto = (modo >= VP_DEC_POS && modo <= VP_DEC);
    int signo   = es_num ? (modo % 3) : 0;
    int fijo    = (signo == 1);

    if (max > VP_LIM_MAX) max = VP_LIM_MAX;
    if (max < 1) max = 1;
    if (min < 1) min = 1;
    if (min > max) min = max;

    if (fijo) { *p++ = '-'; putchar('-'); }
    inicio_edit = p;

    for (;;) {
        int c = vp_leer_tecla();
        unsigned char uc = (unsigned char)c;
        if (c == 0) continue;

        if (c == '\r') {
            char *t = p;
            int eff = cuenta;
            if (es_num && p > inicio_edit && *(p - 1) == '.') continue;
            if (fijo) {
                const char *q = inicio_edit; int no_cero = 0;
                for (; q < p; q++) if (*q >= '1' && *q <= '9') { no_cero = 1; break; }
                if (!no_cero) continue;
            }
            if (modo >= VP_TEXTO) {
                while (t > buf && *(t - 1) == ' ') { t--; eff--; }
            }
            if (eff >= min) { p = t; break; }
            continue;
        }

        if (c == '\b') {
            if (p > inicio_edit) {
                p--;
                if (es_num && *p == '.') hay_pto = 0;
                else if (!(es_num && *p == '-')) cuenta--;
                printf("\b \b");
            }
            continue;
        }

        if (es_num) {
            if (isdigit(uc)) {
                if (cuenta >= max || (modo == VP_ENT_NEG && p == inicio_edit && c == '0')) continue;
                cuenta++;
            } else if ((c == '.' || c == ',') && con_pto && !hay_pto && cuenta > 0 && *(p - 1) != '-' && cuenta < max) {
                c = '.';
                hay_pto = 1;
            } else if (c == '-' && signo == 2 && p == buf) {
                /* '-' opcional solo en la primera posicion; no cuenta como digito */
            } else {
                continue;
            }
        } else {
            int ok = (modo == VP_LETRAS) ? isalpha(uc)
                   : (modo == VP_TEXTO)  ? (isalpha(uc) || (c == ' ' && p > buf && *(p - 1) != ' '))
                   : (isprint(uc) && !(c == ' ' && p == buf));
            if (!ok || cuenta >= max) continue;
            cuenta++;
        }

        *p++ = (char)c;
        putchar(c);
    }

    *p = '\0';
    putchar('\n');
}

/* Lee un entero validado tecla por tecla y lo guarda en *dest (paso por referencia).
 * Usa strtol con puntero 'fin' para confirmar que toda la cadena fue consumida
 * y 'errno' para descartar desbordamientos. */
static inline void leer_entero_ptr(const char *prompt, int *dest, int min, int max, int max_dig) {
    char buf[VP_TAM_BUF];
    char *fin = NULL;
    int modo = (min < 0 && max < 0) ? VP_ENT_NEG : (min < 0 ? VP_ENT : VP_ENT_POS);
    for (;;) {
        long v;
        printf("%s", prompt);
        leer_tec_ptr(buf, modo, 1, max_dig);
        errno = 0;
        v = strtol(buf, &fin, 10);
        if (errno == 0 && fin != buf && *fin == '\0' && v >= min && v <= max) {
            *dest = (int)v;
            return;
        }
        printf("  Error: valor fuera de rango [%d a %d].\n", min, max);
    }
}

/* Lee un double validado tecla por tecla y lo guarda en *dest (paso por referencia). */
static inline void leer_double_ptr(const char *prompt, double *dest, double min, double max, int max_dig) {
    char buf[VP_TAM_BUF];
    char *fin = NULL;
    int modo = (min < 0.0 && max < 0.0) ? VP_DEC_NEG : (min < 0.0 ? VP_DEC : VP_DEC_POS);
    for (;;) {
        double v;
        printf("%s", prompt);
        leer_tec_ptr(buf, modo, 1, max_dig);
        errno = 0;
        v = strtod(buf, &fin);
        if (errno == 0 && fin != buf && *fin == '\0' && v >= min && v <= max) {
            *dest = v;
            return;
        }
        printf("  Error: valor fuera de rango [%.2f a %.2f].\n", min, max);
    }
}

/* Lee una cadena validada tecla por tecla directamente en el bufer apuntado por dest. */
static inline void leer_cadena_ptr(const char *prompt, char *dest, int min, int max, int modo) {
    printf("%s", prompt);
    leer_tec_ptr(dest, modo, min, max);
}

/* Lee una opcion numerica instantanea [min..max] sin necesidad de pulsar Enter. */
static inline int leer_opcion_num(char min, char max) {
    for (;;) {
        int c = vp_leer_tecla();
        if (c >= min && c <= max) {
            printf("%c\n", c);
            return c - '0';
        }
    }
}

/* Pausa limpia usando _getch() (evita lanzar cmd.exe con system("pause") bajo bloqueo). */
static inline void pausar_tecla(void) {
    printf("Presione cualquier tecla para continuar...");
    vp_leer_tecla();
    putchar('\n');
}

#endif /* VALIDACIONES_PUNTEROS_H */
