#include <stdio.h>
#include <stdlib.h>
#include <locale>

#include <windows.h>
#include <shlwapi.h> //PathStripPath. 
//Додати shlwapi.lib в командний рядок компанувальника
#pragma comment(lib, "shlwapi.lib")

static void PrintUserHelp(
					_In_opt_ LPCWSTR comment,
					_In_opt_ LPWSTR appName,
					_In_opt_ LPCWSTR cmdLine)
					
{
	WCHAR userMessage[1024] = { 0 };
	wcscat_s(userMessage, comment ? comment : "\nUsage: ");
	if (appName)
	{
		PathStripPath(appName);
		wcscat_s(userMessage, appName);
	}
	
	if (cmdLine)
		wcscat_s(userMessage, cmdLine);

	wcscat_s(userMessage, L"\n");
	wprintf_s(userMessage);
	return;
}

int wmain(int argc, wchar_t** argv)
{
	SetConsoleOutputCP(65001); 
	SetConsoleCP(65001);
	SetConsoleTitle(L"Memory-mapped file demo");
	system("cls");


	if (argc != 3)
	{
		PrintUserHelp(L"\nCopying files using memory mapped files\nUsage: ",
											argv[0], L" [path]srcFile [path]dstFile");
		system("pause");
		return 1;
	}
	
	int	 result = 0;

	HANDLE srcFile = INVALID_HANDLE_VALUE;
	HANDLE srcFileMap = NULL;
	PBYTE srcFileMem = NULL;
	
	HANDLE dstFile = INVALID_HANDLE_VALUE;
	HANDLE dstFileMap = NULL;
	PBYTE dstFileMem = NULL;
	
	for (;;)
	{
		srcFile = CreateFile(argv[1], 	GENERIC_READ,
							NULL, NULL, 	OPEN_EXISTING,
							FILE_ATTRIBUTE_NORMAL, NULL);

		if (INVALID_HANDLE_VALUE == srcFile)
		{
			wprintf_s(L"Unable to open file '%ws'. ErrorCode=%d.\n",
															argv[1], GetLastError());
			result = 2;
			break;
		}

		dstFile = CreateFile(argv[2], 	GENERIC_READ | GENERIC_WRITE,
										NULL, NULL, 	CREATE_NEW,
										FILE_ATTRIBUTE_NORMAL, NULL);

		if (INVALID_HANDLE_VALUE == dstFile)
		{
			LONG errorCode = GetLastError();
			if (ERROR_FILE_EXISTS == errorCode)
			{
				wprintf_s(L"Unable to create new file '%ws'. File already exist.\n", argv[2]);
			}
			else
			{
				wprintf_s(L"Unable to create new file '%ws'. ErrorCode=%d.\n",
																argv[2], errorCode);
			}
			result = 3;
			break;
		}

		LARGE_INTEGER srcFileSize = { 0 };
		if (!GetFileSizeEx(srcFile, &srcFileSize))
		{
			wprintf_s(L"Unable to get file size '%ws'. ErrorCode=%d.\n",
																argv[1], GetLastError());
			result = 5;
			break;
		}

		srcFileMap = CreateFileMapping(srcFile, NULL, PAGE_READONLY,
															0, srcFileSize.LowPart, NULL);
		if (!srcFileMap)
		{
			wprintf_s(L"Unable create file mapping '%ws'. ErrorCode=%d.\n",
																		argv[1], GetLastError());
			result = 6;
			break;
		}

		srcFileMem = (PBYTE)MapViewOfFile(srcFileMap, FILE_MAP_READ, 0, 0, 0);
		if (!srcFileMem)
		{
			wprintf_s(L"Unable to map view of first file '%ws'. ErrorCode=%d.\n",
																				argv[1], GetLastError());
			result = 7;
			break;
		}

		dstFileMap = CreateFileMapping(dstFile,NULL, PAGE_READWRITE,
															0, srcFileSize.LowPart, NULL);
		if (!dstFileMap)
		{
			wprintf_s(L"Unable create file mapping '%ws'. ErrorCode=%d.\n",
																		argv[2], GetLastError());
			result = 8;
			break;
		}

		dstFileMem = (PBYTE)MapViewOfFile(dstFileMap, FILE_MAP_WRITE, 0, 0, 0);
		if (!dstFileMem)
		{
			wprintf_s(L"Unable to map view of second file '%ws'. ErrorCode=%d.\n",
																					argv[2], GetLastError());
			result = 9;
			break;
		}

		if ( !memcpy_s((PVOID) dstFileMem, srcFileSize.LowPart, (PVOID)srcFileMem, srcFileSize.LowPart) )
		{
			wprintf_s(L"Unable to copy %d bytes to memory mapping.\n", srcFileSize.LowPart);
			result = 10;
		}
		break;
	}

	if (!srcFileMem)
		UnmapViewOfFile(srcFileMem);

	if (!srcFileMap)
		CloseHandle(srcFileMap);
	
	if (!dstFileMem)
		UnmapViewOfFile(dstFileMem);
	
	if (!dstFileMap)
		CloseHandle(dstFileMap);

	if (INVALID_HANDLE_VALUE != srcFile)
		CloseHandle(srcFile);

	if (INVALID_HANDLE_VALUE != dstFile)
		CloseHandle(dstFile);

	system("pause");
	return 0;
}