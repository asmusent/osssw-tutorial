#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <winternl.h>
#include "ZwProcessView.h"

void* gProcInfoBuf = nullptr;  //the global variable is used by the CtrlHandler function

BOOL CtrlHandler(DWORD /*CtrlType*/)
{
	if ( gProcInfoBuf )
		VirtualFree(gProcInfoBuf, 0, MEM_RELEASE);

	ExitProcess(STATUS_SUCCESS);
}

int wmain(int argc, wchar_t** argv)
{
	SetConsoleOutputCP(65001); 
	SetConsoleCP(65001);
	SetConsoleTitle(L"Process Viewer");
	system("cls");

	ULONG			procInfoBufSize = PAGE_SIZE;
	ULONG			tryCounter = 0;

	while (tryCounter < 5)
	{
		gProcInfoBuf = VirtualAlloc(NULL, procInfoBufSize, MEM_COMMIT, PAGE_READWRITE);
		if (!gProcInfoBuf)
		{
			tryCounter++;
			wprintf_s(L"VirtualAlloc failed to alloc %d bytes for process information. ErrorCode=%d\n",
				procInfoBufSize, GetLastError());
			
			continue;
		}

	
		NTSTATUS ntstatus = NtQuerySystemInformation(
											SystemProcessInformation,
											gProcInfoBuf,
											procInfoBufSize, 
											&procInfoBufSize);

		if (STATUS_INFO_LENGTH_MISMATCH == ntstatus)
		{
			VirtualFree(gProcInfoBuf, 0, MEM_RELEASE);
			tryCounter++;
			procInfoBufSize += tryCounter * PAGE_SIZE;
			continue;
		}
	
		if ( NT_SUCCESS(ntstatus) )
		{
			PSYSTEM_PROCESS_INFORMATION	procInfo = (SYSTEM_PROCESS_INFORMATION*)gProcInfoBuf;
			system("cls");
			wprintf_s(L"  PID\tPriority Threads Image name\n");
			do
			{
				wprintf_s(L"%6d\t%2d\t%4d\t%wZ\n",
					(ULONG) (ULONG_PTR) procInfo->UniqueProcessId,
					procInfo->BasePriority,
					procInfo->NumberOfThreads,
					&procInfo->ImageName);

				procInfo = (SYSTEM_PROCESS_INFORMATION*) ( ( (char*) procInfo ) + procInfo->NextEntryOffset );
			}
			while ( procInfo->NextEntryOffset );
			tryCounter = 0;
		}
		else
		{
			tryCounter++;
			wprintf_s(L"NtQuerySystemInformation failed with status = 0x%08X\n", ntstatus);
		}

		VirtualFree(gProcInfoBuf, 0, MEM_RELEASE);
		procInfoBufSize = PAGE_SIZE;

		wprintf_s(L"\nPress Ctrl-C to exit");
		Sleep(5000);
	}

	if ( gProcInfoBuf )
		VirtualFree(gProcInfoBuf, 0, MEM_RELEASE);
	
	return STATUS_SUCCESS;

}

