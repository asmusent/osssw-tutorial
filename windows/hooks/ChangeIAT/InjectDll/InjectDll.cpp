#include <stdio.h>
#include <windows.h>
#include <TlHelp32.h>
#include <shlwapi.h>
#pragma comment(lib, "shlwapi.lib")

void UserHelp(_In_ LPWSTR appName, 
					_In_opt_ LPCWSTR comment, 
					_In_opt_ LPCWSTR cmdLine)
{
	WCHAR userMessage[1024] = { 0 };
	PathStripPath(appName);
	if (comment)
		wcscat_s(userMessage, comment);
	else
		wcscat_s(userMessage, L"\nUsage: ");
	
	wcscat_s(userMessage, appName);
	if (cmdLine)
		wcscat_s(userMessage, cmdLine);

	wcscat_s(userMessage, L"\n");
	wprintf_s(userMessage);
	return;
}

static void PrintErrorMessage(_In_ DWORD ErrorCode, _In_opt_z_ LPCWSTR Comment)
{
	LPVOID	messageBuffer = nullptr;
	DWORD	messageSize = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER |
		FORMAT_MESSAGE_FROM_SYSTEM |
		FORMAT_MESSAGE_IGNORE_INSERTS,
		NULL, ErrorCode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
		(LPWSTR)&messageBuffer, 0, nullptr);

	if (!messageSize)
	{
		wprintf_s(L"\nCan't format message from error code = 0x%0X (%d).",
			ErrorCode, ErrorCode);
		return;
	}

	if (!Comment)
		wprintf_s(L"\n%ws\nError code = 0x%0X (%d) : %ws", 
					Comment, ErrorCode, ErrorCode, (LPWSTR)messageBuffer);
	else
		wprintf_s(L"\nError code = 0x%0X (%d) : %ws",  
				ErrorCode, ErrorCode, (LPWSTR)messageBuffer);

	LocalFree(messageBuffer);

	return;
}

BOOL SetCurrentProcessPrivilege(_In_ LPCTSTR privilege)
{
	HANDLE					token = NULL;
	TOKEN_PRIVILEGES	tokenPrivileges = { 0 };

	if (!OpenProcessToken(GetCurrentProcess(),
										TOKEN_QUERY | TOKEN_ADJUST_PRIVILEGES, 
										&token))
		return FALSE;
		
	if (!LookupPrivilegeValue(NULL, privilege, &tokenPrivileges.Privileges[0].Luid))
		return FALSE;
		
	tokenPrivileges.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
	tokenPrivileges.PrivilegeCount = 1;
	BOOL result = AdjustTokenPrivileges(token, FALSE, &tokenPrivileges, 0,
															(TOKEN_PRIVILEGES*)NULL, 0);
	CloseHandle(token);
	return result;
}

