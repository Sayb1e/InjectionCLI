#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <windows.h>
#include "injection.h"
#include "process_util.h"
#include "classic_injector.h"
#include "apc_injector.h"
#include "earlybird_injector.h"   
#include "color_output.h"

void print_help_interactive(void);
int  do_inject(int argc, char* argv[]);
int  do_list(void);
void trim(char* str);
int run_command_line_mode(int argc, char* argv[]);

void register_all_injectors(void) {
    register_classic_injector();
    register_apc_injector();
}

int main(int argc, char* argv[]) {
    register_all_injectors();

    if (argc > 1) {
        return run_command_line_mode(argc, argv);
    }

    colored_printf(COLOR_INFO, "InjectionCLI Interactive Mode\n");
    colored_printf(COLOR_INFO, "Type 'help' or '?' for available commands.\n\n");

    colored_printf(COLOR_PROMPT, "InjectionCLI> ");
    char line[512];
    while (fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\n")] = '\0';
        trim(line);

        if (strlen(line) == 0) {
            colored_printf(COLOR_PROMPT, "InjectionCLI> ");
            continue;
        }

        char* args[20];
        int nargs = 0;
        char* token = strtok(line, " ");
        while (token != NULL && nargs < 20) {
            args[nargs++] = token;
            token = strtok(NULL, " ");
        }

        if (strcmp(args[0], "exit") == 0 || strcmp(args[0], "quit") == 0) {
            colored_printf(COLOR_SUCCESS, "[+] Bye.\n");
            break;
        }
        else if (strcmp(args[0], "help") == 0 || strcmp(args[0], "?") == 0) {
            print_help_interactive();
        }
        else if (strcmp(args[0], "list") == 0) {

            if (nargs > 1) {
                //list_processes_by_keyword(args[1]);
            }
            else {
                do_list();
            }
        }
        else if (strcmp(args[0], "inject") == 0) {
            do_inject(nargs, args);
        }
        else if (strcmp(args[0], "create") == 0) {
            if (nargs < 3) {
                colored_printf(COLOR_ERROR, "[!] Usage: create <PROCESS_PATH> -d <DLL_PATH>\n");
            }
            else {
                char processPath[MAX_PATH] = { 0 };
                char dllPath[MAX_PATH] = { 0 };
                for (int i = 1; i < nargs; i++) {
                    if (strcmp(args[i], "-d") == 0 && i + 1 < nargs) {
                        strncpy(dllPath, args[++i], MAX_PATH - 1);
                    }
                    else {
                        if (processPath[0] == '\0') {
                            strncpy(processPath, args[i], MAX_PATH - 1);
                        }
                    }
                }
                if (processPath[0] && dllPath[0]) {
                    EarlyBirdInject(processPath, dllPath);
                }
                else {
                    colored_printf(COLOR_ERROR, "[!] Missing process path or DLL path.\n");
                }
            }
        }
        else {
            colored_printf(COLOR_ERROR, "[!] Unknown command: %s. Enter 'help' for list.\n", args[0]);
        }

        colored_printf(COLOR_PROMPT, "InjectionCLI> ");
    }

    return 0;
}

int run_command_line_mode(int argc, char* argv[]) {
    DWORD pid = 0;
    char dllPath[MAX_PATH] = { 0 };
    char method[32] = "classic";
    BOOL hasPid = FALSE;
    BOOL hasDll = FALSE;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--pid") == 0 && i + 1 < argc) {
            pid = (DWORD)atol(argv[++i]);
            hasPid = TRUE;
        }
        else if (strcmp(argv[i], "--name") == 0 && i + 1 < argc) {
            const char* name = argv[++i];
            pid = find_process_by_name(name);
            if (pid == 0) {
                colored_printf(COLOR_ERROR, "[!] Process '%s' not found.\n", name);
                return 1;
            }
            hasPid = TRUE;
        }
        else if (strcmp(argv[i], "--dll") == 0 && i + 1 < argc) {
            strncpy(dllPath, argv[++i], MAX_PATH - 1);
            dllPath[MAX_PATH - 1] = '\0';
            hasDll = TRUE;
        }
        else if (strcmp(argv[i], "--method") == 0 && i + 1 < argc) {
            strncpy(method, argv[++i], sizeof(method) - 1);
            method[sizeof(method) - 1] = '\0';
        }
        else if (strcmp(argv[i], "--list") == 0) {
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                //list_processes_by_keyword(argv[++i]);
            }
            else {
                return do_list();
            }
            return 0;
        }
        else if (strcmp(argv[i], "--create") == 0 && i + 2 < argc) {
            const char* processPath = argv[++i];
            const char* dllPath = argv[++i];
            BOOL success = EarlyBirdInject(processPath, dllPath);
            return success ? 0 : 1;
        }
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            colored_printf(COLOR_INFO, "\n[!] Inject into existing process:\n");
            colored_printf(COLOR_INFO, "  InjectionCLI.exe --pid <PID> --dll <DLL_PATH> [--method <method>]\n");
            colored_printf(COLOR_INFO, "  InjectionCLI.exe --name <PROCESS_NAME> --dll <DLL_PATH> [--method <method>]\n");
            colored_printf(COLOR_INFO, "\n[+] Available injection methods:\n");
            list_injectors();
            colored_printf(COLOR_INFO, "\n[!] Create process and inject (Early Bird):\n");
            colored_printf(COLOR_INFO, "  InjectionCLI.exe --create <PROCESS_PATH> <DLL_PATH>\n");
            colored_printf(COLOR_INFO, "\n[*] Other commands:\n");
            colored_printf(COLOR_INFO, "  InjectionCLI.exe --list [keyword]    (filter with optional keyword)\n");
            colored_printf(COLOR_INFO, "  InjectionCLI.exe                     (interactive mode)\n");
            return 0;
        }
        else {
            colored_printf(COLOR_ERROR, "[!] Unknown option: %s\n", argv[i]);
            colored_printf(COLOR_INFO, "    Use --help for usage.\n");
            return 1;
        }
    }

    if (!hasPid || !hasDll) {
        colored_printf(COLOR_ERROR, "[!] Both --pid/--name and --dll are required.\n");
        colored_printf(COLOR_INFO, "    Use --help for usage.\n");
        return 1;
    }

    InjectionFunc injector = get_injector(method);
    if (!injector) {
        colored_printf(COLOR_ERROR, "[!] Unknown method: %s\n", method);
        list_injectors();
        return 1;
    }

    colored_printf(COLOR_INFO, "[*] Injecting into PID %lu with method '%s'...\n", pid, method);
    BOOL success = injector(pid, dllPath);
    return success ? 0 : 1;
}

