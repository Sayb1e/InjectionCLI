#pragma once
#include <windows.h>
typedef enum {
    COLOR_DEFAULT = 0,          
    COLOR_INFO,                
    COLOR_SUCCESS,             
    COLOR_WARNING,             
    COLOR_ERROR,                
    COLOR_PROMPT              
} ColorType;


void set_console_color(ColorType type);


void reset_console_color(void);


int colored_printf(ColorType type, const char* format, ...);