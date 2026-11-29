/*
 * CheatPad.asi v4 - drive keyboard-only cheat menus (e.g. the Mega CLEO Cheat Menu) from an Xbox controller.
 *
 *   VIEW + RS click  = open the cheat menu (N+M)
 *   hold VIEW + D-pad Down/Up = move through the menu; the selected line turns YELLOW
 *   release VIEW     = pick the yellow line (sends its key: 1..9, 0, [ or ])
 *   "UP" (top line of every menu) = back to the main menu (on the main menu: close)
 *   VIEW + B         = back one level (X)
 *   VIEW + Y         = close the menu (S)
 * A quick tap of VIEW still does the game's normal camera change. While VIEW is held the game
 * doesn't see the pad buttons (no accidental camera/replay/weapon switch).
 *
 * How: hooks XInputGetState (used by GInput) so it runs on the game thread, and writes a copy of the
 * on-screen help box text with ~y~ ... ~w~ around the selected line. GTA Vice City 1.0 addresses only.
 * Put CheatPad.asi in scripts\ (needs an ASI loader). Writes CheatPad.log next to itself.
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
       LS = 0x0040, RS = 0x0080, LB = 0x0100, RB = 0x0200, BA = 0x1000, BB = 0x2000, BX = 0x4000, BY = 0x8000 };

#define TAP_MS 300
/* CHud help box (VC 1.0): the text as set by scripts, and the copy that is actually drawn */
static unsigned short *const HelpMessage        = (unsigned short *)0x939028;
static unsigned short *const HelpMessageToPrint = (unsigned short *)0x78C5F8;
#define HELPLEN 256

static XInputGetState_t realGetState, realGetStateEx;
static volatile LONG hookCalls;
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

/* ---------- keys ---------- */
static void key(BYTE vk, int down) {
    INPUT in = {0};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = vk;
    in.ki.wScan = (WORD)MapVirtualKeyA(vk, MAPVK_VK_TO_VSC);
    in.ki.dwFlags = down ? 0 : KEYEVENTF_KEYUP;
    SendInput(1, &in, sizeof(in));
}

static BYTE pend1, pend2;
static DWORD pendUntil;

static void releasePending(int force) {
    if ((pend1 || pend2) && (force || GetTickCount() >= pendUntil)) {
        if (pend2) key(pend2, 0);
        if (pend1) key(pend1, 0);
        pend1 = pend2 = 0;
    }
}

static void press(BYTE vk1, BYTE vk2) {   /* non-blocking: key up ~180 ms later */
    releasePending(1);
    key(vk1, 1); if (vk2) key(vk2, 1);
    pend1 = vk1; pend2 = vk2; pendUntil = GetTickCount() + 180;
}

/* ---------- menu items + yellow highlight ---------- */
static const BYTE itemKey[]  = { '1','2','3','4','5','6','7','8','9','0', VK_OEM_4, VK_OEM_6 };
static const char itemChar[] = { '1','2','3','4','5','6','7','8','9','0','[',']' };
#define NITEMS 12

static int isNewline(const unsigned short *s, int i) {   /* "~n~" ends at i-1 */
    return i >= 3 && s[i - 3] == '~' && (s[i - 2] == 'n' || s[i - 2] == 'N') && s[i - 1] == '~';
}

/* start index of the line for menu item `it` in the help text, or -1 */
/* an item starts at i if it's at a word start and looks like "3-" or "[ -" */
static int itemAt(const unsigned short *s, int i) {
    if (!(i == 0 || s[i - 1] == ' ' || isNewline(s, i))) return -1;
    for (int it = 0; it < NITEMS; it++) {
        if (s[i] == (unsigned char)itemChar[it]) {
            int j = i + 1;
            while (j < HELPLEN && s[j] == ' ') j++;
            return (j < HELPLEN && s[j] == '-') ? it : -1;
        }
    }
    return -1;
}

static int findItem(const unsigned short *s, int it) {
    for (int i = 0; i < HELPLEN - 1 && s[i]; i++)
        if (itemAt(s, i) == it) return i;
    return -1;
}

static int menuOpen(void) {
    return HelpMessage[0] && (findItem(HelpMessage, 0) >= 0 || findItem(HelpMessage, 9) >= 0);
}

