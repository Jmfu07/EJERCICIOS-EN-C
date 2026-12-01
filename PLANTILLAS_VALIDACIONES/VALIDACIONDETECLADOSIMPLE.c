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
static BOOL pasada[256], g_winL, g_winR, g_altL;   /* pasada[tecla]: su pulsacion llego a Windows, asi que su soltado tambien debe llegar */

/* Lista blanca: texto, numeros, flechas, Espacio, Supr, Mayus y teclado numerico.
   Lo demas (F1-F24, Esc, Tab, Inicio/Fin, menu contextual, multimedia) se traga. */
static BOOL Permitida(DWORD v)
{
    if (v == VK_SPACE || v == VK_DELETE || v == VK_CAPITAL) return TRUE;
    if (v >= VK_LEFT && v <= VK_DOWN) return TRUE;
    if (v >= '0' && v <= '9') return TRUE;
    if (v >= 'A' && v <= 'Z') return TRUE;
    if (v >= VK_NUMPAD0 && v <= VK_DIVIDE) return TRUE;
    if (v >= VK_OEM_1 && v <= VK_OEM_8) return TRUE;
    return v == VK_OEM_102;
}

static LRESULT CALLBACK Hook(int c, WPARAM w, LPARAM l)
{
    KBDLLHOOKSTRUCT *k = (KBDLLHOOKSTRUCT *)l;
    DWORD vk;
    BOOL abajo, altgr, ctrl, alt, win, bloquea;

    if (c != HC_ACTION || !g_activo || (k->flags & LLKHF_INJECTED))
        return CallNextHookEx(g_hook, c, w, l);

    vk = k->vkCode & 0xFF;
    abajo = (w == WM_KEYDOWN || w == WM_SYSKEYDOWN);
    if (vk == 0xFF) return 1;

    /* Teclas Windows y Alt Izquierdo se absorben sin llegar a Windows para no atascar Win+R / Win+E */
    if (vk == VK_LWIN || vk == VK_RWIN || vk == VK_LMENU || vk == VK_MENU || (!PERMITIR_ALTGR && vk == VK_RMENU)) {
        if (vk == VK_LWIN) g_winL = abajo;
        else if (vk == VK_RWIN) g_winR = abajo;
        else g_altL = abajo;
        if (!abajo && pasada[vk]) {
            pasada[vk] = FALSE;
            return CallNextHookEx(g_hook, c, w, l);
        }
        return 1;
    }
    /* AltGr (si esta permitido), Ctrl y Mayus pasan siempre */
    if (vk == VK_RMENU || vk == VK_SHIFT || vk == VK_LSHIFT || vk == VK_RSHIFT || vk == VK_CONTROL || vk == VK_LCONTROL || vk == VK_RCONTROL)
        return CallNextHookEx(g_hook, c, w, l);

    altgr = PERMITIR_ALTGR && DOWN(VK_RMENU);
    ctrl  = !altgr && (DOWN(VK_CONTROL) || DOWN(VK_LCONTROL) || DOWN(VK_RCONTROL));
    alt   = g_altL || DOWN(VK_LMENU) || (!altgr && DOWN(VK_MENU));
    win   = g_winL || g_winR || DOWN(VK_LWIN) || DOWN(VK_RWIN);

    if (abajo && ctrl && vk == TECLA_SALIDA)
        ExitProcess(0);   /* salida rapida: Windows quita el gancho automaticamente */

    /* Soltado: pasa solo si su pulsacion paso */
    if (!abajo) {
        if (pasada[vk]) {
            pasada[vk] = FALSE;
            return CallNextHookEx(g_hook, c, w, l);
        }
        return 1;
    }

    /* Enter y Borrar pasan siempre, salvo con Ctrl, Alt o Win */
    if (vk == VK_RETURN || vk == VK_BACK)
        bloquea = ctrl || alt || win;
    else
        bloquea = ctrl || alt || win || (altgr && vk == VK_SPACE) || !Permitida(vk);

    if (bloquea)
        return 1;

    pasada[vk] = TRUE;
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
    g_winL = g_winR = g_altL = FALSE;
    pasada[VK_LWIN] = DOWN(VK_LWIN);
    pasada[VK_RWIN] = DOWN(VK_RWIN);
    pasada[VK_LMENU] = DOWN(VK_LMENU);
    g_hook = SetWindowsHookExA(WH_KEYBOARD_LL, Hook, GetModuleHandle(NULL), 0);
    tm = SetTimer(NULL, 0, 20000, NULL);
    SetEvent(g_listo);

    while (g_hook && g_activo && GetMessage(&m, NULL, 0, 0) > 0) {
        if (m.message == WM_TIMER && g_activo) {
            HHOOK nuevo = SetWindowsHookExA(WH_KEYBOARD_LL, Hook, GetModuleHandle(NULL), 0);
            if (nuevo) {
                UnhookWindowsHookEx(g_hook);
                g_hook = nuevo;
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
