#include "pch.h"

static PVOID volatile  gOldIATFunctionEntry = nullptr;
static PVOID*           gOldIATFunctionEntryAddr = nullptr;

static VOID MessageBoxErrorMessage(
                            _In_ DWORD ErrorCode, 
                            _In_ LPCWSTR Comment)
{
    WCHAR msgBoxText[1024] = { 0 };
    SIZE_T commentLength = 0;
    if (S_OK != StringCbLength(Comment, _countof(msgBoxText) - 1, &commentLength))
    {
        MessageBox(NULL, L"Comment text too long", 
            NULL, MB_OK | MB_ICONERROR | MB_SYSTEMMODAL);
            return;
    }

    LPVOID	messageBuffer = nullptr;
    DWORD	messageSize = FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER |
        FORMAT_MESSAGE_FROM_SYSTEM |
        FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, ErrorCode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPWSTR)&messageBuffer, 0, nullptr);

    if (!messageSize)
    {
        MessageBox(NULL, L"Can't format error message", NULL,
            MB_OK | MB_ICONERROR | MB_SYSTEMMODAL);
        return;
    }

    StringCchCopyW(msgBoxText, _countof(msgBoxText), Comment);
    StringCchCatW(msgBoxText, _countof(msgBoxText),  (LPWSTR)messageBuffer);
    
    MessageBox(NULL, msgBoxText, NULL,
        MB_OK | MB_ICONERROR | MB_SYSTEMMODAL);

    LocalFree(messageBuffer);

    return;
}

_Must_inspect_result_
_Success_(return == 0)
DWORD ChangeIATFunctionEntry(  _In_ PVOID Destination,
                                                    _In_ PVOID Source)

{
    DWORD errorCode = ERROR_SUCCESS;
    DWORD oldProtect = 0; // PAGE_EXECUTE_READ (0x20) => PAGE_EXECUTE_READWRITE (0x40)
    if (VirtualProtect(Destination, sizeof(PVOID), 
                               PAGE_EXECUTE_READWRITE, &oldProtect))
    {
        InterlockedExchangePointer((PVOID*)(Destination), Source);
    }
    else
    {
        errorCode = GetLastError();
        MessageBoxErrorMessage(errorCode, 
            L"Function VirtualProtect failed to remove the memory "
            "write protection attributes :\n");
        return errorCode;
    }
    
    if (!VirtualProtect(Destination, sizeof(PVOID), oldProtect, &oldProtect))
    {
        MessageBoxErrorMessage(GetLastError(), 
            L"Function VirtualProtect was unable to restore the previous "
            "memory protection attributes. :\n");
    }

    return ERROR_SUCCESS;
}

typedef int (WINAPI* FuncMessageBoxWType)(
    HWND         hWnd,
    LPCWSTR     lpText,
    LPCWSTR     lpCaption,
    UINT            uType);

static int OriginalMessageBoxW(
    HWND    hWnd,
    LPCWSTR lpText,
    LPCWSTR lpCaption,
    UINT    uType)
{
    return ((FuncMessageBoxWType)gOldIATFunctionEntry)(
                hWnd, lpText, lpCaption, uType);
}

extern "C"
int APIENTRY NewMessageBoxW(
                                                HWND    hWnd,
                                                LPCWSTR lpText,
                                                LPCWSTR lpCaption,
                                                UINT    uType)
{
    return OriginalMessageBoxW(hWnd, 
                    L"The MessageBox function has been hooked.",
                    lpCaption, uType);
}

static PVOID gNewIATFunctionEntry = &NewMessageBoxW;