static int upPad = 22;
#define SEL_UP (-1)   /* our extra "UP" line at the top of every menu */

static int isMainMenu(const unsigned short *s) {   /* header says "MAIN MENU" */
    static const char k[] = "MAIN MENU";
    for (int i = 0; i < 64 && s[i]; i++) {
        int j = 0;
        while (k[j] && s[i + j] == (unsigned char)k[j]) j++;
        if (!k[j]) return 1;
    }
    return 0;
}

static int firstItemPos(const unsigned short *s) {
    for (int i = 0; i < HELPLEN - 1 && s[i]; i++) if (itemAt(s, i) >= 0) return i;
    return -1;
}

static void put(unsigned short *out, int *o, const char *t) {
    for (int i = 0; t[i] && *o < HELPLEN - 1; i++) out[(*o)++] = (unsigned char)t[i];
}

/* write the menu to the drawn help box: "UP" line under the header, and line `hl` in yellow
   (hl = SEL_UP, an item 0..11, or -2 for no highlight). Returns 0 if no menu is shown. */
static unsigned short lastOut[HELPLEN];
static int render(int hl) {
    unsigned short src[HELPLEN], out[HELPLEN];
    int n = 0, o = 0;
    while (n < HELPLEN - 1 && HelpMessage[n]) { src[n] = HelpMessage[n]; n++; }
    src[n] = 0;
    int p0 = firstItemPos(src);
    if (p0 < 0) return 0;
    int hs = p0;
    while (hs > 0 && src[hs - 1] == ' ') hs--;
    int p = -1, e = -1;
    if (hl >= 0 && (p = findItem(src, hl)) >= 0) {
        e = p + 1;
        while (e < n && itemAt(src, e) < 0 &&
               !(src[e] == '~' && e + 2 < n && (src[e + 1] == 'n' || src[e + 1] == 'N') && src[e + 2] == '~')) e++;
        while (e > p && src[e - 1] == ' ') e--;
    }
    /* "UP" first, padded with spaces to exactly one line so the title wraps to line 2
       (the help box can't take ~n~ line breaks: they hang the game) */
    put(out, &o, hl == SEL_UP ? "~y~UP~w~" : "UP");
    for (int k = 0; k < upPad && o < HELPLEN - 1; k++) out[o++] = ' ';
    for (int i = 0; i < hs && o < HELPLEN - 1; i++) out[o++] = src[i];
    out[o++] = ' ';
    for (int i = p0; i < n && o < HELPLEN - 1; i++) {
        if (i == p) put(out, &o, "~y~");
        if (i == e) put(out, &o, "~w~");
        out[o++] = src[i];
    }
    if (e == n) put(out, &o, "~w~");
    out[o] = 0;
    int same = 1;
    for (int i = 0; i <= o; i++) if (HelpMessageToPrint[i] != out[i]) { same = 0; break; }
    if (!same) for (int i = 0; i <= o; i++) HelpMessageToPrint[i] = out[i];
    for (int i = 0; i <= o; i++) lastOut[i] = out[i];
    return 1;
}

static void logHelp(void) {
    char t[300]; int i = 0;
    for (; i < 255 && HelpMessage[i]; i++) t[i] = HelpMessage[i] < 128 ? (char)HelpMessage[i] : '?';
    t[i] = 0;
    logline("help box:");
    logline(t);
}

/* ---------- selection state machine (game thread) ---------- */
static int holding, moved, acted, sel, passFrames, loggedHelp;
static DWORD holdStart;
static WORD prevButtons;

/* order on screen: UP, then items 1..9,0,[,] that exist in the menu */
static void step(int dir) {
    int order[NITEMS + 1], n = 0, cur = 0;
    order[n++] = SEL_UP;
    for (int it = 0; it < NITEMS; it++) if (findItem(HelpMessage, it) >= 0) order[n++] = it;
    for (int i = 0; i < n; i++) if (order[i] == sel) cur = i;
    sel = order[(cur + dir + n) % n];
}

