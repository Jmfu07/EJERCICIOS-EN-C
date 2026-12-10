/* bloqueo_ligero.c - C puro (Win32).
 * Bloquea atajos con un gancho de teclado. NO toca el registro ni pide administrador:
 * Ctrl+Alt+Supr y Win+L siguen funcionando. Una sola ventana de consola.
 * Salida: Ctrl+F12 (al instante) o escribe 0 y Enter.
 * Compilar: gcc bloqueo_ligero.c -o bloqueo_ligero.exe -luser32
 */

#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TECLA_SALIDA VK_F12
#define PERMITIR_ALTGR 1   /* 1 = deja pasar AltGr (para @ \ | # en teclado espanol) */
#define DOWN(vk) ((GetAsyncKeyState(vk) & 0x8000) != 0)

static HHOOK g_hook;
static HANDLE g_th, g_listo;
static DWORD g_hilo;
static volatile LONG g_activo;
static BOOL pasada[256], g_ralt, g_ag_c, g_ag_m, g_ag_uso;
static BYTE g_mod; /* 0x01=LWin, 0x02=RWin, 0x04=LCtrl, 0x08=RCtrl, 0x10=LAlt */

static BOOL Permitida(DWORD v, BOOL con_altgr)
{
    if ((v >= '0' && v <= '9') || (v >= 'A' && v <= 'Z') || (v >= VK_OEM_1 && v <= VK_OEM_8) || v == VK_OEM_102)
        return TRUE;
    if (con_altgr) return FALSE;
    return v == VK_RETURN || v == VK_BACK || v == VK_SPACE || v == VK_DELETE || v == VK_CAPITAL
        || (v >= VK_LEFT && v <= VK_DOWN) || (v >= VK_NUMPAD0 && v <= VK_DIVIDE);
}

static LRESULT CALLBACK Hook(int c, WPARAM w, LPARAM l)
{
    KBDLLHOOKSTRUCT *k = (KBDLLHOOKSTRUCT *)l;
    DWORD vk; BOOL abajo, ext, ag_ctrl, *pp, pasa; BYTE bit = 0;
    (void)w;

    if (c != HC_ACTION || !g_activo || (k->flags & LLKHF_INJECTED))
        return CallNextHookEx(g_hook, c, w, l);

    vk = k->vkCode & 0xFF;
    if (vk == 0xFF) return 1;
    abajo   = !(k->flags & LLKHF_UP);
    ext     = (k->flags & LLKHF_EXTENDED) != 0;
    ag_ctrl = ((vk == VK_LCONTROL || vk == VK_CONTROL) && k->scanCode == 0x21D);
    pp      = pasada + vk;

    if (abajo && (g_mod & 0x0C) && !(g_mod & ~0x0C) && vk == TECLA_SALIDA)
        ExitProcess(0); /* Ctrl+F12 salida rapida */

    if      (vk == VK_LWIN)                                            bit = 0x01;
    else if (vk == VK_RWIN)                                            bit = 0x02;
    else if ((vk == VK_LCONTROL || vk == VK_CONTROL) && !ag_ctrl && !ext) bit = 0x04;
    else if (vk == VK_RCONTROL || (vk == VK_CONTROL && ext))           bit = 0x08;
    else if (vk == VK_LMENU    || (vk == VK_MENU && !ext))             bit = 0x10;
    if (bit) {
        if (abajo) { g_mod |= bit; return 1; }
        g_mod &= (BYTE)~bit;
        if (bit == 0x04 && g_ag_m) return 1;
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

/* Hilo propio del gancho. Renueva el gancho cada 20 s para que Windows no lo descarte */
static DWORD WINAPI Hilo(LPVOID p)
{
    MSG m;
    UINT_PTR tm;
    (void)p;

    g_hilo = GetCurrentThreadId();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    memset(pasada, 0, sizeof pasada);
    g_mod = 0; g_ralt = g_ag_c = g_ag_m = g_ag_uso = FALSE;
    g_hook = SetWindowsHookExA(WH_KEYBOARD_LL, Hook, GetModuleHandle(NULL), 0);
    tm = SetTimer(NULL, 0, 20000, NULL);
    SetEvent(g_listo);

    while (g_hook && g_activo && GetMessage(&m, NULL, 0, 0) > 0) {
        if (m.message == WM_TIMER && g_activo) {
            if (!g_mod && !g_ralt && !g_ag_c && !g_ag_m) {
                HHOOK nuevo = SetWindowsHookExA(WH_KEYBOARD_LL, Hook, GetModuleHandle(NULL), 0);
                if (nuevo) {
                    UnhookWindowsHookEx(g_hook);
                    g_hook = nuevo;
                }
            }
        } else {
            DispatchMessage(&m);
        }
    }
    if (tm) KillTimer(NULL, tm);
    if (g_hook) { UnhookWindowsHookEx(g_hook); g_hook = NULL; }
    return 0;
}

static void Finalizar(void);

/* Ctrl+C y Ctrl+Break se ignoran; el resto de cierres quitan el gancho y siguen su curso normal */
static BOOL WINAPI Cierre(DWORD e)
{
    if (e == CTRL_C_EVENT || e == CTRL_BREAK_EVENT) return TRUE;
    Finalizar();
    return FALSE;
}

/* INICIAR: deja la consola lista y activa el gancho. FALSE si no se pudo. */
static BOOL Iniciar(void)
{
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    HWND w;
    DWORD modo;

    InterlockedExchange(&g_activo, 1);
    SetConsoleCtrlHandler(Cierre, TRUE);
    w = GetConsoleWindow();
    if (w) EnableMenuItem(GetSystemMenu(w, FALSE), SC_CLOSE, MF_GRAYED); /* X de la consola desactivada */
    if (GetConsoleMode(in, &modo))  /* un clic en la consola congelaria el gancho */
        SetConsoleMode(in, (modo | ENABLE_EXTENDED_FLAGS) & ~ENABLE_QUICK_EDIT_MODE);

    g_listo = CreateEvent(NULL, FALSE, FALSE, NULL);
    g_th = CreateThread(NULL, 0, Hilo, NULL, 0, NULL);
    WaitForSingleObject(g_listo, 5000);
    CloseHandle(g_listo);
    g_listo = NULL;

    if (!g_hook) {
        printf("No se pudo activar el bloqueo. Pulsa Enter.\n");
        getchar();
        Finalizar();
        return FALSE;
    }
    atexit(Finalizar);
    return TRUE;
}

/* FINALIZAR: quita el gancho y espera a que su hilo termine. Segura de llamar dos veces */
static void Finalizar(void)
{
    HANDLE th;
    InterlockedExchange(&g_activo, 0);
    th = (HANDLE)InterlockedExchangePointer((PVOID volatile *)&g_th, NULL);
    if (th) {
        if (g_hilo) PostThreadMessage(g_hilo, WM_QUIT, 0, 0);
        WaitForSingleObject(th, 3000);
        CloseHandle(th);
    }
}

int main(void)
{
    char linea[16];

    if (!Iniciar())
        return 1;

    /* Aqui va tu programa. Ctrl+F12 sale en cualquier momento */
    printf("Atajos bloqueados. Salida: Ctrl+F12 o escribe 0 y Enter.\n");
    while (fgets(linea, sizeof linea, stdin)) {
        if (linea[0] == '0')
            break;
        printf("Escribiste: %s", linea);
    }

    Finalizar();
    return 0;
}
