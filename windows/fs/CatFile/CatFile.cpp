#include <stdio.h>
#include <stdlib.h>
#include <shlwapi.h>
#include <windows.h>

int wmain(int argc, wchar_t** argv)
{
	SetConsoleOutputCP(65001); 
	SetConsoleCP(65001);
	SetConsoleTitle(L"Concatenation files");
	system("cls");


	if ( argc != 3 )
	{
		WCHAR		userMessage[1024] = {0};
		PathStripPath(argv[0]);
		wcscat_s(userMessage, L"\nConcatenation two files : file1=file1+file2\nUsage: ");
		wcscat_s(userMessage, argv[0]);
		wcscat_s(userMessage, L" [path]file1 [path]file2");
		wprintf_s(userMessage);
		system("pause");
		return 1;
	}

	WCHAR		fullFileName[1024] = {0};
	if ( wcscpy_s(fullFileName, _countof(fullFileName), argv[1]) )
	{
		wprintf_s(L"\nUnable to copy 1st parameter");
		system("pause");
		return 2;
	}

	if ( fullFileName[1] != ':' )
	{
		DWORD bufLen = GetFullPathName(argv[1], _countof(fullFileName), fullFileName, NULL);

		if ( !bufLen || (bufLen > _countof(fullFileName)) )
		{
			wprintf_s(L"\nCan't get full path for '%ws'. ErrorCode=%d.",
																argv[1], GetLastError());
			system("pause");
			return 3;
		}
	}

	fullFileName[3] = 0;

	DWORD		sectorsPerCluster = 0, bytesPerSector = 0;
	DWORD		numberOfFreeClusters = 0, totalNumberOfClusters = 0;

	if ( !GetDiskFreeSpace(fullFileName,
		&sectorsPerCluster, &bytesPerSector,
		&numberOfFreeClusters, &totalNumberOfClusters) )
	{
		wprintf_s(L"\nIt is not possible to get the parameters of the %ws drive. ErrorCode=%d.",
			fullFileName, GetLastError());
		system("pause");
		return 4;
	}

	DWORD fileAttr = GetFileAttributes(argv[1]);
	if ( INVALID_FILE_ATTRIBUTES == fileAttr )
	{
		wprintf_s(L"\nIt is not possible to get the attributes of the '%ws' file. ErrorCode=%d.",
			argv[1], GetLastError());
		system("pause");
		return 5;
	}

	DWORD	problemAttr =	FILE_ATTRIBUTE_READONLY |
										FILE_ATTRIBUTE_HIDDEN		|
										FILE_ATTRIBUTE_SYSTEM;
	
	if ( fileAttr & problemAttr )
	{
		if ( !SetFileAttributes(argv[1], fileAttr & ~problemAttr) )
		{
			wprintf_s(L"\nUnable to remove problematic file attributes. ErrorCode=%d.",
				GetLastError());
			return 6;
		}
	}

	DWORD	bufferSize = sectorsPerCluster * bytesPerSector;
	LPVOID	buffer = VirtualAlloc(NULL, bufferSize,	MEM_COMMIT, PAGE_READWRITE);

	if ( !buffer )
	{
		wprintf_s(L"\nFailed to allocate memory. ErrorCode=%d.", GetLastError());
		system("pause");
		return 7;
	}

	HANDLE	dstFile = CreateFile(argv[1], GENERIC_READ | GENERIC_WRITE,
		NULL, NULL, OPEN_EXISTING, NULL, NULL);

	if ( INVALID_HANDLE_VALUE == dstFile )
	{
		wprintf_s(L"\nCould not open target file '%ws'. ErrorCode=%d.",
			argv[1], GetLastError());
		VirtualFree(buffer, 0, MEM_RELEASE);
		system("pause");
		return 8;
	}

	LARGE_INTEGER distance = { 0 };
	if ( !SetFilePointerEx(dstFile, distance, NULL, FILE_END) )
	{
		wprintf_s(L"\nFailed to rearrange the file pointer for the target file. ErrorCode=%d.",
			GetLastError());
		VirtualFree(buffer, 0, MEM_RELEASE);
		CloseHandle(dstFile);
	}

	HANDLE	srcFile = CreateFile(argv[2], GENERIC_READ, NULL, NULL,
												OPEN_EXISTING, NULL, NULL);

	if (INVALID_HANDLE_VALUE == srcFile)
	{
		wprintf_s(L"\nCould not open source file '%ws'. ErrorCode=%d.",
						argv[2], GetLastError());
		VirtualFree(buffer, 0, MEM_RELEASE);
		CloseHandle(dstFile);
		system("pause");
		return 9;
	}

	DWORD	numberOfBytesRead = 0;
	BOOL	isBytesRead = FALSE;
//ReadFile return TRUE and numberOfBytesRead = 0 if EOF
	do
	{
		isBytesRead = ReadFile(srcFile, buffer, bufferSize, &numberOfBytesRead, NULL);
		WriteFile(dstFile, buffer, numberOfBytesRead, NULL, NULL);
	} while ( isBytesRead && numberOfBytesRead != 0 );

	if ( !isBytesRead )
	{
		wprintf_s(L"Attention! Some data has been lost.");
	}
	
	if ( fileAttr & problemAttr )
	{
		if( !SetFileAttributes(argv[1], fileAttr) )
		{
			wprintf_s(L"Attention! '%ws' file attributes are lost", argv[1]);
		}
	}

	VirtualFree(buffer, 0, MEM_RELEASE);
	CloseHandle(dstFile);
	CloseHandle(srcFile);

	system("pause");
	return 0;
}