static WORD process(WORD buttons, int gameThread) {
    DWORD now = GetTickCount();
    WORD pressed = buttons & ~prevButtons;
    WORD out = buttons;
    releasePending(0);
    int open = gameThread ? menuOpen() : 1;

    if (buttons & BACK) {
        if (!holding) {
            holding = 1; moved = 0; acted = 0; holdStart = now;
            sel = 0; if (gameThread && findItem(HelpMessage, sel) < 0) step(1);
            if (gameThread && !loggedHelp && HelpMessage[0]) { logHelp(); loggedHelp = 1; }
        }
        if (pressed & DOWN) { step(1);  moved = 1; }
        if (pressed & UP)   { step(-1); moved = 1; }
        if (pressed & RS)   { press('N', 'M'); acted = 1; logline("open menu"); }
        if (pressed & BB)   { press('X', 0);   acted = 1; logline("back"); }
        if (pressed & BY)   { press('S', 0);   acted = 1; logline("close"); }
        if (gameThread && open)
            render((!acted && (moved || now - holdStart > TAP_MS)) ? sel : -2);
        out = 0;   /* hide the pad from the game while VIEW is held */
    } else {
        if (holding) {
            holding = 0;
            if (!acted && (moved || now - holdStart > TAP_MS)) {
                if (open) {
                    char t[32];
                    if (sel == SEL_UP) {
                        int mainMenu = gameThread && isMainMenu(HelpMessage);
                        press(mainMenu ? 'S' : 'X', 0);
                        logline(mainMenu ? "picked UP (close)" : "picked UP (back)");
                    } else {
                        press(itemKey[sel], 0);
                        wsprintfA(t, "picked %c", itemChar[sel]);
                        logline(t);
                    }
                }
            } else if (!acted) {
                passFrames = 6;   /* quick tap: let the game see VIEW (camera change) */
            }
        }
        if (gameThread && open) render(-2);   /* keep the UP line visible */
    }
    if (passFrames > 0 && !(buttons & BACK)) { out |= BACK; passFrames--; }
    prevButtons = buttons;
    return out;
}

/* ---------- hook ---------- */
static DWORD handle(DWORD idx, PADSTATE *st, DWORD r);
static DWORD WINAPI hookGetState(DWORD idx, PADSTATE *st) { return handle(idx, st, realGetState(idx, st)); }
static DWORD WINAPI hookGetStateEx(DWORD idx, PADSTATE *st) { return handle(idx, st, realGetStateEx(idx, st)); }
static DWORD handle(DWORD idx, PADSTATE *st, DWORD r) {
    if (idx == 0) {
        if (InterlockedIncrement(&hookCalls) == 1) logline("hook active");
#ifdef CHEATPAD_TEST   /* keyboard stand-in for testing without a pad: F9=VIEW F10=Down F11=Up F8=RS */
        if (r != ERROR_SUCCESS) { ZeroMemory(st, sizeof(*st)); r = ERROR_SUCCESS; }
        if (GetAsyncKeyState(VK_F9) & 0x8000)  st->Gamepad.wButtons |= BACK;
        if (GetAsyncKeyState(VK_F10) & 0x8000) st->Gamepad.wButtons |= DOWN;
        if (GetAsyncKeyState(VK_F11) & 0x8000) st->Gamepad.wButtons |= UP;
        if (GetAsyncKeyState(VK_F8) & 0x8000)  st->Gamepad.wButtons |= RS;
        { static int f12; int d = (GetAsyncKeyState(VK_F12) & 0x8000) != 0; if (d && !f12) { char t[32]; upPad = upPad >= 30 ? 14 : upPad + 1; wsprintfA(t, "upPad=%d", upPad); logline(t); } f12 = d; }
#endif
        if (r == ERROR_SUCCESS) {
            WORD before = st->Gamepad.wButtons;
            WORD out = process(before, 1);
            if (out != before) {
                st->Gamepad.wButtons = out;
                if (holding) { st->Gamepad.bLeftTrigger = 0; st->Gamepad.bRightTrigger = 0; }
            }
        }
    }
    return r;
}

