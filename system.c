//-----------------------------------------------------------------------------
// C implementation of a Forth interpreter
// Copyright (c) Paulo Custodio, 2020-2026
// License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
//-----------------------------------------------------------------------------

#include "system.h"
#include "utils.h"
#include <float.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <time.h>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
#endif

#ifdef _WIN32
static HANDLE hStdin = NULL;
#endif

void init_console_input() {
#ifdef _WIN32
    // create a console input handle to read the keyboard input
    if (!hStdin) {
        hStdin = GetStdHandle(STD_INPUT_HANDLE);
        if (hStdin == INVALID_HANDLE_VALUE) {
            fputs("Failed to get console input handle", stderr);
            exit(EXIT_FAILURE);
        }
    }
#endif
}

void init_console_output() {
#ifdef _WIN32
    // enable ANSI escape sequences on Windows 10 and later
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    if (hOut != INVALID_HANDLE_VALUE &&
            GetConsoleMode(hOut, &dwMode)) {
        SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
#endif
}

// Pack key_code and modifiers into a 32-bit ekey
uint32_t pack_ekey(uint32_t key_code, uint32_t modifiers) {
    return (modifiers & 0xFF000000) | (key_code & 0x00FFFFFF);
}

// Unpack ekey into key_code and modifiers
void unpack_ekey(uint32_t ekey, uint32_t* key_code, uint32_t* modifiers) {
    *modifiers = ekey & 0xFF000000;
    *key_code = ekey & 0x00FFFFFF;
}

// Check if key_code is printable ASCII
bool is_printable_char(uint32_t key_code) {
    return key_code >= 32 && key_code <= 126;
}

// ekey_to_char: returns character code or 0
uint32_t ekey_to_char(uint32_t ekey) {
    uint32_t key_code, modifiers;
    unpack_ekey(ekey, &key_code, &modifiers);
    return is_printable_char(key_code) ? key_code : 0;
}

// ekey_to_fkey: returns full function key code with modifiers, or 0
uint32_t ekey_to_fkey(uint32_t ekey) {
    uint32_t key_code, modifiers;
    unpack_ekey(ekey, &key_code, &modifiers);
    return is_printable_char(key_code) ? 0 : ekey;
}

// Check if a key is available (non-blocking)
bool key_available() {
#ifdef _WIN32
    return _kbhit();
#else
    fd_set read_fds;
    struct timeval timeout = { 0, 0 }; // no wait

    FD_ZERO(&read_fds);
    FD_SET(STDIN_FILENO, &read_fds);

    return select(STDIN_FILENO + 1, &read_fds, NULL, NULL, &timeout) > 0;
#endif
}

// Platform-specific key reader
int get_key() {
#ifdef _WIN32
    while (true) {
        int ch = _getch();
        if (ch == 0 || ch == 224) {
            /*int special =*/ _getch();
        }
        else {
            return ch;
        }
    }
#else
    struct termios oldt, newt;
    char ch;
    tcgetattr(STDIN_FILENO, &oldt); // get current terminal attributes
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO); // disable canonical mode and echo
    tcsetattr(STDIN_FILENO, TCSANOW, &newt); // set new attributes
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt); // restore old attributes
    return ch;
#endif
}

// Platform-specific ekey reader
#ifdef _WIN32
static uint32_t map_virtual_key(WORD vk) {
    switch (vk) {
    case VK_F1:
        return KEY_F1;
    case VK_F2:
        return KEY_F2;
    case VK_F3:
        return KEY_F3;
    case VK_F4:
        return KEY_F4;
    case VK_F5:
        return KEY_F5;
    case VK_F6:
        return KEY_F6;
    case VK_F7:
        return KEY_F7;
    case VK_F8:
        return KEY_F8;
    case VK_F9:
        return KEY_F9;
    case VK_F10:
        return KEY_F10;
    case VK_F11:
        return KEY_F11;
    case VK_F12:
        return KEY_F12;
    case VK_LEFT:
        return KEY_LEFT;
    case VK_RIGHT:
        return KEY_RIGHT;
    case VK_UP:
        return KEY_UP;
    case VK_DOWN:
        return KEY_DOWN;
    case VK_HOME:
        return KEY_HOME;
    case VK_END:
        return KEY_END;
    case VK_PRIOR:
        return KEY_PRIOR;
    case VK_NEXT:
        return KEY_NEXT;
    case VK_INSERT:
        return KEY_INSERT;
    case VK_DELETE:
        return KEY_DELETE;
    default:
        return vk; // fallback to raw VK code
    }
}
#endif

uint32_t get_ekey() {
#ifdef _WIN32
    init_console_input();

    DWORD originalMode;
    GetConsoleMode(hStdin, &originalMode);

    // Switch to raw mode
    SetConsoleMode(hStdin, ENABLE_WINDOW_INPUT | ENABLE_MOUSE_INPUT);

    INPUT_RECORD input;
    DWORD eventsRead;

    while (true) {
        ReadConsoleInput(hStdin, &input, 1, &eventsRead);

        if (input.EventType == KEY_EVENT && input.Event.KeyEvent.bKeyDown) {
            KEY_EVENT_RECORD* key = &input.Event.KeyEvent;

            uint32_t key_code = map_virtual_key(key->wVirtualKeyCode);
            uint32_t modifiers = 0;

            if (key->dwControlKeyState & SHIFT_PRESSED) {
                modifiers |= KMOD_SHIFT;
            }
            if (key->dwControlKeyState & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)) modifiers
                |= KMOD_CTRL;
            if (key->dwControlKeyState & (LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED))   modifiers
                |= KMOD_ALT;

            // Restore cooked mode
            SetConsoleMode(hStdin, originalMode);

            return pack_ekey(key_code, modifiers);
        }
    }
