//////////////////////////////////////////////////////////////////////
// Main.cpp
// BotTest.exe [-bots 8] [-first 1] [-minutes 60] [-root C:\MuServer] [-client MuClient] [-server 127.0.0.1] [-port 56900] [-report folder]
// Simulated players for the running server; see README.md.
#include "stdafx.h"
#include <deque>
#include "Bot.h"

static std::string ReadIni(const std::string& strFile, const char* lpszKey)
{
	std::ifstream In(strFile);
	std::string strLine;

	while (std::getline(In, strLine))
	{
		size_t iEqual = strLine.find('=');

		if (iEqual == std::string::npos)
		{
			continue;
		}

		std::string strName = strLine.substr(0, iEqual);
		strName.erase(strName.find_last_not_of(" \t") + 1);

		if (strName == lpszKey)
		{
			std::string strValue = strLine.substr(iEqual + 1);
			size_t iStart = strValue.find_first_not_of(" \t");
			strValue = (iStart == std::string::npos) ? "" : strValue.substr(iStart);
			return strValue.substr(0, strValue.find_first_of(" \t;\r"));
		}
	}

	return "";
}

// the accounts of the bots share one password, made at the first start and kept next to the program
static std::string BotPassword(const std::string& strFile)
{
	std::string strPassword;
	std::ifstream(strFile) >> strPassword;

	if (strPassword.empty())
	{
		std::random_device Device;
		static const char szChars[] = "abcdefghjkmnpqrstuvwxyz23456789";

		for (int i = 0; i < 10; i++)
		{
			strPassword += szChars[Device() % (sizeof(szChars) - 1)];
		}

		std::ofstream(strFile) << strPassword;
	}

	return strPassword;
}

void WriteMixTable();	// Mixes.cpp

static volatile bool g_bStop = false;

static BOOL WINAPI OnConsole(DWORD)
{
	g_bStop = true;
	Sleep(4000);
	return TRUE;
}

