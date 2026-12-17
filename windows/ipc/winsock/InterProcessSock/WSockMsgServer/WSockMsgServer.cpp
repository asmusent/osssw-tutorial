#include "../interface.h"

SOCKET gServerSocket = INVALID_SOCKET;
BOOL WINAPI CtrlHandler(DWORD /*CtrlType*/)
{
	if ( INVALID_SOCKET != gServerSocket )
	{
		shutdown(gServerSocket, 2);
		closesocket(gServerSocket);
	}
	WSACleanup();
	ExitProcess(0);
}

extern "C"
_Function_class_(LPTHREAD_START_ROUTINE)
DWORD ClientQueryRoutine(LPVOID  Socket)
{
	char buffer[BUFFER_SIZE] = { 0 };
	while (TRUE)
	{
		if ( recv((SOCKET)Socket, buffer, _countof(buffer), NULL) )
		{
			printf_s("%s\n", buffer);
			if ( !_stricmp(buffer, "exit") )
				break;
		}
	}

	if (SOCKET_ERROR == shutdown((SOCKET)Socket, 2))
	{
		printf_s("shutdown faills. WSAErrorCode=%d.\n", WSAGetLastError());
	}

	if (SOCKET_ERROR == closesocket((SOCKET)Socket))
	{
		printf_s("closesocket faills. WSAErrorCode=%d.\n", WSAGetLastError());
	}
	
	ExitThread(0);
}

int wmain(int argc, wchar_t** argv)
{
	AllocConsole();
	SetConsoleOutputCP(65001); 
	SetConsoleCP(65001);
	SetConsoleTitle(L"TCP message server");
	system("cls");

	WSADATA wsaData = { 0 };
	int wsaStartupResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
	// If successful, the WSAStartup function returns zero. 
	// Otherwise, it returns one of the error codes.
	// The WSAStartup function directly returns the extended error code in the return value for this function.
	// A call to the WSAGetLastError function is not needed and should not be used.
	if (wsaStartupResult)
	{
		printf_s("WSAStartup fails with error code=%d.\n", wsaStartupResult);
		system("pause");
		return 1;
	}
	// wVersion
	// Type: WORD
	// The version of the Windows Sockets specification that the Ws2_32.dll 
	// expects the caller to use.
	// The high - order byte specifies the minor version number; 
	// the low - order byte specifies the major version number
	if ( (LOBYTE(wsaData.wVersion) != 2) || (HIBYTE(wsaData.wVersion) != 2) )
	{
		printf_s("The Winsock 2.2 dll not found");
		WSACleanup();
		system("pause");
		return 2;
	}

	printf_s("\n%s", &wsaData.szDescription);
	printf_s("\n%s", &wsaData.szSystemStatus);

	char	hostName[256] = { 0 };
	//The maximum length, in bytes, of the string returned gethostname in the buffer 
	//pointed to by the name parameter string must be 256 bytes or less
	//If no error occurs, gethostname returns zero.
	//Otherwise, it returns SOCKET_ERROR and a specific error code can be retrieved by calling WSAGetLastError. 
	if (SOCKET_ERROR == gethostname(hostName, _countof(hostName)))
	{
		printf_s("Can not get host name. WSAErrorCode=%d.\n", WSAGetLastError());
		WSACleanup();
		system("pause");
		return 3;
	}
	printf_s("\nHost name\t%s", hostName);

	hostent* host = gethostbyname(hostName);
	if (!host)
	{
		printf_s("gethostbyname faills. WSAErrorCode=%d.\n", WSAGetLastError());
		WSACleanup();
		system("pause");
		return 4;
	}
	
	sockaddr_in localHost = { 0 };
	localHost.sin_family = AF_INET;
	localHost.sin_addr.s_addr = *(u_long*)(host->h_addr);
	localHost.sin_port = htons(PORT_NUMBER);

	printf("\nHost IP\t\t%s", inet_ntoa(localHost.sin_addr));
	printf("\nHost port:\t%d\n", localHost.sin_port);

	gServerSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
	if (INVALID_SOCKET == gServerSocket)
	{
		printf_s("\nCan not create socket. WSAErrorCode=%d.", WSAGetLastError());
		WSACleanup();
		system("pause");
		return 5;
	}

	if (SOCKET_ERROR == bind(gServerSocket, (sockaddr*)&localHost, sizeof(localHost)) )
	{
		printf_s("\nFunction bind faills. WSAErrorCode=%d.\n", WSAGetLastError());
		if (SOCKET_ERROR == closesocket(gServerSocket))
		{
			printf_s("closesocket faills. WSAErrorCode=%d.\n", WSAGetLastError());
		}

		if (SOCKET_ERROR == WSACleanup())
		{
			printf_s("WSACleanup faills. WSAErrorCode=%d.\n", WSAGetLastError());
		}
		system("pause");
		return 6;
	}

	if (SOCKET_ERROR == listen(gServerSocket, SOMAXCONN))
	{
		printf_s("\nFunction listen faills. WSAErrorCode=%d.\n", WSAGetLastError());
		if (SOCKET_ERROR == closesocket(gServerSocket))
		{
			printf_s("closesocket faills. WSAErrorCode=%d.\n", WSAGetLastError());
		}

		if (SOCKET_ERROR == WSACleanup())
		{
			printf_s("WSACleanup faills. WSAErrorCode=%d.\n", WSAGetLastError());
		}
		system("pause");
		return 7;
	}

	while (TRUE)
	{
		sockaddr clientInfo = { 0 };
		int clientInfoSize = sizeof(clientInfo);
		SOCKET	 clientSocket = accept(gServerSocket, &clientInfo, &clientInfoSize);
		if (INVALID_SOCKET == clientSocket)
		{
			printf_s("Function accept faills. WSAErrorCode=%d.\n", WSAGetLastError());
			continue;
		}
		else
		{
			HANDLE socketThread = CreateThread(NULL,  NULL,
																		ClientQueryRoutine, 
																		(LPVOID)clientSocket,
																		0, NULL);
			if (!socketThread)
			{
				printf_s("CreateThread faills. ErrorCode=%d.\n", GetLastError());
				continue;
			}
			else
			{
				CloseHandle(socketThread);
			}
		}
	}

	if (SOCKET_ERROR == shutdown(gServerSocket, 2))
	{
		printf_s("shutdown faills. WSAErrorCode=%d.\n", WSAGetLastError());
	}

	if (SOCKET_ERROR == closesocket(gServerSocket))
	{
		printf_s("closesocket faills. WSAErrorCode=%d.\n", WSAGetLastError());
	}

	if (SOCKET_ERROR == WSACleanup())
	{
		printf_s("WSACleanup faills. WSAErrorCode=%d.\n", WSAGetLastError());
	}
	system("pause");
	return 0;
}