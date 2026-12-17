#ifndef __INTERPROCESSMMF__INTERFACE_H__
#include <stdio.h>
#include <stdlib.h>

#include <windows.h>

#define PAGE_SIZE		(4096)
#define BUFFER_SIZE	(PAGE_SIZE)

WCHAR eventDataName[] = L"$EventDataName";
WCHAR eventCancelName[] = L"$EventCancelName";

WCHAR mmfName[] = L"$InterprocessCommunicationMMF$";

#endif	//#ifndef __INTERPROCESSMMF__INTERFACE_H__