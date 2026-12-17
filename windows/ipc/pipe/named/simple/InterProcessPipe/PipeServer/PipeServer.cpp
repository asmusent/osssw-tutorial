#include "../interface.h"

int wmain(int argc, wchar_t** argv)
{
	DWORD countSendRecvBytes = 0;

	WCHAR inputBuffer[WCHAR_STR_LEN] = { L'\0' };
	WCHAR outputBuffer[WCHAR_STR_LEN] = { L'\0' };
    	
	AllocConsole();
	SetConsoleOutputCP(65001); 
	SetConsoleCP(65001);
	SetConsoleTitle(L"Server of named pipe");
	system("cls");

	HANDLE pipe = CreateNamedPipe(
		pipeName,					// pipe name
		PIPE_ACCESS_DUPLEX,			// duplex = read/write access
		PIPE_TYPE_MESSAGE | PIPE_WAIT,	// message type pipe & blocking mode
		PIPE_UNLIMITED_INSTANCES,	// maximum number of channel realizations 
		BUFFER_SIZE,				// output buffer size
		BUFFER_SIZE,				// input buffer size
		0,							// client time-out
		NULL						// default security attribute
	); 

	if (INVALID_HANDLE_VALUE == pipe)
	{
		wprintf_s(L"\nUnable to create named pipe '%ws'. ErrorCode=%d.",
							pipeName, GetLastError());

		system("pause");
		return 1;
	}

	wprintf_s(L"Connecting . . .");
	ConnectNamedPipe(pipe, NULL);

	wprintf_s(L"\b\b\b\b\b\b\b\bon is established\n");

	SYSTEMTIME dateTimeInfo = {0};

	while (TRUE)
	{
		if ( ReadFile(pipe, inputBuffer, BUFFER_SIZE, &countSendRecvBytes, NULL) )
			wprintf_s(L"%ws\n", inputBuffer);

		if ( !_wcsnicmp(inputBuffer, L"date", sizeof(L"date") / sizeof(WCHAR)) )
		{
			GetLocalTime(&dateTimeInfo);

			if (-1 == swprintf_s(outputBuffer,
										_countof(outputBuffer),
										L"%02d/%02d/%04d\n",
										dateTimeInfo.wDay,
										dateTimeInfo.wMonth,
										dateTimeInfo.wYear)
				)
			{
				wcscpy_s(outputBuffer, _countof(outputBuffer), L"\nFailed to get date");
				wprintf_s(outputBuffer);
			}
		}
		else if ( !_wcsnicmp(inputBuffer, L"time", sizeof(L"time") / sizeof(WCHAR)) )
		{
			GetLocalTime(&dateTimeInfo);

			if (-1 == swprintf_s(
								outputBuffer, 
								_countof(outputBuffer), L"%02d:%02d:%02d\n",
								dateTimeInfo.wHour,
								dateTimeInfo.wMinute,
								dateTimeInfo.wSecond))
			{
				wcscpy_s(outputBuffer, _countof(outputBuffer), L"\nFailed to get time");
				wprintf_s(outputBuffer);
			}
		}
		else if ( !_wcsnicmp(inputBuffer, L"exit", sizeof(L"exit")/sizeof(WCHAR)))
		{
			break;
		}
		else
		{
			wcscpy_s(outputBuffer, _countof(outputBuffer), L"Bad command\n");
			wprintf_s(outputBuffer);
		}

/*warning C4267 : 'initializing' : conversion from 'size_t' to 'DWORD', possible loss of data
WriteFile(..., DWORD nNumberOfBytesToWrite,...)
*/
#pragma warning(push)
#pragma warning(disable: 4267)
		DWORD bytesToSend = (DWORD) sizeof(WCHAR) *
			( wcsnlen_s(outputBuffer, _countof(outputBuffer)) + 1 );
#pragma warning(pop)
		WriteFile(pipe, outputBuffer, 	bytesToSend, &countSendRecvBytes,	nullptr);

		_wcsnset_s(outputBuffer, _countof(outputBuffer), L'\0', _countof(outputBuffer));
		_wcsnset_s(inputBuffer, _countof(inputBuffer), L'\0', _countof(inputBuffer));
	}

	CloseHandle(pipe);
	wprintf_s(L"\nGoodbay\n");
	system("pause");
	return 0;
}