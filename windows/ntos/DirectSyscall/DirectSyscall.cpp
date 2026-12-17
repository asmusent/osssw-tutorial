#include <windows.h>
#include <winternl.h>//IO_STATUS_BLOCK, OBJECT_ATTRIBUTES, ...

extern "C" NTSTATUS NtdllStub(ULONG SyscallID, ULONG ParameterCount, ...);

int wmain(int argc, wchar_t** argv)
{
/*
https://j00ru.vexillium.org/syscalls/nt/64/ (https://github.com/j00ru/windows-syscalls)
Windows Server 2022, 11 21H2, 11 22H2, 11 23H2, Server 23H2, 11 24H2, Server 2025, 11 25H2
Windows 10 1507, 1511, 1607, 1703, 1709, 1803, 1809, 1903, 1909, 2004, 20H2, 21H1, 21H2, 22H2
NtCreateFile - 0x0055 (NtClose - 0x000f)
!!!!!!!!!!!!!! ОДНАК !!!!!!!!!!!!!!!!!!
   Windows Vista        Windows 7     Windows 8.x
  SP0    SP1    SP2     SP0   SP1      8.0   8.1
0x0052 0x0052 0x0052  0x0052 0x0052  0x0053 0x0054
..............................................
 */
    WCHAR                       fileNameBuf[MAX_PATH + 4] = L"\\??\\D:\\\0";
    HANDLE                      ntFile = 0;
    IO_STATUS_BLOCK     ioStatus = { 0 };
    UNICODE_STRING      fileName = { 0 };
    OBJECT_ATTRIBUTES objAttr = { 0 };

    wcscat_s(fileNameBuf, _countof(fileNameBuf), argv[1]);
    fileName.Length = sizeof(WCHAR) * (USHORT) wcsnlen_s(fileNameBuf,
                                                                            sizeof(fileNameBuf) / sizeof(WCHAR));
    fileName.MaximumLength = sizeof(fileNameBuf);
    fileName.Buffer = (PWSTR) &fileNameBuf;

    InitializeObjectAttributes(&objAttr, &fileName, OBJ_CASE_INSENSITIVE, 0, 0);

    NTSTATUS ntstatus = NtdllStub(0x0055, 11, &ntFile, GENERIC_READ | GENERIC_WRITE,
        &objAttr, &ioStatus, 0, FILE_ATTRIBUTE_NORMAL,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        FILE_OVERWRITE_IF, FILE_NON_DIRECTORY_FILE, 0, 0);
    
    if ( NT_SUCCESS(ntstatus) )
        NtdllStub(0x000f, 1, ntFile);

    return NT_SUCCESS(ntstatus) ? 0 : 1;
}
