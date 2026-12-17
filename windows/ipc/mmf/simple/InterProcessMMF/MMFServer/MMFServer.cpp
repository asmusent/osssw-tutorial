#include "../interface.h"

BOOL CloseAnyHandle(HANDLE Handle)
{
	if ( (((ULONG_PTR)Handle + 1) & 0xFFFFFFFFFFFFFFFEuLL) )
		return CloseHandle(Handle);
	else
		return FALSE;
}

int wmain(int argc, wchar_t** argv)
{
	AllocConsole();
	SetConsoleOutputCP(65001); 
	SetConsoleCP(65001);
	SetConsoleTitle(L"MMF Server");
	system("cls");

	int result = 0;
	LPVOID fileMem = NULL;
	HANDLE fileMap = NULL;
	// Create an auto-reset event object. The write thread sets this
	// object to the signaled state when it finishes writing to a
	// shared buffer.
	HANDLE events[2] = { NULL, NULL };

	for (;;)
	{
		events[0] = CreateEvent(
			NULL,				// default security attributes
			FALSE,				// auto-reset event
			FALSE,				// initial state is nonsignaled
			eventDataName		// object name
		);

		if ( !events[0] )
		{
			wprintf_s(L"Failed to create event '%ws'. ErrorCode=%d.\n",
				eventDataName, GetLastError());
			return 1;
		}

		// Create second auto-reset event object.
		events[1] = CreateEvent(
			NULL,				// default security attributes
			FALSE,				// auto-reset event
			FALSE,				// initial state is nonsignaled
			eventCancelName		// object name
		);

		if ( !events[1] )
		{
			wprintf_s(L"Failed to create event '%ws'. ErrorCode=%d.\n",
				eventDataName, GetLastError());

			result = 2;
			break;
		}

		/* Create memory-mapped file object */
		fileMap = CreateFileMapping(
			INVALID_HANDLE_VALUE,	// no file
			NULL,				// default security
			PAGE_READWRITE,		// read/write access
			0,					// maximum object size (high-order DWORD)
			BUFFER_SIZE,		// maximum object size (low-order DWORD)
			mmfName				// name of mapping object
		);

		if ( !fileMap )
		{
			wprintf_s(L"Could not create file mapping object '%ws'. ErrorCode=%d.\n",
				mmfName, GetLastError());
			result = 3;
			break;
		}

		/* Map view of file */
		fileMem = MapViewOfFile(
			fileMap,						// file mapping object
			FILE_MAP_READ | FILE_MAP_WRITE,	// desired access
			0,								// file offset high
			0,								// file offset low
			0								// number of bytes to map
		);

		if ( !fileMem )
		{
			wprintf_s(L"Could not map view of file. ErrorCode=%d.\n", GetLastError());
			result = 4;
			break;
		}

		/* Initialize console window */
		STARTUPINFO					startInfo = { 0 };

		GetStartupInfo(&startInfo);			//  RGB	 RGB
		startInfo.dwFillAttribute = 0x1F;	// 0001 1111 = Blue White
		startInfo.dwX = 0;
		startInfo.dwY = 0;
		startInfo.dwXSize = 800;
		startInfo.dwYSize = 640;
		startInfo.dwFlags = STARTF_USEPOSITION |
			STARTF_USESIZE |
			STARTF_USEFILLATTRIBUTE;

		PROCESS_INFORMATION	processInfo = { 0 };
		WCHAR processName[] = L"MMFClient.exe";

		if ( !CreateProcess(
			NULL, 				// No module name (use command line)
			processName,		// Command line
			NULL,				// Process handle not inheritable
			NULL,				// Thread handle not inheritable
			FALSE,				// Set handle inheritance to FALSE
			CREATE_NEW_CONSOLE,	// The new process has a new console, instead of inheriting its parent's console (the default)
			NULL,				// Use parent's environment block
			NULL,				// Use parent's starting directory
			&startInfo,			// Pointer to STARTUPINFO structure
			&processInfo		// Pointer to PROCESS_INFORMATION structure
		) )
		{
			wprintf_s(L"Could not create process '%ws'. ErrorCode=%d.\n",
				processName, GetLastError());
			result = 5;
			break;
		}

		CloseHandle(processInfo.hThread);
		CloseHandle(processInfo.hProcess);

		while ( TRUE )
		{
			if ( 1 == ( WaitForMultipleObjects(2, events, FALSE, INFINITE) - WAIT_OBJECT_0 ) )
				break;

			wprintf_s(L"%ws\n", (WCHAR*) fileMem);
		}
		break;
	}

	if (!fileMem)
		UnmapViewOfFile(fileMem);
	
	CloseAnyHandle(fileMap);
	CloseAnyHandle(events[1]);
	CloseAnyHandle(events[0]);

	system("pause");
	return 0;
}