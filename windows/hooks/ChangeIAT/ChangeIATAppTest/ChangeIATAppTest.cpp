#include <stdio.h>
#include <wchar.h>
#include <windows.h>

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

int wmain(int argc, wchar_t** argv)
{
	WCHAR		assert[] = L"The MessageBox function was NOT intercepted.\0";
	SetConsoleOutputCP(65001);
	SetConsoleCP(65001);
	SetConsoleTitle(L"Change IAT App Test");

	MessageBox(NULL, assert,	nullptr, 
		MB_OK | MB_ICONERROR | MB_SYSTEMMODAL);
		
	HMODULE dll = LoadLibrary(L"ChangeIATApp.dll");
	if ( !dll )
		PrintErrorMessage(GetLastError(), L"Unable to load library 'ChangeIATApp.dll' : ");

	MessageBox(NULL, assert,	nullptr, 
		MB_OK | MB_ICONERROR | MB_SYSTEMMODAL);
	
	if ( dll )
		FreeLibrary(dll);

	MessageBox(NULL, assert,	nullptr, 
		MB_OK | MB_ICONERROR | MB_SYSTEMMODAL);

	return 0;
}