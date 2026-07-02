#include "color_output.h"
#include <stdio.h>
#include <stdarg.h>

static HANDLE hConsole = NULL;

static HANDLE get_console_handle(void) {
    if (hConsole == NULL) {
        hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    }
    return hConsole;
}

void set_console_color(ColorType type) {
    HANDLE h = get_console_handle();
    if (h == INVALID_HANDLE_VALUE) return;

    WORD attr = 0;
    switch (type) {
    case COLOR_INFO:       attr = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
    case COLOR_SUCCESS:    attr = FOREGROUND_GREEN | FOREGROUND_INTENSITY; break;
    case COLOR_WARNING:    attr = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY; break; // 黄色
    case COLOR_ERROR:      attr = FOREGROUND_RED | FOREGROUND_INTENSITY; break;
    case COLOR_PROMPT:     attr = FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_INTENSITY; break; // 青色
    case COLOR_DEFAULT:
    default:               attr = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE; break; // 默认白
    }
    SetConsoleTextAttribute(h, attr);
}

void reset_console_color(void) {
    set_console_color(COLOR_DEFAULT);
}


int colored_printf(ColorType type, const char* format, ...) {
    set_console_color(type);
    va_list args;
    va_start(args, format);
    int ret = vprintf(format, args);
    va_end(args);
    reset_console_color();
    return ret;
}