int do_inject(int argc, char* argv[]) {
    DWORD pid = 0;
    char dllPath[MAX_PATH] = { 0 };
    char method[32] = "classic";
    BOOL hasPid = FALSE;
    BOOL hasDll = FALSE;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            pid = (DWORD)atol(argv[++i]);
            hasPid = TRUE;
        }
        else if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            const char* name = argv[++i];
            pid = find_process_by_name(name);
            if (pid == 0) {
                colored_printf(COLOR_ERROR, "[!] Process '%s' not found.\n", name);
                return 1;
            }
            hasPid = TRUE;
        }
        else if (strcmp(argv[i], "-d") == 0 && i + 1 < argc) {
            strncpy(dllPath, argv[++i], MAX_PATH - 1);
            dllPath[MAX_PATH - 1] = '\0';
            hasDll = TRUE;
        }
        else if (strcmp(argv[i], "-m") == 0 && i + 1 < argc) {
            strncpy(method, argv[++i], sizeof(method) - 1);
            method[sizeof(method) - 1] = '\0';
        }
        else {
            colored_printf(COLOR_ERROR, "[!] Unknown option: %s\n", argv[i]);
            return 1;
        }
    }

    if (!hasPid || !hasDll) {
        colored_printf(COLOR_ERROR, "[!] Usage: inject -p <PID> -d <DLL_PATH> [-m method]\n");
        colored_printf(COLOR_ERROR, "       or: inject -n <PROCESS_NAME> -d <DLL_PATH> [-m method]\n");
        return 1;
    }

    InjectionFunc injector = get_injector(method);
    if (!injector) {
        colored_printf(COLOR_ERROR, "[!] Unknown method: %s\n", method);
        list_injectors();
        return 1;
    }

    BOOL success = injector(pid, dllPath);
    return success ? 0 : 1;
}

int do_list(void) {
    list_all_processes();
    return 0;
}

void print_help_interactive(void) {
    colored_printf(COLOR_INFO, "\n[!] Inject into existing process:\n");
    colored_printf(COLOR_INFO, "    inject -p <PID> -d <DLL_PATH> [-m method]   Inject by PID\n");
    colored_printf(COLOR_INFO, "    inject -n <PROCESS_NAME> -d <DLL_PATH> [-m method]   Inject by process name\n");

    colored_printf(COLOR_INFO, "\n[+] Available injection methods:\n");
    list_injectors();   


    colored_printf(COLOR_INFO, "\n[!] Create process and inject:\n");
    colored_printf(COLOR_INFO, "    create <PROCESS_PATH> -d <DLL_PATH>   \n");

    colored_printf(COLOR_INFO, "\n[+] Available injection methods:\n");
    colored_printf(COLOR_INFO, "    [1] earlybird\n");

    colored_printf(COLOR_INFO, "\n[*] Other commands:\n");
    colored_printf(COLOR_INFO, "    list [keyword]   - Show running processes (filter by keyword optional)\n");
    colored_printf(COLOR_INFO, "    help, ?          - Show this help\n");
    colored_printf(COLOR_INFO, "    exit, quit       - Exit the tool\n");
}

void trim(char* str) {
    if (!str || *str == '\0') return;

    char* end;
    while (isspace((unsigned char)*str)) str++;

    if (*str == 0) {
        *str = '\0';
        return;
    }

    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;

    end[1] = '\0';
}