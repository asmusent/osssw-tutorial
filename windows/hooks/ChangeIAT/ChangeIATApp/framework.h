#pragma once
#include <stdio.h>
#include <stdlib.h>
// Виключити із заголовків Windows компоненти, що рідко використовуються
#define WIN32_LEAN_AND_MEAN             
// Файли заголовків Windows
#include <windows.h>
//додати dbghelp.lib в командний рядок компанувальника
#include <dbghelp.h>	//ImageDirectoryEntryToData
#include <strsafe.h>		//StringCbLength