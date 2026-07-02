#include "classic_injector.h"
#include "injection.h"      
#include <windows.h>
#include <stdio.h>
#include <string.h>     
#include "color_output.h"

static BOOL ClassicInject(DWORD pid, LPCSTR dllPath) {
    colored_printf(COLOR_INFO, "[*] Opening process PID %lu...\n", pid);

    HANDLE hProcess = OpenProcess(
        PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
        PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
        FALSE, pid);
    if (!hProcess) {
        colored_printf(COLOR_ERROR, "[!] OpenProcess failed, error: %lu\n", GetLastError());
        return FALSE;
    }
    colored_printf(COLOR_SUCCESS, "[+] Process opened successfully.\n");

    SIZE_T pathSize = strlen(dllPath) + 1;
    colored_printf(COLOR_INFO, "[*] Allocating %zu bytes in target process...\n", pathSize);

    LPVOID pRemoteMem = VirtualAllocEx(hProcess, NULL, pathSize,
        MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!pRemoteMem) {
        colored_printf(COLOR_ERROR, "[!] VirtualAllocEx failed, error: %lu\n", GetLastError());
        CloseHandle(hProcess);
        return FALSE;
    }
    colored_printf(COLOR_SUCCESS, "[+] Memory allocated at %p\n", pRemoteMem);

    colored_printf(COLOR_INFO, "[*] Writing DLL path to remote memory...\n");
    if (!WriteProcessMemory(hProcess, pRemoteMem, dllPath, pathSize, NULL)) {
        colored_printf(COLOR_ERROR, "[!] WriteProcessMemory failed, error: %lu\n", GetLastError());
        VirtualFreeEx(hProcess, pRemoteMem, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return FALSE;
    }
    colored_printf(COLOR_SUCCESS, "[+] DLL path written successfully.\n");

    colored_printf(COLOR_INFO, "[*] Getting LoadLibraryA address...\n");
    HMODULE hKernel32 = GetModuleHandleA("kernel32.dll");
    LPTHREAD_START_ROUTINE pLoadLibraryA =
        (LPTHREAD_START_ROUTINE)GetProcAddress(hKernel32, "LoadLibraryA");
    if (!pLoadLibraryA) {
        colored_printf(COLOR_ERROR, "[!] GetProcAddress(LoadLibraryA) failed\n");
        VirtualFreeEx(hProcess, pRemoteMem, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return FALSE;
    }
    colored_printf(COLOR_SUCCESS, "[+] LoadLibraryA address: %p\n", pLoadLibraryA);

    colored_printf(COLOR_INFO, "[*] Creating remote thread to load DLL...\n");
    HANDLE hThread = CreateRemoteThread(hProcess, NULL, 0,
        pLoadLibraryA, pRemoteMem, 0, NULL);
    if (!hThread) {
        colored_printf(COLOR_ERROR, "[!] CreateRemoteThread failed, error: %lu\n", GetLastError());
        VirtualFreeEx(hProcess, pRemoteMem, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return FALSE;
    }
    colored_printf(COLOR_INFO, "[*] Waiting for remote thread to finish...\n");

    WaitForSingleObject(hThread, INFINITE);
    colored_printf(COLOR_SUCCESS, "[+] Remote thread completed.\n");

    CloseHandle(hThread);
    VirtualFreeEx(hProcess, pRemoteMem, 0, MEM_RELEASE);
    CloseHandle(hProcess);

    colored_printf(COLOR_SUCCESS, "[+] Classic injection succeeded for PID %lu\n", pid);
    return TRUE;
}

void register_classic_injector(void) {
    register_injector("classic", ClassicInject);
}