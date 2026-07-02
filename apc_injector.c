#include "apc_injector.h"
#include "injection.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <tlhelp32.h>
#include "color_output.h"

static BOOL ApcInject(DWORD dwPid, LPCSTR DllPath) {
    colored_printf(COLOR_INFO, "[*] APC Injection target PID: %lu\n", dwPid);
    colored_printf(COLOR_INFO, "[*] DLL Path: %s\n", DllPath);


    colored_printf(COLOR_INFO, "[*] Opening process PID %lu...\n", dwPid);
    HANDLE hProcess = OpenProcess(
        PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_QUERY_INFORMATION,
        FALSE, dwPid);
    if (hProcess == NULL) {
        colored_printf(COLOR_ERROR, "[!] OpenProcess failed, error: %lu\n", GetLastError());
        return FALSE;
    }
    colored_printf(COLOR_SUCCESS, "[+] Process opened successfully.\n");

    colored_printf(COLOR_INFO, "[*] Getting LoadLibraryA address...\n");
    HMODULE hKernel32 = GetModuleHandleA("kernel32.dll");
    if (hKernel32 == NULL) {
        colored_printf(COLOR_ERROR, "[!] GetModuleHandle failed, error: %lu\n", GetLastError());
        CloseHandle(hProcess);
        return FALSE;
    }
    PAPCFUNC pfnLoadLibraryA = (PAPCFUNC)GetProcAddress(hKernel32, "LoadLibraryA");
    if (pfnLoadLibraryA == NULL) {
        colored_printf(COLOR_ERROR, "[!] GetProcAddress failed\n");
        CloseHandle(hProcess);
        return FALSE;
    }
    colored_printf(COLOR_SUCCESS, "[+] LoadLibraryA address: %p\n", pfnLoadLibraryA);


    SIZE_T szPath = strlen(DllPath) + 1;
    colored_printf(COLOR_INFO, "[*] Allocating %zu bytes in target process...\n", szPath);
    LPVOID pRemoteBuf = VirtualAllocEx(hProcess, NULL, szPath,
        MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (pRemoteBuf == NULL) {
        colored_printf(COLOR_ERROR, "[!] VirtualAllocEx failed, error: %lu\n", GetLastError());
        CloseHandle(hProcess);
        return FALSE;
    }
    colored_printf(COLOR_SUCCESS, "[+] Memory allocated at %p\n", pRemoteBuf);

    colored_printf(COLOR_INFO, "[*] Writing DLL path to remote memory...\n");
    if (!WriteProcessMemory(hProcess, pRemoteBuf, DllPath, szPath, NULL)) {
        colored_printf(COLOR_ERROR, "[!] WriteProcessMemory failed, error: %lu\n", GetLastError());
        VirtualFreeEx(hProcess, pRemoteBuf, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return FALSE;
    }
    colored_printf(COLOR_SUCCESS, "[+] DLL path written successfully.\n");

    colored_printf(COLOR_INFO, "[*] Enumerating threads of target process...\n");
    DWORD dwQueued = 0;
    DWORD dwFailed = 0;

    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        colored_printf(COLOR_ERROR, "[!] CreateToolhelp32Snapshot failed, error: %lu\n", GetLastError());
        VirtualFreeEx(hProcess, pRemoteBuf, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return FALSE;
    }

    THREADENTRY32 te = { sizeof(THREADENTRY32) };
    if (Thread32First(hSnapshot, &te)) {
        do {
            if (te.th32OwnerProcessID != dwPid)
                continue;

            colored_printf(COLOR_INFO, "[*] Attempting thread %lu...\n", te.th32ThreadID);

            HANDLE hThread = OpenThread(THREAD_SET_CONTEXT, FALSE, te.th32ThreadID);
            if (hThread == NULL) {
                colored_printf(COLOR_WARNING, "[!] OpenThread(%lu) failed, error: %lu, skip..\n", te.th32ThreadID, GetLastError());
                dwFailed++;
                continue;
            }

            if (!QueueUserAPC(pfnLoadLibraryA, hThread, (ULONG_PTR)pRemoteBuf)) {
                colored_printf(COLOR_ERROR, "[!] QueueUserAPC(%lu) failed, error: %lu\n", te.th32ThreadID, GetLastError());
                dwFailed++;
            }
            else {
                colored_printf(COLOR_SUCCESS, "[+] APC successfully queued to thread %lu\n", te.th32ThreadID);
                dwQueued++;
            }

            CloseHandle(hThread);
        } while (Thread32Next(hSnapshot, &te));
    }

    CloseHandle(hSnapshot);

    colored_printf(COLOR_INFO, "[*] Queued: %lu, Failed: %lu\n", dwQueued, dwFailed);

    if (dwQueued == 0) {
        colored_printf(COLOR_ERROR, "[!] No threads were queued, cleaning up...\n");
        VirtualFreeEx(hProcess, pRemoteBuf, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return FALSE;
    }

    colored_printf(COLOR_SUCCESS, "[+] APC injection succeeded (APCs queued to %lu threads).\n", dwQueued);
    CloseHandle(hProcess);
    return TRUE;
}

void register_apc_injector(void) {
    register_injector("apc", ApcInject);
}