static int patchExport(HMODULE mod, const char *name, void *hook, void **orig) {
    BYTE *base = (BYTE *)mod;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_DATA_DIRECTORY dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!dd.VirtualAddress) return 0;
    IMAGE_EXPORT_DIRECTORY *ed = (IMAGE_EXPORT_DIRECTORY *)(base + dd.VirtualAddress);
    DWORD *funcs = (DWORD *)(base + ed->AddressOfFunctions);
    DWORD *names = (DWORD *)(base + ed->AddressOfNames);
    WORD *ords = (WORD *)(base + ed->AddressOfNameOrdinals);
    for (DWORD i = 0; i < ed->NumberOfNames; i++) {
        if (lstrcmpA((char *)(base + names[i]), name) == 0) {
            DWORD *slot = &funcs[ords[i]], old;
            *orig = base + *slot;
            if (!VirtualProtect(slot, 4, PAGE_READWRITE, &old)) return 0;
            *slot = (DWORD)((BYTE *)hook - base);
            VirtualProtect(slot, 4, old, &old);
            return 1;
        }
    }
    return 0;
}

static int patchOrdinal(HMODULE mod, WORD ordinal, void *hook, void **orig) {
    BYTE *base = (BYTE *)mod;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_DATA_DIRECTORY dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!dd.VirtualAddress) return 0;
    IMAGE_EXPORT_DIRECTORY *ed = (IMAGE_EXPORT_DIRECTORY *)(base + dd.VirtualAddress);
    DWORD i = ordinal - ed->Base, old;
    if (ordinal < ed->Base || i >= ed->NumberOfFunctions) return 0;
    DWORD *slot = (DWORD *)(base + ed->AddressOfFunctions) + i;
    if (!*slot) return 0;
    *orig = base + *slot;
    if (!VirtualProtect(slot, 4, PAGE_READWRITE, &old)) return 0;
    *slot = (DWORD)((BYTE *)hook - base);
    VirtualProtect(slot, 4, old, &old);
    return 1;
}

static int patchImports(HMODULE mod, void *real, void *hook) {
    int done = 0;
    if (!mod || !real) return 0;
    BYTE *base = (BYTE *)mod;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_DATA_DIRECTORY dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dd.VirtualAddress) return 0;
    for (IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(base + dd.VirtualAddress); d->Name; d++) {
        for (void **t = (void **)(base + d->FirstThunk); *t; t++) {
            if (*t == real) {
                DWORD old;
                VirtualProtect(t, sizeof(void *), PAGE_READWRITE, &old);
                *t = hook;
                VirtualProtect(t, sizeof(void *), old, &old);
                done++;
            }
        }
    }
    return done;
}

/* make sure GInput's import points at us (covers load-order/bound-import cases); poll if all else fails */
static DWORD WINAPI watcher(LPVOID p) {
    (void)p;
    for (int i = 0; i < 80 && !hookCalls; i++) {
        if (patchImports(GetModuleHandleA("GInputVC.asi"), (void *)realGetState, (void *)hookGetState))
            logline("patched GInput import");
        Sleep(250);
    }
    if (hookCalls) return 0;
    logline("hook not used, polling fallback (no highlight)");
    if (!realGetState) return 0;
    for (;;) {
        PADSTATE st;
        if (realGetState(0, &st) == ERROR_SUCCESS) process(st.Gamepad.wButtons, 0);
        else releasePending(0);
        Sleep(15);
    }
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        DWORD n = GetModuleFileNameA(inst, logpath, MAX_PATH - 16);
        while (n && logpath[n - 1] != '\\') n--;
        lstrcpyA(logpath + n, "CheatPad.log");
        logline("CheatPad v4 started");
        HMODULE x = LoadLibraryA("xinput1_3.dll");
        if (x && patchExport(x, "XInputGetState", (void *)hookGetState, (void **)&realGetState)) {
            logline("export hooked");
            patchImports(GetModuleHandleA("GInputVC.asi"), (void *)realGetState, (void *)hookGetState);
            if (patchOrdinal(x, 100, (void *)hookGetStateEx, (void **)&realGetStateEx)) logline("ordinal 100 hooked");
        } else {
            logline("export hook failed");
            if (x) realGetState = (XInputGetState_t)GetProcAddress(x, "XInputGetState");
        }
        CreateThread(NULL, 0, watcher, NULL, 0, NULL);
    }
    return TRUE;
}
