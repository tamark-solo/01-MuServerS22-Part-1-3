//////////////////////////////////////////////////////////////////////
// CrashRecorder.h
// Not in the IGC dump: writes the place of a crash of the main to MuCrash.log (address, registers, return addresses), so that a
// report of a player can be traced in unpacked_main.exe. No player data is written.
#ifndef CRASHRECORDER_H
#define CRASHRECORDER_H

#define CRASHRECORDER_FILE			".\\MuCrash.log"
#define CRASHRECORDER_MAX_RECORD	8	// per run: the protector raises exceptions that it handles itself
#define CRASHRECORDER_MAX_STACK		4096	// bytes of the stack searched for return addresses
#define CRASHRECORDER_MAX_RETURN	32
#define CRASHRECORDER_MAX_FRAME		24	// callers of an invalid parameter
#define CRASHRECORDER_MODULE_SIZE	64
#define CRASHRECORDER_MAIN_BEGIN	0x00401000	// code of the main 1.21.28.0
#define CRASHRECORDER_MAIN_END		0x01D52000

class CCrashRecorder
{
public:
	static void Init();

private:
	static LONG CALLBACK Handler(EXCEPTION_POINTERS* lpInfo);
	static void __cdecl InvalidParameter(const wchar_t* lpszExpression, const wchar_t* lpszFunction, const wchar_t* lpszFile, unsigned int iLine, uintptr_t dwReserved);
	static bool IsReturnAddress(DWORD dwAddress);
	static HMODULE GetModule(DWORD dwAddress, char* lpszModule);
	static void Write(const char* lpszText, int iLen);
};

#endif
