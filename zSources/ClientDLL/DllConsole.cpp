//////////////////////////////////////////////////////////////////////
// DllConsole.cpp
#include "stdafx.h"
#include "DllConsole.h"
#include <stdio.h>
#include <time.h>

CDllConsole gDllConsole;

HANDLE Console::m_hOutput = NULL;

// dump 10D1CDC0: the window rectangle is { sLeft, sTop, sWidth, sHeight } as the dump passes it
Console::Console(const char* lpszTitle, short sLeft, short sTop, short sWidth, short sHeight)
{
	this->m_bEnabled = false;
	this->m_btUnused1C = 0;
	memset(&this->m_Info, 0, sizeof(this->m_Info));

	Console::Alloc();

	if (m_hOutput == NULL || m_hOutput == INVALID_HANDLE_VALUE)
	{
		m_hOutput = CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL, CONSOLE_TEXTMODE_BUFFER, NULL);
	}

	if (m_hOutput == NULL || m_hOutput == INVALID_HANDLE_VALUE)
	{
		return;
	}

	COORD Size = { sWidth, sHeight };

	SetConsoleScreenBufferSize(m_hOutput, Size);

	SMALL_RECT Rect = { sLeft, sTop, sWidth, sHeight };

	SetConsoleWindowInfo(m_hOutput, TRUE, &Rect);
	SetConsoleCtrlHandler(&Console::CtrlHandler, TRUE);

	CONSOLE_SCREEN_BUFFER_INFO Info;

	this->GetInfo(&Info);
	this->SetTitle(lpszTitle);

	SetConsoleActiveScreenBuffer(m_hOutput);

	this->m_bEnabled = true;
	this->m_btUnused1C = 0;

	SetConsoleOutputCP(CP_UTF8);
}

// dump 10D1CE90
Console::~Console()
{
	Console::Free();

	// Native closes the current shared value unconditionally and keeps it afterward.
	CloseHandle(m_hOutput);
}

// dump 10D1CED0
bool Console::Alloc()
{
	return AllocConsole() == TRUE;
}

// dump 10D1CF10
bool Console::Free()
{
	return FreeConsole() == TRUE;
}

// dump 10D1CEE0
BOOL WINAPI Console::CtrlHandler(DWORD dwCtrlType)
{
	return TRUE;
}

// dump 10D1CF20
void Console::GetInfo(CONSOLE_SCREEN_BUFFER_INFO* lpInfo)
{
	GetConsoleScreenBufferInfo(m_hOutput, &this->m_Info);

	*lpInfo = this->m_Info;
}

// dump 10D1CF70
bool Console::SetTitle(const char* lpszTitle)
{
	return SetConsoleTitleA(lpszTitle) == TRUE;
}

// dump 10D1CEF0
bool Console::Refresh()
{
	SetConsoleActiveScreenBuffer(m_hOutput);

	return FlushConsoleInputBuffer(m_hOutput) == TRUE;
}

// dump 10D1CF50
void Console::SetColor(int iText, int iBack)
{
	SetConsoleTextAttribute(m_hOutput, (WORD)((iBack << 4) | iText));
}

// dump 10D2ECA0
CDllConsole::CDllConsole()
{
	this->m_lpConsole = NULL;
#ifdef IGC_DEBUG_CONSOLE
	this->m_lpLogFile = NULL;
#endif
	InitializeCriticalSection(&this->m_csLock);
}

// dump 10D2EE40
CDllConsole::~CDllConsole()
{
	if (this->m_lpConsole != NULL)
	{
		delete this->m_lpConsole;

		this->m_lpConsole = NULL;
	}

#ifdef IGC_DEBUG_CONSOLE
	if (this->m_lpLogFile != NULL)
	{
		fclose(this->m_lpLogFile);
		this->m_lpLogFile = NULL;
	}
#endif

	DeleteCriticalSection(&this->m_csLock);
}

// dump 10D2EE60
void CDllConsole::Init(const char* lpszTitle)
{
	if (this->m_lpConsole != NULL)
	{
		return;
	}

	// Local addition: the dump reads [Lua] DisableDebugConsole without using it. Setup calls Init before the config is loaded, so the
	// value is read here; without the console Log and SetTitle do nothing and no log file is written
	if (GetPrivateProfileIntA("Lua", "DisableDebugConsole", 0, ".\\config.ini") != 0)
	{
		return;
	}

#ifdef IGC_DEBUG_CONSOLE
	this->m_lpConsole = new Console("Main [IGC.dll DEBUG]", 0, 0, DLLCONSOLE_WIDTH, DLLCONSOLE_HEIGHT);

	if (this->m_lpLogFile == NULL)
	{
		fopen_s(&this->m_lpLogFile, DLLCONSOLE_LOG_FILE, "a");
	}

	HWND hCon = GetConsoleWindow();
	if (hCon != NULL)
	{
		ShowWindow(hCon, SW_SHOW);
	}

	this->LogColor(14, "=== IGC.dll DEBUG CONSOLE (%s %s) ===", __DATE__, __TIME__);
#else
	this->m_lpConsole = new Console(lpszTitle, 0, 0, DLLCONSOLE_WIDTH, DLLCONSOLE_HEIGHT);
#endif
}

