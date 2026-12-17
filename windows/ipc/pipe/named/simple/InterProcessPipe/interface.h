#ifndef __INTERPROCESSPIPE__INTERFACE_H__
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

#define BUFFER_SIZE	(256)
#define	WCHAR_STR_LEN		(BUFFER_SIZE / sizeof(WCHAR))

WCHAR pipeName[] = (L"\\\\.\\pipe\\$NamedPipe$");

#endif	//#ifndef __INTERPROCESSPIPE__INTERFACE_H__