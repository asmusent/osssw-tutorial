#include <stdio.h>
#include <stdlib.h>

#include <windows.h>
#include <phnt.h>//https://github.com/mrexodia/phnt-single-header

int wmain(int argc, wchar_t** argv)
{
	SetConsoleTitleW(L"PEB Info");
	system("cls");
	//#define NtCurrentTeb() ((PTEB)__readgsqword(FIELD_OFFSET(NT_TIB, Self)))
	PTEB	 teb 	= (PTEB)__readgsqword(FIELD_OFFSET(NT_TIB, Self));
	//PTEB	 teb = (PTEB) __readgsqword(0x30);
	//PPEB peb = (PPEB)__readgsqword(0x60);
	//#define NtCurrentPeb() (NtCurrentTeb()->ProcessEnvironmentBlock)
	PPEB peb = (PPEB)teb->ProcessEnvironmentBlock;
	
	wprintf_s(L"TEB base address: 0x%p\nPEB base address: 0x%p\n", teb, peb);
	wprintf_s(L"PID: %d, TID: %d\n",
		teb->ClientId.UniqueProcess, teb->ClientId.UniqueThread);
	wprintf_s(L"Windows %d.%d.%d\n",
		peb->OSMajorVersion, peb->OSMinorVersion, peb->OSBuildNumber);

	wprintf_s(L"Image path name: %wZ\n", peb->ProcessParameters->ImagePathName);
	wprintf_s(L"Command line: %wZ\n", peb->ProcessParameters->CommandLine);
	wprintf_s(L"Current directory: %wZ\n", peb->ProcessParameters->CurrentDirectory.DosPath);
	wprintf_s(L"Image base address: 0x%p\n", peb->ImageBaseAddress);
	
	PLIST_ENTRY startLdrTableEntry = peb->Ldr->InLoadOrderModuleList.Flink;
	PLIST_ENTRY ldrTableEntry = startLdrTableEntry;
	wprintf_s(L"Base\t\t\tSize\tName\n");
	for(;;)
	{
		PLDR_DATA_TABLE_ENTRY ldrTableItem = CONTAINING_RECORD(
																			ldrTableEntry,
																			LDR_DATA_TABLE_ENTRY,
																			InLoadOrderLinks);

		if ( (ldrTableEntry = ldrTableItem->InLoadOrderLinks.Flink)  == startLdrTableEntry )
			break;

		wprintf_s(L"0x%p %12d %wZ\n",
			ldrTableItem->DllBase,
			ldrTableItem->SizeOfImage,
			ldrTableItem->FullDllName);
	}
		
	if ( peb->BeingDebugged )
		wprintf_s(L"The process has a debugger attached.\n");

	system("pause");
	return 0;
}

