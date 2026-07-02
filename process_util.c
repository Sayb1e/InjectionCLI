#include "process_util.h"
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <string.h>

DWORD find_process_by_name(const char* name) {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE) {
        return 0;
    }

    PROCESSENTRY32W pe;
    pe.dwSize = sizeof(PROCESSENTRY32W);
    if (Process32FirstW(hSnap, &pe)) {
        do {
            char exeName[MAX_PATH];
            WideCharToMultiByte(CP_ACP, 0, pe.szExeFile, -1, exeName, MAX_PATH, NULL, NULL);
            if (_stricmp(exeName, name) == 0) {
                CloseHandle(hSnap);
                return pe.th32ProcessID;
            }
        } while (Process32NextW(hSnap, &pe));
    }

    CloseHandle(hSnap);
    return 0;
}

void list_all_processes(void) {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE) {
        printf("Failed to create process snapshot.\n");
        return;
    }

    PROCESSENTRY32W pe;
    pe.dwSize = sizeof(PROCESSENTRY32W);
    if (Process32FirstW(hSnap, &pe)) {
        printf("PID\tProcess Name\n");
        printf("----------------\n");
        do {
            char exeName[MAX_PATH];
            WideCharToMultiByte(CP_ACP, 0, pe.szExeFile, -1, exeName, MAX_PATH, NULL, NULL);
            printf("%lu\t%s\n", pe.th32ProcessID, exeName);
        } while (Process32NextW(hSnap, &pe));
    }
    else {
        printf("No processes found.\n");
    }

    CloseHandle(hSnap);
}