static void InjectDll(_In_ DWORD pid, _In_ LPCWSTR dllName)
{
	if (!dllName)
		return;
	
	HANDLE process = OpenProcess(
		PROCESS_QUERY_INFORMATION |
		PROCESS_CREATE_THREAD |
		PROCESS_VM_OPERATION |
		PROCESS_VM_WRITE,
		FALSE,
		pid);
	
	if (!process)
	{
		PrintErrorMessage(GetLastError(), L"Can't open the process : ");
		return;
	}
	else
		wprintf_s(L"Handle of opened process with PID = %d is 0x%0p\n", pid, process);
	
#ifdef _WIN64
	BOOL isWow64 = TRUE;
	BOOL wow64status = IsWow64Process(process, &isWow64);
	if (!wow64status || (wow64status && isWow64))
	{
		wprintf_s(L"Process with PID = %d is WOW64 process.\n", pid);
		CloseHandle(process);
		return;
	}
#endif

	PVOID calleeRoutine = GetProcAddress(GetModuleHandle(L"kernel32.dll"), "LoadLibraryW");
	if (!calleeRoutine)
	{
		PrintErrorMessage(GetLastError(), L"Can not get LoadLibraryW address : ");
		CloseHandle(process);
		return;
	}
	else
		wprintf_s(L"LoadLibraryW address = 0x%0p.\n", calleeRoutine);	

	SIZE_T	memorySize = sizeof(WCHAR)*(wcslen(dllName) + 1);
	LPVOID memory = VirtualAllocEx(process, NULL, memorySize,
													MEM_COMMIT, PAGE_READWRITE);

	if (!memory)
	{
		PrintErrorMessage(GetLastError(), L"VirtualAllocEx fails : ");
		CloseHandle(process);
		return;
	}
	else
		wprintf_s(L"VirtualAllocEx allocated %Id bytes at addfess 0x%0p.\n", memorySize, memory);
		
	HANDLE thread = NULL;
	DWORD exitCode = NULL;
	if (WriteProcessMemory(process, memory, dllName, memorySize, NULL))
	{
		wprintf_s(L"Writed %lld bytes in memory of process with PID = %d at address 0x%0p\n",
								memorySize, pid, memory);

		thread = CreateRemoteThread(process, NULL, 0,
				(LPTHREAD_START_ROUTINE)calleeRoutine,
				memory, 0, NULL);
		
		if (!thread)
			PrintErrorMessage(GetLastError(), L"CreateRemoteThread fails : ");
		else
			wprintf_s(L"Created remote thread in process 0x%0p (PID=%d) at address 0x%0p.\n", 
				process, pid, calleeRoutine);				
	}
	else
		PrintErrorMessage(GetLastError(), L"Write process memory fails : ");
	
	if (thread)
	{
		if (WAIT_OBJECT_0 == WaitForSingleObject(thread, 1000))
		{
			if (!GetExitCodeThread(thread, &exitCode))
				wprintf_s(L"The function LoadLibrary exited with code %d.\n", exitCode);
		}
		else
			wprintf_s(L"WaitForSingleObject timed out.\n");
	}	
		
	if (!VirtualFreeEx(process, memory, 0, MEM_RELEASE))
		PrintErrorMessage(GetLastError(), L"VirtualFreeEx fails : ");
	
	CloseHandle(process);
	system("pause");
	return;
}

void FindAndInject(LPCWSTR imageName, LPCWSTR dllName)
{
	HANDLE processSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, (DWORD)NULL);
	if (INVALID_HANDLE_VALUE == processSnapshot)
	{
		PrintErrorMessage(GetLastError(), L"Can not create process snapshot : ");
		return;
	}
	
	DWORD currentProcessID = GetCurrentProcessId();
#define INVALID_PROCESS_ID	(-1)
	DWORD desiredProcessID = INVALID_PROCESS_ID;
	
	PROCESSENTRY32	processInfo = { sizeof(PROCESSENTRY32), };

	if (!Process32First(processSnapshot, &processInfo))
	{
		PrintErrorMessage(GetLastError(), L"Can't find any process : ");
		return;
	}

	while (Process32Next(processSnapshot, &processInfo))
	{
		if (processInfo.th32ProcessID == currentProcessID)
			continue;
		
		if (!lstrcmpi(processInfo.szExeFile, imageName))
		{
			wprintf_s(L"Found process '%ws' : PID = %d\n", 
							processInfo.szExeFile, processInfo.th32ProcessID);
			desiredProcessID = processInfo.th32ProcessID;
			InjectDll(processInfo.th32ProcessID, dllName);
			break;
		}
	}

	if (INVALID_PROCESS_ID == desiredProcessID)
		wprintf_s(L"Process '%ws' not found.\n", imageName);
				
	CloseHandle(processSnapshot);
	return;
}

int wmain(int argc, wchar_t* argv[])
{
	SetConsoleTitle(L"Inject DLL");
	system("cls");

	if (argc != 3)
	{
		UserHelp(argv[0], NULL, L" 'Process image name' 'DLL name'\n");
		system("pause");
		return 1;
	}

	if (!SetCurrentProcessPrivilege(SE_DEBUG_NAME))
	{
		PrintErrorMessage(GetLastError(), L"SetCurrentProcessPrivilege fails : ");
		system("pause");
		return 2;
	}

	WCHAR fullDllImageName[MAX_PATH + 1] = { 0 };
	if (argv[2][1] != L':')
	{
		DWORD bufLen = GetFullPathName(argv[2], 
															_countof(fullDllImageName), 
															fullDllImageName, NULL);

		if (!bufLen || (bufLen > _countof(fullDllImageName)))
		{
			PrintErrorMessage(GetLastError(), L"Can't get full path : ");
			
			system("pause");
            return 3;
		}
		else
			wprintf_s(L"Full path for DLL is '%ws'.\n", fullDllImageName);
	}
	FindAndInject(argv[1], (LPCWSTR)&fullDllImageName);

	system("pause");
	return 0;
}