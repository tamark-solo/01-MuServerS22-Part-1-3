//////////////////////////////////////////////////////////////////////
// IniReader.h
#ifndef INIREADER_H
#define INIREADER_H

#include <iniparser.h>
#include "TLog.h"
class CIniReader
{
public:
	// bOptional: the file is not part of the suite, its absence is not an error (the caller logs it)
	CIniReader(LPSTR szFile, bool bOptional = false)
	{
		this->m_IniDictionary = iniparser_load(szFile);

		if (this->m_IniDictionary == NULL && bOptional == false)
		{
			g_Log.AddC(TColor::Red, "[IniReader] cannot load %s file, using defaults", szFile);	// S22 dump 1402A6420 returns -3 silently (no MsgBox)
		}
	}

	bool IsLoaded() const { return this->m_IniDictionary != NULL; }

	~CIniReader()
	{
		iniparser_freedict(this->m_IniDictionary);
		this->m_IniDictionary = NULL;
	}

	int ReadInt(LPSTR szSection, LPSTR szKey, int Default)
	{
		char szFormatKey[128];
		sprintf(szFormatKey, "%s:%s", szSection, szKey);

		return iniparser_getint(this->m_IniDictionary, szFormatKey, Default);
	}

	DWORD ReadDword(LPSTR szSection, LPSTR szKey, DWORD Default)
	{
		char szFormatKey[128];
		sprintf(szFormatKey, "%s:%s", szSection, szKey);

		return iniparser_getlongint(this->m_IniDictionary, szFormatKey, Default);
	}

	std::string ReadString(LPSTR szSection, LPSTR szKey, std::string Default)
	{
		char szFormatKey[128];
		sprintf(szFormatKey, "%s:%s", szSection, szKey);

		 return iniparser_getstring(this->m_IniDictionary, szFormatKey, (char *)Default.c_str());

		/**
		char* szReturnStr = iniparser_getstring(this->m_IniDictionary, szFormatKey, (char *)Default.c_str());
		return szReturnStr;
		*/
	}

	float ReadFloat(LPSTR szSection, LPSTR szKey, float Default)
	{
		char szFormatKey[128];
		sprintf(szFormatKey, "%s:%s", szSection, szKey);

		return (float)iniparser_getdouble(this->m_IniDictionary, szFormatKey, Default);
	}

private:

	dictionary * m_IniDictionary;
}; 

#endif



//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

