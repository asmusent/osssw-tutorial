#include "../interface.h"

#define		WCHAR_STR_LEN		(BUFFER_SIZE / sizeof(WCHAR))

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
	SetConsoleTitle(L"MMF Client");
	system("cls");

	WCHAR buffer[WCHAR_STR_LEN];
	int result = 0;
	HANDLE events[2] = { NULL, NULL };
	HANDLE fileMap = NULL;
	LPVOID fileMem = NULL;
	
	for (;;)
	{
		/* Open existing event */
		events[0] = OpenEvent(
			EVENT_MODIFY_STATE,	// The access to the event object
			FALSE,						// The process do not inherit this handle
			eventDataName			// The name of the event to be opend
		);

		if ( !events[0] )
		{
			wprintf_s(L"\nOpen event '%ws' failed. ErrorCode=%d.",
				eventDataName, GetLastError());

			system("pause");
			return 1;
		}

		/* Open second existing event */
		events[1] = OpenEvent(
			EVENT_MODIFY_STATE,	// The access to the event object
			FALSE,						// The process do not inherit this handle
			eventCancelName		// The name of the event to be opend
		);

		if ( !events[1] )
		{
			wprintf_s(L"\nOpen event '%ws' failed. ErrorCode=%d.",
				eventCancelName, GetLastError());
			result = 2;
			break;
		}

		HANDLE fileMap = OpenFileMapping(
			FILE_MAP_READ | FILE_MAP_WRITE,	// The access to the file mapping object
			FALSE,												// The handle cannot be inherited
			mmfName											// The name of the file mapping object to be opened
		);

		if ( !fileMap )
		{
			wprintf_s(L"\nCould not open file mapping object '%ws'. ErrorCode=%d.",
				mmfName, GetLastError());
			result = 3;
			break;
		}

		fileMem = MapViewOfFile(
			fileMap,						// file mapping object
			FILE_MAP_READ | FILE_MAP_WRITE,	// desired access
			0,								// file offset high
			0,								// file offset low
			0								// number of bytes to map
		);

		if ( !fileMem )
		{
			wprintf_s(L"\nCould not map view of file. ErrorCode=%d.", GetLastError());
			result = 4;
			break;
		}

		wprintf_s(L"\nType any text or Press <ENTER> to exit\n\n");

		while ( 1 )
		{
			if ( NULL == fgetws(buffer, _countof(buffer), stdin))
			{
				wprintf_s(L"\nCould not get message. Transfer will fail.");
				continue;
			}

			size_t bufferSymbolCount = wcsnlen_s(buffer, _countof(buffer));
			if ( 0 == bufferSymbolCount )
			{
				wprintf_s(L"\nCould not get message length. Transfer will fail.");
				continue;
			}

			if ( !lstrcmpW(buffer, L"\n") )
			{
				SetEvent(events[1]);
				break;
			}

			if ( _countof(buffer) == bufferSymbolCount )
			{
				wprintf_s(L"\nAttention! Too much data. The buffer will be truncated."
					L"Part of data will be lost.");

				buffer[WCHAR_STR_LEN - 1] = L'\0';
			}

			if ( !wcscpy_s((WCHAR*) fileMem, _countof(buffer), buffer) )
			{
				SetEvent(events[0]);
			}
			else
			{
				wprintf_s(L"\nAttention! Trasfer fails. Data will be lost.");
			}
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