#include <stdio.h>

#include <windows.h>
#include <winternl.h>//InitializeObjectAttributes
#pragma comment(lib,"ntdll.lib")//RtlInitUnicodeString, NtCreateFile, NtClose
//wcscat_s є в експорті ntdll.dll але з такими налаштуваннями проекту
// завантажується ucrtbase.dll

extern "C" ULONG RtlNtStatusToDosErrorNoTeb(NTSTATUS status);
/*
Отримання рядка з текстом за кодом NTSTATUS
RtlNtStatusToDosErrorNoTeb convert an NTSTATUS code to a Win32 error code.
RETURNS Win32  error  code, or ERROR_MR_MID_NOT_FOUND if there is no mapping defined.
*/
ULONG GetNtStatusStringW(NTSTATUS Status, PWSTR DstStr, DWORD DstStrSizeInChars)
{
//TODO: RtlNtStatusToDosError -> RtlFindMessage -> RtlFormatMessage
	return FormatMessageW(
        FORMAT_MESSAGE_FROM_SYSTEM |
        FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL, RtlNtStatusToDosErrorNoTeb(Status), LANG_SYSTEM_DEFAULT,
        DstStr, DstStrSizeInChars, nullptr);
}

int wmain(int argc, wchar_t** argv)
{
    WCHAR                       fileNameBuf[MAX_PATH+4] = L"\\??\\D:\\\0";
    HANDLE                      ntFile = 0;
    IO_STATUS_BLOCK     ioStatus = { 0 };
    UNICODE_STRING      fileName = { 0 };
    OBJECT_ATTRIBUTES objAttr = { 0 };

    wcscat_s(fileNameBuf, _countof(fileNameBuf), argv[1]);
    RtlInitUnicodeString(&fileName, fileNameBuf);
    InitializeObjectAttributes(&objAttr, &fileName, OBJ_CASE_INSENSITIVE, 0, 0);
    NTSTATUS ntstatus = NtCreateFile(&ntFile, GENERIC_READ | GENERIC_WRITE,
        &objAttr, &ioStatus, 0, FILE_ATTRIBUTE_NORMAL,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        FILE_OVERWRITE_IF, FILE_NON_DIRECTORY_FILE, 0, 0);
    if ( NT_SUCCESS(ntstatus) )
            NtClose(ntFile);
    
     if( GetNtStatusStringW(ntstatus, fileNameBuf, _countof(fileNameBuf)) )
        wprintf_s(L"%ws", fileNameBuf);

    return NT_SUCCESS(ntstatus) ? 0 : 1;
}
