//////////////////////////////////////////////////////////////////////
// ServerParts.cpp
// The few server functions that the shared files (SessionCryptor.cpp, ProtocolTranslate.cpp) call.
#include "stdafx.h"
#include "TLog.h"

TLog g_Log;

TLog::TLog() {}
TLog::~TLog() {}
void TLog::Add(char* szLog, ...) {}
void TLog::AddC(TColor::T tColor, char* szLog, ...)
{
	char szText[1024];
	va_list pArg;
	va_start(pArg, szLog);
	_vsnprintf_s(szText, _TRUNCATE, szLog, pArg);
	va_end(pArg);
	printf("[shared code] %s\n", szText);
}

int ServerRand()
{
	static std::mt19937 Generator(GetTickCount());
	return (int)(Generator() & 0x7FFF);
}

DWORD GetLargeRand()
{
	return (DWORD)ServerRand() << 17 ^ (DWORD)ServerRand() << 8 ^ (DWORD)ServerRand();
}
