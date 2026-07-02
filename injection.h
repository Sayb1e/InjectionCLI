#pragma once

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif
    typedef BOOL(*InjectionFunc)(DWORD, LPCSTR);

    void register_injector(const char* name, InjectionFunc func);
    InjectionFunc get_injector(const char* name);
    void list_injectors(void);
    void register_all_injectors(void);

#ifdef __cplusplus
}
#endif