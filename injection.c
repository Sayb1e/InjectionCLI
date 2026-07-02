#include "injection.h"
typedef InjectionFunc TestFunc;
#include <stdio.h>
#include <string.h>
#include "color_output.h"

#define MAX_INJECTORS 10

typedef struct {
    const char* name;
    InjectionFunc func;
} InjectorEntry;

static InjectorEntry g_injectors[MAX_INJECTORS];
static int g_injector_count = 0;

void register_injector(const char* name, InjectionFunc func) {
    if (g_injector_count >= MAX_INJECTORS) {
        printf("[!] Injector register full (%d max)\n", MAX_INJECTORS);
        return;
    }
    g_injectors[g_injector_count].name = name;
    g_injectors[g_injector_count].func = func;
    g_injector_count++;
    printf("[+] Injector '%s' registered.\n", name);
}

InjectionFunc get_injector(const char* name) {
    for (int i = 0; i < g_injector_count; i++) {
        if (strcmp(g_injectors[i].name, name) == 0)
            return g_injectors[i].func;
    }
    return NULL;
}

void list_injectors(void) {
    if (g_injector_count == 0) {
        colored_printf(COLOR_INFO, "    (no injectors registered)\n");
        return;
    }
    for (int i = 0; i < g_injector_count; i++) {
        colored_printf(COLOR_INFO, "    [%d] %s\n", i + 1, g_injectors[i].name);
    }
}
