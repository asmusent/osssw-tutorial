#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <wtsapi32.h>
#pragma comment(lib, "wtsapi32.lib")

int wmain(int argc, wchar_t** argv)
{
    DWORD level = 1;  // 1 = WTS_PROCESS_INFO_EX (розширена інформація)
    PWTS_PROCESS_INFO_EXW processInfo = NULL;
    DWORD count = 0;

    // Отримання інформації про всі процеси поточного сервера
    if ( !WTSEnumerateProcessesExW(
        WTS_CURRENT_SERVER_HANDLE,   // поточний сервер
        &level,                      // рівень деталізації
        WTS_ANY_SESSION,             // усі сесії
        (LPWSTR*) &processInfo,      // вихідний масив
        &count) )                     // кількість процесів
    {
        wprintf(L"WTSEnumerateProcessesExW failed. Error: %lu\n", GetLastError());
        return 1;
    }

    wprintf(L"%-7ws %-6ws %-10ws %ws\n",
        L"PID", L"Session", L"Threads", L"Process Name");
    for ( DWORD i = 0; i < count; i++ )
    {
           wprintf(L"%-8lu %-6lu %-10lu %ws\n",
            processInfo[i].ProcessId,
            processInfo[i].SessionId,
            processInfo[i].NumberOfThreads,
            processInfo[i].pProcessName ? processInfo[i].pProcessName : L"(unknown)");
    }
    WTSFreeMemoryEx(WTSTypeCloudAuthServerNonce, processInfo, count);
    return 0;
}