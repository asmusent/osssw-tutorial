#include <windows.h>
#include <winternl.h>

typedef NTSTATUS(*ntdllCreateFile)
                                ( PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, 
                                    PIO_STATUS_BLOCK, PLARGE_INTEGER, ULONG, 
                                    ULONG, ULONG, ULONG, PVOID, ULONG );

typedef NTSTATUS(*ntdllCloseHandle)(HANDLE);

int wmain(int argc, wchar_t** argv)
{
    WCHAR                       fileNameBuf[MAX_PATH+4] = L"\\??\\D:\\\0";
    HANDLE                      ntFile = 0;
    IO_STATUS_BLOCK     ioStatus = { 0 };
    UNICODE_STRING      fileName = { 0 };
    OBJECT_ATTRIBUTES objAttr = { 0 };
    ntdllCreateFile             ntCreateFile = nullptr;
    ntdllCloseHandle         ntCloseHandle = nullptr;

    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if ( !( ntCreateFile = (ntdllCreateFile) GetProcAddress(ntdll, "NtCreateFile") ) )
        return 1;

    wcscat_s(fileNameBuf, _countof(fileNameBuf), argv[1]);
    //Власна реалізація RtlInitUnicodeString(&fileName, fileNameBuf);
    fileName.Length = sizeof(WCHAR) * (USHORT)wcsnlen_s(fileNameBuf,
                                                            sizeof(fileNameBuf) / sizeof(WCHAR));
    fileName.MaximumLength =  sizeof(fileNameBuf);
    fileName.Buffer = (PWSTR)&fileNameBuf;

    InitializeObjectAttributes(&objAttr, &fileName, OBJ_CASE_INSENSITIVE, 0, 0);

    NTSTATUS ntstatus = ntCreateFile(&ntFile, GENERIC_READ | GENERIC_WRITE,
        &objAttr, &ioStatus, 0, FILE_ATTRIBUTE_NORMAL,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        FILE_OVERWRITE_IF, FILE_NON_DIRECTORY_FILE, 0, 0);

    if ( NT_SUCCESS(ntstatus) )
    {
        if ( !( ntCloseHandle = (ntdllCloseHandle) GetProcAddress(ntdll, "NtClose") ) )
            ntCloseHandle(ntFile);
    }
    return NT_SUCCESS(ntstatus) ? 0 : 1;
}