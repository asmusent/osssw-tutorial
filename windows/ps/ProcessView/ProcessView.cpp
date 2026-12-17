#include <stdio.h>
#include <stdlib.h>
#include <locale>

#include <windows.h>
#include <tlhelp32.h>

static void PrintErrorMessageW(_In_ DWORD ErrorCode, _In_opt_z_ LPCWSTR Comment)
{
    LPVOID	messageBuffer = nullptr;
    if( !FormatMessageW(
                        FORMAT_MESSAGE_ALLOCATE_BUFFER |
                        FORMAT_MESSAGE_FROM_SYSTEM |
                        FORMAT_MESSAGE_IGNORE_INSERTS,
                        NULL, ErrorCode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                        (LPWSTR)&messageBuffer, 0, nullptr) )
    
    {
        wprintf_s(L"Can't format message from error code = 0x%0X. ErrorCode=%d.", ErrorCode, GetLastError());
        return;
    }
    
    if ( Comment )
        wprintf_s(L"\n%ws\nError code = 0x%0X (%d) : %ws",
            Comment, ErrorCode, ErrorCode, (LPWSTR)messageBuffer);
    else
        wprintf_s(L"\nError code = 0x%0X (%d) : %ws",
            ErrorCode, ErrorCode, (LPWSTR)messageBuffer);
    
    LocalFree(messageBuffer);
    
    return;
}

HANDLE gSnapshot = nullptr;  //the global variable is used by the CtrlHandler function
BOOL CtrlHandler(DWORD /*CtrlType*/)
{
    if ( gSnapshot )
    	CloseHandle(gSnapshot);

    ExitProcess(0);
}

int wmain(int argc, wchar_t** argv)
{
	SetConsoleCtrlHandler((PHANDLER_ROUTINE)CtrlHandler, TRUE);
	SetConsoleOutputCP(65001); 
	SetConsoleCP(65001);
    SetConsoleTitleW(L"Process Viewer");

    while (TRUE)
    {
        system("cls");
        gSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (INVALID_HANDLE_VALUE == gSnapshot)
        {
            PrintErrorMessageW(GetLastError(), L"\nUnable to create snapshot of processes.");
            system("pause");
            return 1;
        }

        PROCESSENTRY32     processInfo = {0};
        processInfo.dwSize = sizeof(PROCESSENTRY32);

        if (!Process32First(gSnapshot, &processInfo))
        {
            PrintErrorMessageW(GetLastError(), L"Unable to get information of the process.");
            CloseHandle(gSnapshot);
            system("pause");
            return 2;
        }
        /*
        typedef struct tagPROCESSENTRY32W
        {
            DWORD   dwSize; sizeof(PROCESSENTRY32W)
            DWORD   cntUsage;
            DWORD   th32ProcessID;              
            ULONG_PTR th32DefaultHeapID;
            DWORD   th32ModuleID;              
            DWORD   cntThreads;
            DWORD   th32ParentProcessID;    
            LONG    pcPriClassBase;               
            DWORD   dwFlags;
            WCHAR   szExeFile[MAX_PATH];   
        } PROCESSENTRY32W;
        typedef PROCESSENTRY32W *  PPROCESSENTRY32W;
        typedef PROCESSENTRY32W *  LPPROCESSENTRY32W;
        */
        wprintf_s(L"%5ws %8ws %9ws %11ws\n",
            L"PID", L"Threads", L"Priority", L"Image name");

        do
        {
            wprintf_s(L"%5d %5d %9d\t%ws\n",
                processInfo.th32ProcessID,
                processInfo.cntThreads,
                processInfo.pcPriClassBase,
                processInfo.szExeFile);
        } while (Process32Next(gSnapshot, &processInfo));

        CloseHandle(gSnapshot);
        wprintf_s(L"\nPress Ctrl-C to exit");
        Sleep(5000);
    }
}
