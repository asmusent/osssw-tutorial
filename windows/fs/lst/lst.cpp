#include <stdio.h>
#include <windows.h>

#define MAKEQWORD(high, low) \
    (((DWORDLONG)(high) << 32) | (DWORDLONG)(low))

int wmain(int argc, wchar_t** argv)
{
	SetConsoleOutputCP(65001); 
	SetConsoleCP(65001);
	SetConsoleTitle(L"View the contents of the directory");
	system("cls");

	wchar_t				buffer[1024] = {0};

	if (argc < 2)
		wcscat_s(buffer, _countof(buffer), L"*.*");
	else
		wcscat_s(buffer, _countof(buffer), argv[1]);

	WIN32_FIND_DATA	dirInfo = {0};

	HANDLE findNextFileHandle = FindFirstFileW(buffer, &dirInfo);
	if (INVALID_HANDLE_VALUE == findNextFileHandle)
	{
		wprintf_s(L"File '%ws' not found.", buffer);
		system("pause");
		return 1;
	}

	do
	{
		if ( dirInfo.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
		{
			if ( !wcscmp(dirInfo.cFileName, L".") || 
				!wcscmp(dirInfo.cFileName, L"..") )
				continue;
		}

		wchar_t				attrTemplate[10] = L"--AD-SHR ";
		unsigned long	attr = dirInfo.dwFileAttributes << 23;
		for (int i = 0; i < 8; i++)
		{
			if (!((attr = attr << 1) & 0x80000000))
				attrTemplate[i] = '-';
		}
		wprintf_s(L"%ws", attrTemplate);

		SYSTEMTIME	creationTime = {0};
		FileTimeToSystemTime(&dirInfo.ftCreationTime, &creationTime);
				
		wprintf_s(L"%02d/%02d/%d %02d:%02d:%02d %I64d %ws\n",
			creationTime.wDay, creationTime.wMonth, creationTime.wYear,
			creationTime.wHour, creationTime.wMinute, creationTime.wSecond,
			MAKEQWORD(dirInfo.nFileSizeHigh,dirInfo.nFileSizeLow), 
			dirInfo.cFileName);
	} while (FindNextFileW(findNextFileHandle, &dirInfo));

	FindClose(findNextFileHandle);

	system("pause");	
	return 0;
}