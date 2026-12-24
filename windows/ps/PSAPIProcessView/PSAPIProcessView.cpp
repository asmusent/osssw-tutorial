#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <psapi.h>
#include <shlwapi.h> //PathStripPath. 
#pragma comment(lib, "shlwapi.lib")

#ifndef PAGE_SIZE
#define PAGE_SIZE	(4096)
#endif //#ifndef PAGE_SIZE
//TODO Додати маніфест UAC
static BOOL SetCurrentProcessPrivilege(_In_ LPCTSTR privilege)
{
	HANDLE					token = NULL;
	TOKEN_PRIVILEGES	tokenPrivileges = { 0 };

	if ( !OpenProcessToken(GetCurrentProcess(),
		TOKEN_QUERY | TOKEN_ADJUST_PRIVILEGES,
		&token) )
		return FALSE;

	if ( !LookupPrivilegeValue(NULL, privilege, &tokenPrivileges.Privileges[0].Luid) )
		return FALSE;

	tokenPrivileges.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
	tokenPrivileges.PrivilegeCount = 1;
	BOOL result = AdjustTokenPrivileges(token, FALSE, &tokenPrivileges, 0,
		(TOKEN_PRIVILEGES*) NULL, 0);
	DWORD errorCode = GetLastError();
	CloseHandle(token);
	return result && (ERROR_SUCCESS == errorCode);
}

static VOID ShowProcessesInformation(DWORD PID)
{
	WCHAR processName[MAX_PATH] = L"[Access Denied]";
	if ( 0 == PID )
		wcscpy_s(processName, _countof(processName), L"[System Idle Process]");
	else if ( 4 ==PID )
		wcscpy_s(processName, _countof(processName), L"[System Process]");
	else
	{
		HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, PID);
		if ( process )
		{
			GetProcessImageFileName(process, processName, _countof(processName));
			PathStripPath(processName);
			CloseHandle(process);
		}
	}
	wprintf_s(L"%-8lu  %ws\n", PID, processName);
	return;
}

int wmain(int argc, wchar_t** argv)
{
	SetConsoleOutputCP(65001);
	SetConsoleTitle(L"Enum processes");
	system("cls");
	SetCurrentProcessPrivilege(SE_DEBUG_NAME);

	PDWORD processIDs = nullptr;
	DWORD processIDsize = PAGE_SIZE;// 1024 PIDs
	DWORD processIDsizeNeeded = 0;
	DWORD tryesCounter = 0;
	while ( tryesCounter < 3 )
	{
		if ( nullptr == ( processIDs = (PDWORD)VirtualAlloc(0, processIDsize, MEM_COMMIT, PAGE_READWRITE) ) )
		{
			tryesCounter++;
			continue;
		}
		tryesCounter = 0;
		if ( !EnumProcesses(processIDs, processIDsize, &processIDsizeNeeded) ||
			processIDsize == processIDsizeNeeded )
		{
			VirtualFree((LPVOID)processIDs, processIDsize, MEM_RELEASE);
			processIDsize += PAGE_SIZE;
			tryesCounter++;
			continue;
		}

		for ( int i = 0; i < processIDsizeNeeded / sizeof(DWORD); i++ )
				ShowProcessesInformation(processIDs[i]);
	
		VirtualFree((LPVOID)processIDs, processIDsize, MEM_RELEASE);

		break;
	}
	return 0;
}