// new lines of the server logs that look like a problem
static void WatchServerLogs(const std::string& strServerRoot)
{
	static std::map<std::string, __int64> Position;
	static const char* Words[] = { "rror", "ERROR", "ANTI-HACK", "Anti-HACK", "Anti-Hack", "INVALID", "Exception", "exception", "UNKNOWN", "Failed", "failed", "FAILED", "attempt to ", "traceback" };
	WIN32_FIND_DATAA Folder;
	HANDLE hFolder = FindFirstFileA((strServerRoot + "\\*").c_str(), &Folder);

	if (hFolder == INVALID_HANDLE_VALUE)
	{
		return;
	}

	do
	{
		std::string strName = Folder.cFileName;

		if ((Folder.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 || isdigit((BYTE)strName[0]) == 0)
		{
			continue;
		}

		std::string strLog = strServerRoot + "\\" + strName + "\\LOG";
		WIN32_FIND_DATAA File;
		HANDLE hFile = FindFirstFileA((strLog + "\\*.log").c_str(), &File);
		std::string strNewest;
		FILETIME Newest{};

		if (hFile == INVALID_HANDLE_VALUE)
		{
			continue;
		}

		do
		{
			if (CompareFileTime(&File.ftCreationTime, &Newest) > 0)	// a new file at every start and at midnight
			{
				Newest = File.ftCreationTime;
				strNewest = strLog + "\\" + File.cFileName;
			}
		}
		while (FindNextFileA(hFile, &File));

		FindClose(hFile);
		FILE* fp = strNewest.empty() ? NULL : _fsopen(strNewest.c_str(), "rb", _SH_DENYNO);

		if (fp == NULL)
		{
			continue;
		}

		_fseeki64(fp, 0, SEEK_END);
		__int64 iEnd = _ftelli64(fp);

		if (Position.count(strNewest) == 0)
		{
			Position[strNewest] = iEnd;	// only what happens from now on
		}

		__int64 iStart = Position[strNewest];

		if (iEnd > iStart)
		{
			std::string strText((size_t)min(iEnd - iStart, (__int64)4000000), 0);
			_fseeki64(fp, iStart, SEEK_SET);
			strText.resize(fread(&strText[0], 1, strText.size(), fp));
			size_t iLast = strText.rfind('\n');
			strText.resize(iLast == std::string::npos ? 0 : iLast + 1);
			Position[strNewest] = iStart + strText.size();
			std::istringstream In(strText);
			std::string strLine;

			while (std::getline(In, strLine))
			{
				for (const char* lpszWord : Words)
				{
					if (strLine.find(lpszWord) != std::string::npos && strLine.find("Terror") == std::string::npos && strLine.find("ErrorLevel") == std::string::npos && strLine.find("error-Level1") == std::string::npos &&
						strLine.find("gObjCalDistance INVALID") == std::string::npos)	// a monster walked on: every player makes these
					{
						g_Report.ServerProblem(strName, strLine.substr(0, 260));
						break;
					}
				}
			}
		}

		fclose(fp);
	}
	while (FindNextFileA(hFolder, &Folder));

	FindClose(hFolder);
}

int main(int argc, char** argv)
{
	int iBots = 8;
	int iFirst = 1;
	int iMinutes = 60;
	std::string strRoot = "C:\\MuServer";
	char szModule[MAX_PATH];
	GetModuleFileNameA(NULL, szModule, MAX_PATH);
	std::string strFolder = szModule;
	strFolder.resize(strFolder.rfind('\\'));
	std::string strReport = strFolder + "\\..\\BaoCao";
	std::string strClient = strFolder + "\\..\\..\\..\\MuClient";
	SetConsoleOutputCP(CP_UTF8);
	setvbuf(stdout, NULL, _IONBF, 0);

	for (int i = 1; i + 1 < argc; i += 2)
	{
		std::string strName = argv[i];

		if (strName == "-bots") iBots = max(1, min(60, atoi(argv[i + 1])));
		else if (strName == "-first") iFirst = max(1, atoi(argv[i + 1]));
		else if (strName == "-minutes") iMinutes = max(atoi(argv[i + 1]), atof(argv[i + 1]) > 0 ? 1 : 0);
		else if (strName == "-check") g_Config.bCheck = atoi(argv[i + 1]) != 0;
		else if (strName == "-lab") g_Config.bLab = atoi(argv[i + 1]) != 0;
		else if (strName == "-step") g_Config.iLabStep = atoi(argv[i + 1]);
		else if (strName == "-tries") g_Config.iTries = max(0, atoi(argv[i + 1]));
		else if (strName == "-focus") g_Config.iFocus = max(0, min(7, atoi(argv[i + 1])));
		else if (strName == "-skip")
		{
			std::ifstream In(argv[i + 1]);

			for (int iMix; In >> iMix;)
			{
				g_Config.Skip.insert(iMix);
			}
		}
		else if (strName == "-client") strClient = argv[i + 1];
		else if (strName == "-root") strRoot = argv[i + 1];
		else if (strName == "-server") g_Config.strServer = argv[i + 1];
		else if (strName == "-port") g_Config.iPort = atoi(argv[i + 1]);
		else if (strName == "-report") strReport = argv[i + 1];
		else iBots = 0;
	}

	if (iBots == 0 || argc % 2 == 0)	// also -help: a typing error must not send bots to the server of the players
	{
		printf("BotTest [-bots 8] [-first 1] [-minutes 60] [-root C:\\MuServer] [-client folder] [-server ip] [-port 56900] [-report folder]\n"
			"        [-check 1] [-focus 1..7] [-lab 1 -step 0..8] [-tries n] [-skip file]   (README.md)\n");
		return 1;
	}

	WSADATA Data;
	WSAStartup(MAKEWORD(2, 2), &Data);
	timeBeginPeriod(1);

	if (g_World.Load(strRoot + "\\Data") == false || g_Report.Open(strReport) == false)
	{
		return 1;
	}

	g_World.LoadMixes(strClient + "\\Data\\Local\\mix.bmd", strRoot + "\\Data");
	g_Config.iBots = iBots;
	g_Config.iFirst = iFirst;

	if (g_Config.bLab && g_Config.iPort == 56900)	// the bots make items for themselves: never on the server of the players
	{
		printf("-lab is for a private server on another port\n");
		return 1;
	}

	std::string strVersion = ReadIni(strRoot + "\\Data\\Common.ini", "ClientVersion");
	strVersion.erase(std::remove(strVersion.begin(), strVersion.end(), '.'), strVersion.end());
	g_Config.strVersion = strVersion;
	g_Config.strSerial = ReadIni(strRoot + "\\Data\\Common.ini", "ClientSerial");
	g_Config.strPassword = BotPassword(strFolder + "\\matkhau-bot.txt");
	SetConsoleCtrlHandler(&OnConsole, TRUE);
	WatchServerLogs(strRoot);
	g_lpMainFiber = ConvertThreadToFiber(NULL);

	// the last four need an account with a character of level 220, 250, 200 and 200: Tao-TaiKhoan-Bot.ps1 raises the first one
	static const int iClasses[16] = { 0, 1, 2, 5, 8, 9, 10, 11, 12, 13, 14, 15, 3, 4, 6, 7 };

	for (int i = 0; i < iBots; i++)
	{
		g_Bots.push_back(new CBot(iFirst + i, iClasses[(iFirst + i - 1) % 16]));
	}

	DWORD dwStart = GetTickCount();
	DWORD dwReport = 0;

	while (g_bStop == false && (iMinutes <= 0 || GetTickCount() - dwStart < (DWORD)iMinutes * 60000))
	{
		if (g_Config.bLab && g_Config.iLabStep >= 0 && std::all_of(g_Bots.begin(), g_Bots.end(), [](CBot* lpBot) { return lpBot->m_iLabStep < 0; }))	// a single step: no need to play on
		{
			break;
		}

		for (CBot* lpBot : g_Bots)
		{
			DWORD dwTick = GetTickCount();
			lpBot->Tick();

			if (GetTickCount() - dwTick > 1000)	// one slow bot stops all of them
			{
				lpBot->Log("this step took %d ms", GetTickCount() - dwTick);
			}
		}

		if (GetTickCount() - dwReport > 10000)
		{
			dwReport = GetTickCount();
			WatchServerLogs(strRoot);
			std::string strRows;

			for (CBot* lpBot : g_Bots)
			{
				strRows += lpBot->StatusRow();
			}

			g_Report.SetStatus(strRows);
			g_Report.Write();
			WriteMixTable();
		}

		Sleep(10);
	}

	WatchServerLogs(strRoot);
	g_Report.Write();
	WriteMixTable();
	printf("%s\n", (g_Report.m_strFolder + "\\bao-cao.html").c_str());
	return 0;
}
