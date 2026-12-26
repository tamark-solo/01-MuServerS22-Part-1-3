//////////////////////////////////////////////////////////////////////
// Report.h
// What the bots tried and what went wrong: one line per check in kiem-tra.jsonl, the summary in bao-cao.html.
#ifndef BOT_REPORT_H
#define BOT_REPORT_H

struct REPORT_ENTRY
{
	std::string strTime;
	std::string strBot;
	std::string strText;
	std::string strBefore;	// last lines of the bot before a failure
};

struct REPORT_FEATURE
{
	int iOk = 0;
	int iFail = 0;
	std::string strLastOk;
	std::vector<REPORT_ENTRY> Fails;	// the first 40
};

class CReport
{
public:
	bool Open(const std::string& strFolder);
	void Check(const std::string& strFeature, bool bOk, const std::string& strBot, const std::string& strText, const std::string& strBefore = "");
	void Event(const std::string& strBot, const std::string& strText);	// timeline
	void ServerProblem(const std::string& strServer, const std::string& strLine);
	void SetStatus(const std::string& strHtmlRows) { this->m_strStatus = strHtmlRows; }
	void Write();

	std::string m_strFolder;

private:
	std::map<std::string, REPORT_FEATURE> m_Features;
	std::vector<REPORT_ENTRY> m_Timeline;
	std::map<std::string, REPORT_FEATURE> m_Server;		// server log lines, numbers removed
	std::string m_strStatus;
	std::string m_strStart;
	FILE* m_lpLines = NULL;
};

extern CReport g_Report;
std::string TimeText(bool bDate = false);

#endif
