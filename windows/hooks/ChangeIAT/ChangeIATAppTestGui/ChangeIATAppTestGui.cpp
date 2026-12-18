#include "framework.h"
#include "ChangeIATAppTestGui.h"

#define MAX_LOADSTRING 100

// Глобальні змінні:
HINSTANCE instance = nullptr;                          // Поточний екземпляр
HMENU menu = nullptr;                                     // Меню головного вікна
WCHAR mainWndTitle[MAX_LOADSTRING] = { 0 };       // Текст рядка заголовка
WCHAR mainWndClassName[MAX_LOADSTRING] = { 0 };     // Ім'я класу головного вікна

// Оголошення функцій, включених у цей модуль коду:
ATOM RegisterWindowClass(HINSTANCE Instance);
BOOL InitInstance(HINSTANCE, int);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

int APIENTRY wWinMain(_In_ HINSTANCE Instance,
                     _In_opt_   HINSTANCE PrevInstance,
                     _In_       LPWSTR    CmdLine,
                     _In_       int CmdShow)
{
    UNREFERENCED_PARAMETER(PrevInstance);
    UNREFERENCED_PARAMETER(CmdLine);

    // Ініціалізація глобальних рядків
    LoadStringW(Instance, IDS_APP_TITLE, mainWndTitle, MAX_LOADSTRING);
    LoadStringW(Instance, IDS_MAIN_WINDOW, mainWndClassName, MAX_LOADSTRING);
    RegisterWindowClass(Instance);

    // Виконати ініціалізацію програми:
    if (!InitInstance(Instance, CmdShow))
    {
        return FALSE;
    }

    HACCEL acceleratorsTable = LoadAccelerators(Instance, MAKEINTRESOURCE(IDA_MAINMENU));

    MSG message = {0};

    // Цикл основного повідомлення:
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

//Реєструє клас вікна.
ATOM RegisterWindowClass(HINSTANCE Instance)
{
    WNDCLASSEXW windowClassEx;
    windowClassEx.cbSize = sizeof(WNDCLASSEX);
    windowClassEx.style = CS_HREDRAW | CS_VREDRAW;
    windowClassEx.lpfnWndProc = WndProc;
    windowClassEx.cbClsExtra = 0;
    windowClassEx.cbWndExtra = 0;
    windowClassEx.hInstance = Instance;
    windowClassEx.hIcon = LoadIcon(Instance, MAKEINTRESOURCE(IDI_APP_GUI));
    windowClassEx.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClassEx.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
    windowClassEx.lpszMenuName = MAKEINTRESOURCEW(IDM_MAINMENU);
    windowClassEx.lpszClassName = mainWndClassName;
    windowClassEx.hIconSm = LoadIcon(windowClassEx.hInstance, MAKEINTRESOURCE(IDI_SMALL));
    return RegisterClassExW(&windowClassEx);
}

// Зберігає маркер екземпляра та створює головне вікно
// У цій функції маркер екземпляра зберігається у глобальній змінній, а також
// створюється та виводиться головне вікно програми.
BOOL InitInstance(HINSTANCE Instance, int CmdShow)
{
   instance = Instance; // Зберегти маркер екземпляра у глобальній змінній

   HWND window = CreateWindowW(mainWndClassName, mainWndTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, Instance, nullptr);

   if (!window)
      return FALSE;

   menu = GetMenu(window);
   EnableMenuItem(menu, IDM_UNLOAD, MF_BYCOMMAND | MF_GRAYED);
   ShowWindow(window, CmdShow);
   UpdateWindow(window);

   return TRUE;
}

//Обробляє повідомлення у головному вікні.
// WM_COMMAND - обробити меню програми
// WM_DESTROY - надіслати повідомлення про вихід та повернутися
LRESULT CALLBACK WndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    static HMODULE dll = nullptr;
    switch (message)
    {
    case WM_COMMAND:
        {
            // Розібрати вибір у меню:
            switch ( LOWORD(wParam) )
            {
            case IDM_LOAD:
                dll = LoadLibrary(L"ChangeIATApp.dll");
                if ( dll )
                {
                    EnableMenuItem(menu, IDM_UNLOAD, MF_BYCOMMAND | MF_ENABLED);
                    EnableMenuItem(menu, IDM_LOAD, MF_BYCOMMAND | MF_GRAYED);
                    DrawMenuBar(window);
               }
                break;
            case IDM_TEST:
                MessageBox(NULL,
                    L"The MessageBox function was NOT intercepted.",
                    nullptr, MB_OK | MB_ICONERROR | MB_SYSTEMMODAL);
                break;
            case IDM_UNLOAD:
                if ( dll )
                {
                    if ( FreeLibrary(dll) )
                    {
                        EnableMenuItem(menu, IDM_UNLOAD, MF_BYCOMMAND | MF_GRAYED);
                        EnableMenuItem(menu, IDM_LOAD, MF_BYCOMMAND | MF_ENABLED);
                        DrawMenuBar(window);
                    }
                }
                break;
            case IDM_HELP:
                MessageBox(window, L"Д О В І Д К А", L"Д О В І Д К А",
                                    MB_APPLMODAL | MB_OK | MB_ICONINFORMATION);
                break;
            case IDM_ABOUT:
                ShellAboutW(NULL, mainWndTitle, NULL, NULL);
                break;
            case IDM_EXIT:
                DestroyWindow(window);
                break;
            default:
                return DefWindowProc(window, message, wParam, lParam);
            }
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(window, message, wParam, lParam);
    }
    return 0;
}
