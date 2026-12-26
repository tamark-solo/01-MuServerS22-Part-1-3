//////////////////////////////////////////////////////////////////////
// CrashRecorder.cpp
#include "stdafx.h"
#include "CrashRecorder.h"

static volatile LONG g_lCrashRecordCount = 0;
static DWORD g_dwCrashRecordAddress[CRASHRECORDER_MAX_RECORD] = { 0 };

// first in, last called: the handlers of the main and of the protector see the exception before
void CCrashRecorder::Init()
{
	AddVectoredExceptionHandler(0, &CCrashRecorder::Handler);
}

// a call of the main ends right before the address
bool CCrashRecorder::IsReturnAddress(DWORD dwAddress)
{
	BYTE btCode[7] = { 0 };

	if (dwAddress < CRASHRECORDER_MAIN_BEGIN + 7 || dwAddress >= CRASHRECORDER_MAIN_END ||
		ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(dwAddress - 7), btCode, sizeof(btCode), NULL) == FALSE)
	{
		return false;
	}

	return btCode[2] == 0xE8 || (btCode[5] == 0xFF && (btCode[6] & 0x38) == 0x10) || (btCode[4] == 0xFF && (btCode[5] & 0x38) == 0x10) ||
		(btCode[1] == 0xFF && (btCode[2] & 0x38) == 0x10);
}

LONG CALLBACK CCrashRecorder::Handler(EXCEPTION_POINTERS* lpInfo)
{
	EXCEPTION_RECORD* lpRecord = lpInfo->ExceptionRecord;
	CONTEXT* lpContext = lpInfo->ContextRecord;
	DWORD dwCode = lpRecord->ExceptionCode;

	if (dwCode != EXCEPTION_ACCESS_VIOLATION && dwCode != EXCEPTION_ILLEGAL_INSTRUCTION && dwCode != EXCEPTION_INT_DIVIDE_BY_ZERO &&
		dwCode != EXCEPTION_STACK_OVERFLOW && dwCode != 0xC0000409)
	{
		return EXCEPTION_CONTINUE_SEARCH;
	}

	DWORD dwAddress = (DWORD)lpRecord->ExceptionAddress;

	for (int i = 0; i < CRASHRECORDER_MAX_RECORD; i++)
	{
		if (g_dwCrashRecordAddress[i] == dwAddress)
		{
			return EXCEPTION_CONTINUE_SEARCH;
		}
	}

	LONG lIndex = InterlockedIncrement(&g_lCrashRecordCount) - 1;

	if (lIndex < 0 || lIndex >= CRASHRECORDER_MAX_RECORD)
	{
		return EXCEPTION_CONTINUE_SEARCH;
	}

	g_dwCrashRecordAddress[lIndex] = dwAddress;

	// wsprintfA and the file API only: the heap of the CRT may be the broken part
	static char szText[2048];
	char szModule[MAX_PATH] = "?";
	HMODULE hModule = NULL;
	SYSTEMTIME st;

	if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)dwAddress, &hModule) != FALSE)
	{
		char szPath[MAX_PATH] = { 0 };

		GetModuleFileNameA(hModule, szPath, sizeof(szPath) - 1);

		const char* lpszName = strrchr(szPath, '\\');	// the folder can hold the name of the player

		lstrcpynA(szModule, (lpszName != NULL) ? lpszName + 1 : szPath, 64);
	}

	GetLocalTime(&st);

	int iLen = wsprintfA(szText, "[%04d-%02d-%02d %02d:%02d:%02d] code %08X at %08X (%s+%X) access %d %08X\r\n"
		"  eax %08X ebx %08X ecx %08X edx %08X esi %08X edi %08X ebp %08X esp %08X\r\n  calls:",
		st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, dwCode, dwAddress, szModule, dwAddress - (DWORD)hModule,
		(lpRecord->NumberParameters > 0) ? (int)lpRecord->ExceptionInformation[0] : -1,
		(lpRecord->NumberParameters > 1) ? (DWORD)lpRecord->ExceptionInformation[1] : 0,
		lpContext->Eax, lpContext->Ebx, lpContext->Ecx, lpContext->Edx, lpContext->Esi, lpContext->Edi, lpContext->Ebp, lpContext->Esp);

	int iCount = 0;

	for (DWORD i = 0; i < CRASHRECORDER_MAX_STACK && iCount < CRASHRECORDER_MAX_RETURN; i += 4)
	{
		DWORD dwValue = 0;

		if (ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(lpContext->Esp + i), &dwValue, sizeof(dwValue), NULL) == FALSE)
		{
			break;
		}

		if (CCrashRecorder::IsReturnAddress(dwValue) == true)
		{
			iLen += wsprintfA(szText + iLen, " %08X", dwValue);
			iCount++;
		}
	}

	iLen += wsprintfA(szText + iLen, "\r\n");

	HANDLE hFile = CreateFileA(CRASHRECORDER_FILE, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

	if (hFile != INVALID_HANDLE_VALUE)
	{
		DWORD dwWritten = 0;

		WriteFile(hFile, szText, iLen, &dwWritten, NULL);
		CloseHandle(hFile);
	}

	return EXCEPTION_CONTINUE_SEARCH;
}
