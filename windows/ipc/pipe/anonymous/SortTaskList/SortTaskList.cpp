#include <stdio.h>
#include <stdlib.h>
#include <locale>
#include <windows.h>

int wmain(int argc, wchar_t** argv)
{
	AllocConsole();
	SetConsoleOutputCP(65001); 
	SetConsoleCP(65001);
	SetConsoleTitle(L"SortTaskList");
	system("cls");

	WCHAR firstProcessImageName[] = L"C:\\WINDOWS\\SYSTEM32\\tasklist.exe /nh";
	WCHAR secondProcessImageName[] = L"C:\\WINDOWS\\SYSTEM32\\sort.exe /+65 /R";
	WCHAR currentDirectory[] = L"C:\\WINDOWS\\SYSTEM32\\wbem";

	SECURITY_ATTRIBUTES  securityAttr = { 0 };
	securityAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
	securityAttr.lpSecurityDescriptor = nullptr;
	securityAttr.bInheritHandle = TRUE;

	HANDLE readPipeHandle = nullptr;
	HANDLE writePipeHandle = nullptr;

	if (!CreatePipe(&readPipeHandle, &writePipeHandle, &securityAttr, 0))
	{
		wprintf_s(L"Could not creat pipe. ErrorCode=%d.\n", GetLastError());
		system("pause");
		return 1;
	}

	STARTUPINFO startupInfoFirst = { 0 };
	GetStartupInfo(&startupInfoFirst);

	startupInfoFirst.hStdOutput = writePipeHandle;
	startupInfoFirst.dwFlags = STARTF_USESTDHANDLES;
	
	PROCESS_INFORMATION firstProcessInfo;
	if (!CreateProcess(
		nullptr,				// No module name (use command line)
		firstProcessImageName,	// Command line
		nullptr,				// Process handle not inheritable
		nullptr,				// Thread handle not inheritable
		TRUE,					// Set handle inheritance to TRUE
		0,						// The new process has a new console
		nullptr,				// Use parent's environment block
		currentDirectory,		// Use parent's starting directory
		&startupInfoFirst,		// Pointer to STARTUPINFO structure
		&firstProcessInfo		// Pointer to PROCESS_INFORMATION structure
	))
	{
		wprintf_s(L"Could not creat process '%ws'. ErrorCode=%d.\n",
					firstProcessImageName, GetLastError());

		CloseHandle(readPipeHandle);
		CloseHandle(writePipeHandle);
		system("pause");
		return 2;
	}

	CloseHandle(writePipeHandle);

	STARTUPINFO startupInfoSecond = { 0 };
	GetStartupInfo(&startupInfoSecond);

	startupInfoSecond.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
	startupInfoSecond.hStdInput = readPipeHandle;
	startupInfoSecond.dwFlags = STARTF_USESTDHANDLES;

	PROCESS_INFORMATION secondProcessInfo = {0};
	if (!CreateProcess(
		nullptr,				// No module name (use command line)
		secondProcessImageName,	// Command line
		nullptr,				// Process handle not inheritable
		nullptr,				// Thread handle not inheritable
		TRUE,					// Set handle inheritance to TRUE
		0,						// The new process has a new console
		nullptr,				// Use parent's environment block
		currentDirectory,		// Use parent's starting directory
		&startupInfoSecond,		// Pointer to STARTUPINFO structure
		&secondProcessInfo		// Pointer to PROCESS_INFORMATION structure
	))
	{
		wprintf_s(L"Could not creat process '%ws'. ErrorCode=%d.\n",
			firstProcessImageName, GetLastError());

		if (!TerminateProcess(firstProcessInfo.hProcess, -1))
		{
			wprintf_s(L"Could not terminate process '%ws'. ErrorCode=%d.\n",
				secondProcessImageName, GetLastError());
		}
		CloseHandle(firstProcessInfo.hProcess);
		CloseHandle(readPipeHandle);
		system("pause");
		return 3;
	}
	
	HANDLE processHandles[2] = {nullptr};
	processHandles[0] = firstProcessInfo.hProcess;
	processHandles[1] = secondProcessInfo.hProcess;

	if (WAIT_FAILED == WaitForMultipleObjects(_countof(processHandles), processHandles, TRUE, INFINITE))
	{
		wprintf_s(L"WaitForMultipleObjects failed'. ErrorCode=%d.\n",	GetLastError());
	}

	CloseHandle(readPipeHandle);
	CloseHandle(firstProcessInfo.hThread);
	CloseHandle(firstProcessInfo.hProcess);
	CloseHandle(secondProcessInfo.hThread);
	CloseHandle(secondProcessInfo.hProcess);
	
	system("pause");
	return 0;
}