// part of 10D2ECE0 / 10D2EEF0: "hh:mm:ss " (wsprintfA of asctime + 11) followed by the text (vsprintf in the dump, bounded
// here)
void CDllConsole::FormatLine(char* lpszLine, int iSize, const char* lpszFormat, va_list lpArgs)
{
	if (lpszLine == NULL || iSize <= 0)
	{
		return;
	}

	lpszLine[0] = 0;
	char szText[DLLCONSOLE_TEXT_SIZE] = { 0 };
	time_t Time;
	tm LocalTime;
	char szTime[26] = { 0 };

	// Preserve the original prefix on success; omit it if the clock cannot format it.
	if (time(&Time) != (time_t)-1 && localtime_s(&LocalTime, &Time) == 0 &&
		asctime_s(szTime, sizeof(szTime), &LocalTime) == 0)
	{
		_snprintf_s(lpszLine, iSize, _TRUNCATE, DLLCONSOLE_TIME_FORMAT, szTime + 11);
	}

	_vsnprintf_s(szText, sizeof(szText), _TRUNCATE, (lpszFormat != NULL) ? lpszFormat : "", lpArgs);
	strncat_s(lpszLine, iSize, szText, _TRUNCATE);
}

void CDllConsole::WriteLine(int iColor, const char* lpszLine)
{
	EnterCriticalSection(&this->m_csLock);

	if (this->m_lpConsole != NULL && this->m_lpConsole->m_bEnabled != false)
	{
		DWORD dwWritten = 0;
		char cNewLine = '\n';

		this->m_lpConsole->SetColor(iColor, DLLCONSOLE_COLOR_BACK);
		WriteConsoleA(Console::m_hOutput, lpszLine, (DWORD)strlen(lpszLine), &dwWritten, NULL);
		WriteConsoleA(Console::m_hOutput, &cNewLine, 1, &dwWritten, NULL);
		this->m_lpConsole->Refresh();
		this->m_lpConsole->SetColor(DLLCONSOLE_COLOR_TEXT, DLLCONSOLE_COLOR_BACK);
	}

#ifdef IGC_DEBUG_CONSOLE
	if (this->m_lpLogFile != NULL)
	{
		fprintf(this->m_lpLogFile, "%s\n", lpszLine);
		fflush(this->m_lpLogFile);
	}
#endif

	LeaveCriticalSection(&this->m_csLock);
}

// dump 10D2ECE0: the dump reads the console without a check (Init always creates it); it is checked here
void CDllConsole::Log(const char* lpszFormat, ...)
{
	if (this->m_lpConsole == NULL)
	{
		return;
	}

	char szLine[DLLCONSOLE_TEXT_SIZE];

	va_list lpArgs;

	va_start(lpArgs, lpszFormat);

	this->FormatLine(szLine, sizeof(szLine), lpszFormat, lpArgs);

	va_end(lpArgs);

	this->WriteLine(DLLCONSOLE_COLOR_TEXT, szLine);
}

void CDllConsole::LogColor(int iColor, const char* lpszFormat, ...)
{
	if (this->m_lpConsole == NULL)
	{
		return;
	}

	char szLine[DLLCONSOLE_TEXT_SIZE];

	va_list lpArgs;

	va_start(lpArgs, lpszFormat);

	this->FormatLine(szLine, sizeof(szLine), lpszFormat, lpArgs);

	va_end(lpArgs);

	this->WriteLine(iColor, szLine);
}

// dump 10D2EEF0: the dump reads the console without a check; it is checked here
bool CDllConsole::SetTitle(const char* lpszFormat, ...)
{
	if (this->m_lpConsole == NULL)
	{
		return false;
	}

	char szLine[DLLCONSOLE_TEXT_SIZE];

	va_list lpArgs;

	va_start(lpArgs, lpszFormat);

	this->FormatLine(szLine, sizeof(szLine), lpszFormat, lpArgs);

	va_end(lpArgs);

	return this->m_lpConsole->SetTitle(szLine);
}