_Must_inspect_result_
_Success_(return == TRUE)
static BOOL SetInterceptFunction(_In_ LPCSTR DllName, _In_ LPCSTR FuncName)
{
    HMODULE imageBase = GetModuleHandle(NULL);
    if (!imageBase)
    {
        MessageBoxErrorMessage(GetLastError(), L"GetModuleHandle fails.\n");
        return FALSE;
    }

    DWORD directoryEntryDataSize = 0;
    PIMAGE_IMPORT_DESCRIPTOR imageImport = 
           (PIMAGE_IMPORT_DESCRIPTOR)ImageDirectoryEntryToData(
                    imageBase, TRUE, 
                    IMAGE_DIRECTORY_ENTRY_IMPORT, 
                    &directoryEntryDataSize);

    if (!imageImport)
    {   
        MessageBoxErrorMessage(GetLastError(), L"ImageDirectoryEntryToData fails.\n");
        return FALSE;
    }

    CHAR   msgBoxText[MAX_PATH] = { 0 };
    __try
    {
        while (imageImport->Name)
        {
            if (!lstrcmpiA((CHAR*)((CHAR*)imageBase + imageImport->Name), DllName))
                break;
         
            imageImport++;
        }

        if (!imageImport->Name)
        {
            strcpy_s(msgBoxText, _countof(msgBoxText) - 1, DllName);
            strcat_s(msgBoxText, _countof(msgBoxText) - 1, " not found");

            MessageBoxA(NULL, msgBoxText,
                NULL, MB_OK | MB_ICONERROR | MB_SYSTEMMODAL);

			return FALSE;
        }

        if (!imageImport->OriginalFirstThunk)
        {
            MessageBox(NULL,
                L"OriginalFirstThunk in IMAGE_IMPORT_DESCRIPTOR is NULL",
                NULL, MB_OK | MB_ICONERROR | MB_SYSTEMMODAL);

            return FALSE;
        }

        PIMAGE_THUNK_DATA functionNames =
            (PIMAGE_THUNK_DATA)((CHAR*)imageBase + imageImport->OriginalFirstThunk);

        PIMAGE_THUNK_DATA functionAddress =
            (PIMAGE_THUNK_DATA)((CHAR*)imageBase + imageImport->FirstThunk);

        BOOL result = FALSE;

        while (functionNames->u1.AddressOfData)
        {
            if (!IMAGE_SNAP_BY_ORDINAL(functionNames->u1.Ordinal))
            {//Import by name
                PIMAGE_IMPORT_BY_NAME functionName =
                    (PIMAGE_IMPORT_BY_NAME)
                    ((CHAR*)imageBase + functionNames->u1.AddressOfData);

                if (!lstrcmpiA(LPSTR(functionName->Name), FuncName))
                {
                    result = TRUE;
                    break;
                }
            }
            functionNames++;
            functionAddress++;
        }

        if (!functionNames->u1.AddressOfData || !result)
        {
            strcpy_s(msgBoxText, _countof(msgBoxText) - 1, FuncName);
            strcat_s(msgBoxText, _countof(msgBoxText) - 1, " not found");

            MessageBoxA(NULL, msgBoxText,
                NULL, MB_OK | MB_ICONERROR | MB_SYSTEMMODAL);

            return FALSE;
        }

        InterlockedCompareExchangePointer(
            (volatile PVOID*)&gOldIATFunctionEntryAddr,
            (PVOID)(&functionAddress->u1.Function),
            nullptr);

        InterlockedExchangePointer(&gOldIATFunctionEntry, *gOldIATFunctionEntryAddr);

        DWORD changeIATError = ERROR_SUCCESS;
        if (ERROR_SUCCESS != (changeIATError = ChangeIATFunctionEntry(
            gOldIATFunctionEntryAddr,
            gNewIATFunctionEntry))
            )
        {
            MessageBoxErrorMessage(changeIATError, L"ChangeIATFunctionEntry fails.\n");
            return FALSE;
        }
    }
    __except(EXCEPTION_EXECUTE_HANDLER)
    {
        return FALSE;
    }

    return TRUE;
}

BOOL APIENTRY DllMain(HMODULE Module,
                                    DWORD  Reason,
                                    LPVOID Reserved
                     )
{
    switch (Reason)
    {
    case DLL_PROCESS_ATTACH:
        if (gOldIATFunctionEntry)
             return FALSE;

        if(!SetInterceptFunction("user32.dll", "MessageBoxW"))
        {
            MessageBoxW(NULL, L"SetInterceptFunction fails.",
                NULL, MB_OK | MB_ICONERROR | MB_SYSTEMMODAL);

            return FALSE;
        }
        break;
    case DLL_PROCESS_DETACH:
        if(gOldIATFunctionEntry)
        {
            ChangeIATFunctionEntry(gOldIATFunctionEntryAddr, gOldIATFunctionEntry);
        }
        break;
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
        break;
    }
    return TRUE;
}