// header.h: файл для стандартних системних файлів, що включаються
// або файлів, що включаються для конкретного проекту
#pragma once

#include "targetver.h"
// Виключити компоненти, що рідко використовуються, із заголовків Windows
#define WIN32_LEAN_AND_MEAN
// Файли заголовків середовища виконання C
#include <stdlib.h>
#include <malloc.h>
#include <memory.h>
#include <tchar.h>

// Файли заголовків Windows
#include <windows.h>
#include <shellapi.h>
#pragma comment(lib,"shell32.lib"
