#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

double function(double x)
{
	return x * x;
}

typedef double(*FUNC)(double);

struct Integral
{
	const double a;
	const double b;
	const int n;
	const FUNC	function;
};

double gIntegral = 0;

DWORD WINAPI ThreadFunction(_In_ LPVOID Parameter)
{
	Integral* const context = (Integral*)Parameter;
	FUNC const function = context->function;
	double sum = 0;
	double h = ( context->b - context->a ) / context->n;
	double x = context->a;
	for ( int i = 0; i < context->n; i++ )
	{
		sum += function(x);
		x += h;
	}
	gIntegral += sum * h;

	ExitThread(0);
}

int wmain(int argc, wchar_t** argv, wchar_t** env)
{
	SetConsoleOutputCP(65001); 
	SetConsoleCP(65001);
	system("cls");

	Integral task[4] = {
									{ 0, 25, 100000000, &function }, 
									{ 25, 50, 100000000, &function },
									{ 50, 75, 100000000, &function },
									{ 75, 100, 100000000, &function }
	};

	HANDLE	threadsPool[_countof(task)] = { NULL };
	DWORD exitCode = 0;

	for ( int i = 0; i < _countof(threadsPool); i++ )
	{
		threadsPool[i] = CreateThread(NULL, NULL, ThreadFunction, ( LPVOID )&task[i], NULL, NULL);
		if ( !threadsPool[i] )
		{
			wprintf_s(L"Can't create thread %d. Error code %d", i, GetLastError());
			return 1;
		}
	}
/*
	int i = 0;
	while (i < _countof(threadsPool))
	{
		Sleep(100);
		if ( GetExitCodeThread(threadsPool[i], &exitCode) )
		{
			if ( STILL_ACTIVE == exitCode )
			{
				i = 0;
				continue;
			}
		}
		i++;
	}
*/
	DWORD result = WaitForMultipleObjects(_countof(threadsPool), threadsPool, TRUE, INFINITE);
	if( (WAIT_FAILED == result) || (WAIT_TIMEOUT == result))
		wprintf_s(L"WaitForMultipleObjects failed. Errorcode = %d\n", GetLastError());
	else
		wprintf_s(L"Integral = %0.6f\n", gIntegral);

	for ( int i = 0; i < _countof(threadsPool); i++ )
	{
		CloseHandle(threadsPool[i]);
	}

	system("pause");
	return 0;
}