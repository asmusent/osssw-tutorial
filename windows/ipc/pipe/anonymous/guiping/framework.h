#pragma once

#include "targetver.h"
#define WIN32_LEAN_AND_MEAN	//Exclude rarely used components from Windows headers
//C Runtime Header Files
#include <stdlib.h>
#include <malloc.h>
#include <memory.h>
#include <tchar.h>
//Windows Header Files
#include <windows.h>
#include <shellapi.h>
#pragma comment(lib, "Shell32.lib")
#include <strsafe.h>	//StringCch*

