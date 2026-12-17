#include "../interface.h"

int wmain(int argc, wchar_t** argv)
{
	AllocConsole();
	SetConsoleOutputCP(65001); 
	SetConsoleCP(65001);
	SetConsoleTitle(L"TCP message server client");
	system("cls");

	WSADATA wsaData = { 0 };
	int wsaStartupResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
	// If successful, the WSAStartup function returns zero. 
	// Otherwise, it returns one of the error codes listed below.
	// The WSAStartup function directly returns the extended error code in the return value for this function.
	// A call to the WSAGetLastError function is not needed and should not be used.
	if (wsaStartupResult)
	{
		printf_s("\nWSAStartup fails with error code=%d.\n", wsaStartupResult);
		system("pause");
		return 1;
	}
	// wVersion
	// Type: WORD
	// The version of the Windows Sockets specification that the Ws2_32.dll 
	// expects the caller to use.
	// The high - order byte specifies the minor version number; 
	// the low - order byte specifies the major version number
	if ((LOBYTE(wsaData.wVersion) != 2) || (HIBYTE(wsaData.wVersion) != 2))
	{
		printf_s("\nThe Winsock 2.2 dll not found.\n");
		WSACleanup();
		system("pause");
		return 2;
	}
	printf_s("\n%s", &wsaData.szDescription);
	printf_s("\n%s", &wsaData.szSystemStatus);

	SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
	if (INVALID_SOCKET == clientSocket)
	{
		printf_s("\nCan not create socket. WSAErrorCode=%d.", WSAGetLastError());
		if (SOCKET_ERROR == WSACleanup())
		{
			printf_s("\nWSACleanup faills. WSAErrorCode=%d.\n", WSAGetLastError());
		}
		system("pause");
		return 3;
	}

	sockaddr_in server = { 0 };
	server.sin_family = AF_INET;
	server.sin_port = htons(PORT_NUMBER);
	server.sin_addr.s_addr = inet_addr(IP_ADDR);
	if (INADDR_NONE == server.sin_addr.s_addr)
	{
		if (SOCKET_ERROR == closesocket(clientSocket))
		{
			printf_s("\nclosesocket faills. WSAErrorCode=%d.\n", WSAGetLastError());
		}

		if (SOCKET_ERROR == WSACleanup())
		{
			printf_s("\nWSACleanup faills. WSAErrorCode=%d.\n", WSAGetLastError());
		}
		system("pause");
		return 4;
	}
	
	if (SOCKET_ERROR == connect(clientSocket, (sockaddr*)&server, sizeof(server)))
	{
		printf_s("\nConnect failed. WSAErrorCode=%d.\n", WSAGetLastError());

		if (SOCKET_ERROR == closesocket(clientSocket))
		{
			printf_s("\nclosesocket faills. WSAErrorCode=%d.\n", WSAGetLastError());
		}

		if (SOCKET_ERROR == WSACleanup())
		{
			printf_s("\nWSACleanup faills. WSAErrorCode=%d.\n", WSAGetLastError());
		}
		system("pause");
		return 5;
	}

	printf_s("\nEnter \"exit\" to shutdown client.\n");
	
	while (TRUE)
	{
		char outputBuffer[BUFFER_SIZE] = { 0 };

		printf_s("# ? ");
		if (EOF == scanf_s("%s", outputBuffer, (unsigned int)_countof(outputBuffer)))
		{
			printf_s("\nFailed to get the command");
			continue;
		}
		
		send(clientSocket, outputBuffer, lstrlenA(outputBuffer)+1, NULL);

		if (!_stricmp(outputBuffer, "exit"))
			break;
	}

	if (SOCKET_ERROR == shutdown(clientSocket, 2) )
	{
		wprintf_s(L"\nshutdown faills. WSAErrorCode=%d.", WSAGetLastError());
	}

	if (SOCKET_ERROR == closesocket(clientSocket))
	{
		wprintf_s(L"\nclosesocket faills. WSAErrorCode=%d.", WSAGetLastError());
	}

	if (SOCKET_ERROR == WSACleanup())
	{
		wprintf_s(L"\nWSACleanup faills. WSAErrorCode=%d.", WSAGetLastError());
	}

	system("pause");
	return 0;
}