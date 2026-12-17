#include "../interface.h"

int wmain(int argc, wchar_t** argv)
{
	WCHAR inputBuffer[WCHAR_STR_LEN] = { L'\0' };
	WCHAR outputBuffer[WCHAR_STR_LEN] = { L'\0' };

	AllocConsole();
	SetConsoleOutputCP(65001); 
	SetConsoleCP(65001);
	SetConsoleTitle(L"Client of named pipe");
	system("cls");

	wprintf_s(L"Connecting . . .");
	HANDLE pipe = CreateFile(
					pipeName,
					GENERIC_READ | GENERIC_WRITE,
					0,
					nullptr,
					OPEN_EXISTING,
					0,
					nullptr
			);

	if (INVALID_HANDLE_VALUE == pipe)
	{
		wprintf_s(L"\b\b\b\b\b\b\b\bon refused. ErrorCode=%d.\n", GetLastError());
		
		system("pause");
		return 1;
	}

	wprintf_s(L"\b\b\b\b\b\b\b\bon is established\n");

	while (TRUE)
	{
		DWORD countSendRecvBytes = 0;

		wprintf_s(L"\nCommand$ ");
		if (1 != wscanf_s(L"%ws", outputBuffer,
			(unsigned int)_countof(outputBuffer)))
		{
			wprintf_s(L"\nFailed to get the command");
			continue;
		}
/*warning C4267 : 'initializing' : conversion from 
'size_t' to 'DWORD', possible loss of data
WriteFile(..., DWORD nNumberOfBytesToWrite,...)
*/
#pragma warning(push)
#pragma warning(disable: 4267)
		DWORD bytesToSend = (DWORD)sizeof(WCHAR) *
							(wcsnlen_s(outputBuffer, _countof(outputBuffer)) +1);
#pragma warning(pop)
		if ( WriteFile(pipe, outputBuffer, bytesToSend, &countSendRecvBytes, NULL) )
		{
			if ( !_wcsnicmp(outputBuffer, L"exit", sizeof(L"exit") / sizeof(WCHAR)) )
				break;

			if ( ReadFile(pipe, inputBuffer, BUFFER_SIZE, &countSendRecvBytes, NULL) )
			{
				wprintf_s(L"%ws", inputBuffer);
			}
			else
			{
				wprintf_s(L"ReadFile failed with error code %d", GetLastError());
			}
		}
		else
		{
			wprintf_s(L"WriteFile failed with error code %d", GetLastError());
		}

		_wcsnset_s(outputBuffer, _countof(outputBuffer), L'\0', _countof(outputBuffer));
		_wcsnset_s(inputBuffer, _countof(inputBuffer), L'\0', _countof(inputBuffer));
	}

	CloseHandle(pipe);
	wprintf_s(L"\nGoodbay\n");
	system("pause");
	return 0;
}
