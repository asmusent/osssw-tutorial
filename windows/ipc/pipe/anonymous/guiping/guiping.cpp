#include "framework.h"
#include "guiping.h"

#define MAX_LOADSTRING 100

//Global variables:
HINSTANCE instance = nullptr;                                               //current instance
WCHAR mainWndTitle[MAX_LOADSTRING] = {L"\0"};           //Title bar text
WCHAR mainWndClassName[MAX_LOADSTRING] = { L"\0" };//main window class name

//Declarations of functions included in this code module:
ATOM                RegisterWindowClass(HINSTANCE Instance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK Ping(HWND, UINT, WPARAM, LPARAM);

int APIENTRY wWinMain(_In_ HINSTANCE Instance,
                     _In_opt_ HINSTANCE PrevInstance,
                     _In_ LPWSTR    CmdLine,
                     _In_ int       CmdShow)
{
    UNREFERENCED_PARAMETER(PrevInstance);
    UNREFERENCED_PARAMETER(CmdLine);

    //Initializing global strings
    LoadStringW(Instance, IDS_APP_TITLE, mainWndTitle, MAX_LOADSTRING);
    LoadStringW(Instance, IDC_GUIPING, mainWndClassName, MAX_LOADSTRING);
    RegisterWindowClass(Instance);

    //Perform application initialization:
    if (!InitInstance (Instance, CmdShow))
    {
        return FALSE;
    }

    HACCEL acceleratorsTable = LoadAccelerators(Instance, MAKEINTRESOURCE(IDC_GUIPING));

    MSG message = {0};

    //Main Message Cycle:
    while (GetMessage(&message, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(message.hwnd, acceleratorsTable, &message))
        {
            TranslateMessage(&message);
            DispatchMessage(&message);
        }
    }

    return (int) message.wParam;
}

//RegisterWindowClass() registers a window class.
ATOM RegisterWindowClass(HINSTANCE Instance)
{
    WNDCLASSEXW windowClassEx = {0};
    windowClassEx.cbSize = sizeof(WNDCLASSEX);

    windowClassEx.style = CS_HREDRAW | CS_VREDRAW;
    windowClassEx.lpfnWndProc = WndProc;
    windowClassEx.cbClsExtra = 0;
    windowClassEx.cbWndExtra = 0;
    windowClassEx.hInstance = Instance;
    windowClassEx.hIcon = LoadIcon(Instance, MAKEINTRESOURCE(IDI_GUIPING));
    windowClassEx.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClassEx.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
    windowClassEx.lpszMenuName = MAKEINTRESOURCEW(IDC_GUIPING);
    windowClassEx.lpszClassName = mainWndClassName;
    windowClassEx.hIconSm = LoadIcon(windowClassEx.hInstance, MAKEINTRESOURCE(IDI_SMALL));
    return RegisterClassExW(&windowClassEx);
}

//InitInstance(HINSTANCE, int) saves the instance handle and creates the main window
//This function stores the instance handle in a global variable 
//and creates and displays the program's main window.
BOOL InitInstance(HINSTANCE Instance, int CmdShow)
{
   instance = Instance; //Store the instance handle in a global variable

   HWND window = CreateWindowW(mainWndClassName, mainWndTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, Instance, nullptr);

   if (!window)
   {
      return FALSE;
   }

   ShowWindow(window, CmdShow);
   UpdateWindow(window);

   return TRUE;
}

//WndProc(HWND, UINT, WPARAM, LPARAM)
//processes messages in the main window.
//
//  WM_COMMAND  - process the application menu
//  WM_DESTROY  - send a message to exit and return
//
LRESULT CALLBACK WndProc(HWND Window, UINT Message, WPARAM wParam, LPARAM lParam)
{
    switch (Message)
    {
    case WM_COMMAND:
        {
            switch ( LOWORD(wParam) )
            {
            case IDM_ABOUT:
                ShellAboutW(NULL, mainWndTitle, mainWndTitle, NULL);
                break;
            case IDM_PING:
                DialogBox(instance, MAKEINTRESOURCE(IDD_PING_DIALOG), Window, Ping);
                break;
            case IDM_EXIT:
                DestroyWindow(Window);
                break;
            default:
                return DefWindowProc(Window, Message, wParam, lParam);
            }
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

//+++++++++++++++++++++++++++++++++++++++++++++++++
//Message handler for the "Ping" window.
INT_PTR CALLBACK Ping(HWND PingParamDlg, UINT Message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);

    SECURITY_ATTRIBUTES security = {0};
    HANDLE readingPipe = nullptr;
    HANDLE writingPipe = nullptr;

    char stdOutBuffer[4096] = {0};
    char outputBuffer[_countof(stdOutBuffer)] = { 0 };

    STARTUPINFOA startInfo = { 0 };
    PROCESS_INFORMATION processInfo = { 0 };
    char command[MAX_PATH] = "cmd.exe /c ping.exe ";
    char IP[18] = {0};

    DWORD bytesTransfered = 0;

    switch (Message)
    {
        case WM_INITDIALOG:
            return (INT_PTR)TRUE;
        case WM_COMMAND:
            if ( IDCANCEL == LOWORD(wParam) )
            {
                EndDialog(PingParamDlg, LOWORD(wParam));
                return (INT_PTR) TRUE;
            }
            else if ( IDOK == LOWORD(wParam) )
            {
                security.lpSecurityDescriptor = nullptr;
                security.bInheritHandle = TRUE;
                CreatePipe(&readingPipe, &writingPipe, &security, sizeof(stdOutBuffer));

                GetStartupInfoA(&startInfo);
                startInfo.hStdOutput = writingPipe;
                startInfo.hStdError = writingPipe;
                startInfo.wShowWindow = SW_HIDE;
                startInfo.dwFlags = STARTF_USESHOWWINDOW + STARTF_USESTDHANDLES;
                GetDlgItemTextA(PingParamDlg, IDC_IPADDRESS, IP, sizeof(IP));
                StringCchCatA(command, _countof(command), IP);

                if ( CreateProcessA(
                    NULL,				// No module name (use command line)
                    command,		// Command line
                    NULL,				// Process handle not inheritable
                    NULL,				// Thread handle not inheritable
                    TRUE,			// Set handle inheritance to TRUE
                    CREATE_NEW_CONSOLE,	// The new process has a new console, instead of inheriting its parent's console (the default)
                    NULL,				// Use parent's environment block
                    NULL,				// Use parent's starting directory
                    &startInfo,		// Pointer to STARTUPINFO structure
                    &processInfo) )	// Pointer to PROCESS_INFORMATION structure
                {
                    WaitForSingleObject(processInfo.hProcess, INFINITE);
                    CloseHandle(processInfo.hThread);
                    CloseHandle(processInfo.hProcess);

                    RtlZeroMemory(&stdOutBuffer, sizeof(stdOutBuffer));
                    ReadFile(readingPipe, &stdOutBuffer, sizeof(stdOutBuffer), &bytesTransfered, NULL);

                    RtlZeroMemory(&outputBuffer, sizeof(outputBuffer));
                    OemToCharBuffA(stdOutBuffer, outputBuffer, sizeof(outputBuffer));
                    SetDlgItemTextA(PingParamDlg, IDC_EDIT, outputBuffer);
                    return (INT_PTR) TRUE;
                }
            }
        default:
            break;
    }
    return (INT_PTR)FALSE;
}