#else
    uint32_t key_code = 0;
    uint32_t modifiers = 0;

    struct termios old_term, new_term;
    tcgetattr(STDIN_FILENO, &old_term);
    new_term = old_term;
    new_term.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &new_term);

    char buf[16] = { 0 };
    int len = read(STDIN_FILENO, buf, sizeof(buf));
    tcsetattr(STDIN_FILENO, TCSANOW, &old_term);

    if (len == 1) {
        key_code = buf[0]; // regular key
    }
    else if (buf[0] == '\033' && buf[1] == '[') {
        int i = 2;
        int param1 = 0, param2 = 0;

        // Parse first numeric parameter
        while (i < len && buf[i] >= '0' && buf[i] <= '9') {
            param1 = param1 * 10 + (buf[i] - '0');
            i++;
        }

        if (buf[i] == ';') {
            i++;
            // Parse second numeric parameter (modifier)
            while (i < len && buf[i] >= '0' && buf[i] <= '9') {
                param2 = param2 * 10 + (buf[i] - '0');
                i++;
            }
        }

        char final = buf[i];
        switch (final) {
        case 'A':
            key_code = KEY_UP;
            break;
        case 'B':
            key_code = KEY_DOWN;
            break;
        case 'D':
            key_code = KEY_LEFT;
            break;
        case 'C':
            key_code = KEY_RIGHT;
            break;
        case 'H':
            key_code = KEY_HOME;
            break;
        case 'F':
            key_code = KEY_END;
            break;
        case '~':
            switch (param1) {
            case 2:
                key_code = KEY_INSERT;
                break;
            case 3:
                key_code = KEY_DELETE;
                break;
            case 5:
                key_code = KEY_PRIOR;
                break;
            case 6:
                key_code = KEY_NEXT;
                break;
            case 11:
                key_code = KEY_F1;
                break;
            case 12:
                key_code = KEY_F2;
                break;
            case 13:
                key_code = KEY_F3;
                break;
            case 14:
                key_code = KEY_F4;
                break;
            case 15:
                key_code = KEY_F5;
                break;
            case 17:
                key_code = KEY_F6;
                break;
            case 18:
                key_code = KEY_F7;
                break;
            case 19:
                key_code = KEY_F8;
                break;
            case 20:
                key_code = KEY_F9;
                break;
            case 21:
                key_code = KEY_F10;
                break;
            case 23:
                key_code = KEY_F11;
                break;
            case 24:
                key_code = KEY_F12;
                break;
            }
            break;
        }

        // Modifier mapping based on xterm conventions
        switch (param2) {
        case 2:
            modifiers |= KMOD_SHIFT;
            break;
        case 3:
            modifiers |= KMOD_ALT;
            break;
        case 4:
            modifiers |= KMOD_SHIFT | KMOD_ALT;
            break;
        case 5:
            modifiers |= KMOD_CTRL;
            break;
        case 6:
            modifiers |= KMOD_SHIFT | KMOD_CTRL;
            break;
        case 7:
            modifiers |= KMOD_ALT | KMOD_CTRL;
            break;
        case 8:
            modifiers |= KMOD_SHIFT | KMOD_ALT | KMOD_CTRL;
            break;
        }
    }

    return pack_ekey(key_code, modifiers);
#endif
}

void print_char(char c) {
    putchar(c);
}

void print_string(const char* str, int len) {
    printf("%.*s", len, str);
}

void print_fmt(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
}

void f_at_xy(int x, int y) {
    printf("\033[%d;%dH", y + 1, x + 1);
}

void f_page(void) {
    printf("\033[2J\033[H");
}

void f_ms(int milliseconds) {
    if (milliseconds <= 0) {
        return;
    }
#ifdef _WIN32
    Sleep(milliseconds);
#else
    struct timespec ts;
    ts.tv_sec = milliseconds / 1000;
    ts.tv_nsec = (milliseconds % 1000) * 1000000L;

    while (nanosleep(&ts, &ts) == -1 && errno == EINTR) {
        // Retry remaining time if interrupted
    }
#endif
}

void f_time_date(int* year, int* mon, int* mday, int* hour, int* min,
                 int* sec) {
    time_t now = time(NULL);
    struct tm local = *localtime(&now);
    if (year) {
        *year = local.tm_year + 1900;
    }
    if (mon) {
        *mon = local.tm_mon + 1;
    }
    if (mday) {
        *mday = local.tm_mday;
    }
    if (hour) {
        *hour = local.tm_hour;
    }
    if (min) {
        *min = local.tm_min;
    }
    if (sec) {
        *sec = local.tm_sec;
    }
}

void f_dump(const char* data, int addr, int size) {
    int addr_lo = addr & ~15;
    int addr_hi = (addr + size + 15) & ~15;
    for (int p = addr_lo; p < addr_hi; p += 16) {
        printf("\n%08x  ", p);
        for (int i = 0; i < 16; ++i) {
            int offset = p + i - addr;
            if (offset >= 0 && offset < size) {
                printf("%02x ", (unsigned char)data[offset]);
            }
            else {
                printf("   ");
            }
        }
        printf(" ");
        for (int i = 0; i < 16; ++i) {
            int offset = p + i - addr;
            if (offset >= 0 && offset < size) {
                unsigned char c = (unsigned char)data[offset];
                printf("%c", is_printable(c) ? c : '.');
            }
            else {
                printf(" ");
            }
        }
    }
    printf("\n");
}
