/*
 * CheatPad.asi - drive keyboard-only cheat menus (e.g. the Mega CLEO Cheat Menu) from an Xbox controller.
 *
 * Hold BACK (View) and press another button; CheatPad sends the matching keyboard key to the game:
 *   BACK + RS (click)      -> N+M   (open the cheat menu)
 *   BACK + D-pad Up/Right/Down/Left -> 1 / 2 / 3 / 4
 *   BACK + A / B / X / Y   -> 5 / 6 / 7 / 8
 *   BACK + LB / RB         -> 9 / 0
 *   BACK + LT              -> X     (menu: back)
 *   BACK + RT              -> S     (menu: exit)
 *   BACK + LS (click)      -> [     (menu: max health)
 * The controller keeps working normally in the game; CheatPad only reads it.
 * Put CheatPad.asi in the game's scripts\ folder (needs an ASI loader). Writes scripts\CheatPad.log.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef struct {
    WORD wButtons; BYTE bLeftTrigger; BYTE bRightTrigger;
    SHORT sThumbLX, sThumbLY, sThumbRX, sThumbRY;
} PAD;
typedef struct { DWORD dwPacketNumber; PAD Gamepad; } PADSTATE;
typedef DWORD (WINAPI *XInputGetState_t)(DWORD, PADSTATE *);

enum { UP = 0x0001, DOWN = 0x0002, LEFT = 0x0004, RIGHT = 0x0008, BACK = 0x0020,
       LS = 0x0040, RS = 0x0080, LB = 0x0100, RB = 0x0200, BA = 0x1000, BB = 0x2000, BX = 0x4000, BY = 0x8000,
       LT = 0x10000, RT = 0x20000 };

static char logpath[MAX_PATH];
static void logline(const char *msg) {
    HANDLE f = CreateFileA(logpath, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, 0, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        DWORD w;
        WriteFile(f, msg, (DWORD)lstrlenA(msg), &w, NULL);
        WriteFile(f, "\r\n", 2, &w, NULL);
        CloseHandle(f);
    }
}

static void key(BYTE vk, int down) {
    INPUT in = {0};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = vk;
    in.ki.wScan = (WORD)MapVirtualKeyA(vk, MAPVK_VK_TO_VSC);
    in.ki.dwFlags = down ? 0 : KEYEVENTF_KEYUP;
    SendInput(1, &in, sizeof(in));
}

static void tap(BYTE vk1, BYTE vk2) {
    key(vk1, 1); if (vk2) key(vk2, 1);
    Sleep(200);                       /* long enough for the game to see it in a frame */
    if (vk2) key(vk2, 0); key(vk1, 0);
}

static DWORD WINAPI worker(LPVOID p) {
    (void)p;
    logline("CheatPad started");
    static const char *dlls[] = { "xinput1_3.dll", "xinput1_4.dll", "xinput9_1_0.dll" };
    XInputGetState_t get = NULL;
    for (int i = 0; i < 3 && !get; i++) {
        HMODULE h = LoadLibraryA(dlls[i]);
        if (h) get = (XInputGetState_t)GetProcAddress(h, "XInputGetState");
    }
    if (!get) { logline("no XInput found"); return 0; }
    logline("XInput loaded");

    static const struct { DWORD btn; BYTE vk1, vk2; } map[] = {
        { RS, 'N', 'M' },
        { UP, '1', 0 }, { RIGHT, '2', 0 }, { DOWN, '3', 0 }, { LEFT, '4', 0 },
        { BA, '5', 0 }, { BB, '6', 0 }, { BX, '7', 0 }, { BY, '8', 0 },
        { LB, '9', 0 }, { RB, '0', 0 },
        { LT, 'X', 0 }, { RT, 'S', 0 },
        { LS, VK_OEM_4, 0 },
    };
    DWORD prev = 0;
    int seen = 0;
    for (;;) {
        DWORD now = 0;
        for (DWORD pad = 0; pad < 4; pad++) {
            PADSTATE st;
            if (get(pad, &st) == ERROR_SUCCESS) {
                if (!seen) { char m[48]; wsprintfA(m, "controller on slot %u", (unsigned)pad); logline(m); seen = 1; }
                now = st.Gamepad.wButtons;
                if (st.Gamepad.bLeftTrigger > 120) now |= LT;
                if (st.Gamepad.bRightTrigger > 120) now |= RT;
                break;
            }
        }
        if (now & BACK) {
            DWORD pressed = now & ~prev;
            for (unsigned i = 0; i < sizeof(map) / sizeof(map[0]); i++) {
                if (pressed & map[i].btn) {
                    char m[48];
                    wsprintfA(m, "combo -> key %c", map[i].vk1);
                    logline(m);
                    tap(map[i].vk1, map[i].vk2);
                }
            }
        }
        prev = now;
        Sleep(15);
    }
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        DWORD n = GetModuleFileNameA(inst, logpath, MAX_PATH - 8);
        while (n && logpath[n - 1] != '\\') n--;
        lstrcpyA(logpath + n, "CheatPad.log");
        CreateThread(NULL, 0, worker, NULL, 0, NULL);
    }
    return TRUE;
}
