//////////////////////////////////////////////////////////////////////
// Report.cpp
#include "stdafx.h"
#include "Report.h"

CReport g_Report;

std::string TimeText(bool bDate)
{
	SYSTEMTIME t;
	char szText[40];
	GetLocalTime(&t);

	if (bDate)
	{
		sprintf_s(szText, "%02d/%02d/%04d %02d:%02d:%02d", t.wDay, t.wMonth, t.wYear, t.wHour, t.wMinute, t.wSecond);
	}
	else
	{
		sprintf_s(szText, "%02d:%02d:%02d", t.wHour, t.wMinute, t.wSecond);
	}

	return szText;
}

static std::string Html(const std::string& strText)
{
	std::string strOut;

	for (char c : strText)
	{
		if (c == '<') strOut += "&lt;";
		else if (c == '>') strOut += "&gt;";
		else if (c == '&') strOut += "&amp;";
		else if (c == '\n') strOut += "<br>";
		else strOut += c;
	}

	return strOut;
}

static std::string Json(const std::string& strText)
{
	std::string strOut;

	for (char c : strText)
	{
		if (c == '"' || c == '\\') { strOut += '\\'; strOut += c; }
		else if (c == '\n') strOut += "\\n";
		else if ((unsigned char)c < 32) strOut += ' ';
		else strOut += c;
	}

	return strOut;
}

bool CReport::Open(const std::string& strFolder)
{
	this->m_strFolder = strFolder;
	this->m_strStart = TimeText(true);
	CreateDirectoryA(strFolder.c_str(), NULL);
	this->m_lpLines = _fsopen((strFolder + "\\kiem-tra.jsonl").c_str(), "wb", _SH_DENYWR);
	return this->m_lpLines != NULL;
}

void CReport::Check(const std::string& strFeature, bool bOk, const std::string& strBot, const std::string& strText, const std::string& strBefore)
{
	REPORT_FEATURE& Feature = this->m_Features[strFeature];
	(bOk ? Feature.iOk : Feature.iFail)++;

	if (bOk)
	{
		Feature.strLastOk = TimeText() + " " + strBot + ": " + strText;
	}
	else
	{
		if (Feature.Fails.size() < 40)
		{
			Feature.Fails.push_back({ TimeText(), strBot, strText, strBefore });
		}

		printf("%s [LỖI] %s - %s: %s\n", TimeText().c_str(), strFeature.c_str(), strBot.c_str(), strText.c_str());
	}

	fprintf(this->m_lpLines, "{\"time\":\"%s\",\"feature\":\"%s\",\"ok\":%s,\"bot\":\"%s\",\"text\":\"%s\"%s%s%s}\n", TimeText().c_str(), Json(strFeature).c_str(),
		bOk ? "true" : "false", Json(strBot).c_str(), Json(strText).c_str(), bOk ? "" : ",\"before\":\"", bOk ? "" : Json(strBefore).c_str(), bOk ? "" : "\"");
	fflush(this->m_lpLines);
}

void CReport::Event(const std::string& strBot, const std::string& strText)
{
	this->m_Timeline.push_back({ TimeText(), strBot, strText, "" });

	if (this->m_Timeline.size() > 400)
	{
		this->m_Timeline.erase(this->m_Timeline.begin(), this->m_Timeline.begin() + 100);
	}

	printf("%s %s: %s\n", TimeText().c_str(), strBot.c_str(), strText.c_str());
}

void CReport::ServerProblem(const std::string& strServer, const std::string& strLine)
{
	std::string strKey;

	for (char c : strLine)	// the same message with other numbers is one entry
	{
		if (isdigit((unsigned char)c) == 0)
		{
			strKey += c;
		}
		else if (strKey.empty() || strKey.back() != '#')
		{
			strKey += '#';
		}
	}

	REPORT_FEATURE& Entry = this->m_Server[strServer + ": " + strKey.substr(0, 110)];
	Entry.iFail++;

	if (Entry.Fails.size() < 3)
	{
		Entry.Fails.push_back({ TimeText(), strServer, strLine, "" });
	}
}

void CReport::Write()
{
	std::string strFile = this->m_strFolder + "\\bao-cao.html";
	std::ofstream Out(strFile + ".tmp", std::ios::binary);
	int iOk = 0;
	int iFail = 0;

	for (auto& Feature : this->m_Features)
	{
		iOk += Feature.second.iOk;
		iFail += Feature.second.iFail;
	}

	Out << "<!DOCTYPE html><html lang=vi><meta charset=utf-8><meta http-equiv=refresh content=30><title>Báo cáo bot test</title><style>"
		"body{font:15px/1.5 'Segoe UI',sans-serif;margin:24px auto;max-width:1150px;padding:0 16px;color:#1d232b;background:#fafbfc}h1{font-size:22px;margin:0}h2{font-size:17px;margin:28px 0 8px}"
		"table{border-collapse:collapse;width:100%;background:#fff}td,th{border:1px solid #dde2e8;padding:6px 9px;text-align:left;vertical-align:top}th{background:#eef1f5;font-weight:600}"
		".n{text-align:right;font-variant-numeric:tabular-nums}.bad{color:#b3261e;font-weight:600}.good{color:#1b6e3c}details{margin:3px 0}summary{cursor:pointer}pre{white-space:pre-wrap;font-size:12px;background:#f3f5f8;padding:8px;margin:4px 0}.mut{color:#66707c}"
		"@media(prefers-color-scheme:dark){body{background:#14181d;color:#dfe4ea}table{background:#1b2027}td,th{border-color:#333b45}th{background:#232a33}pre{background:#10141a}.bad{color:#ff8a80}.good{color:#7fd6a0}.mut{color:#96a0ac}}</style>";
	Out << "<h1>Báo cáo bot test</h1><p class=mut>Bắt đầu " << this->m_strStart << ", cập nhật " << TimeText(true) << ". Trang tự làm mới mỗi 30 giây.</p>";
	Out << "<p>Đúng <b class=good>" << iOk << "</b> lần, sai <b class=" << (iFail > 0 ? "bad" : "good") << ">" << iFail << "</b> lần, " << this->m_Features.size() << " tính năng.</p>";
	Out << "<h2>Tính năng</h2><table><tr><th>Tính năng<th>Đúng<th>Sai<th>Chi tiết</tr>";

	for (int iPass = 0; iPass < 2; iPass++)
	{
		for (auto& Pair : this->m_Features)
		{
			REPORT_FEATURE& Feature = Pair.second;

			if ((Feature.iFail > 0) != (iPass == 0))
			{
				continue;
			}

			Out << "<tr><td>" << Html(Pair.first) << "<td class=n>" << Feature.iOk << "<td class='n" << (Feature.iFail > 0 ? " bad" : "") << "'>" << Feature.iFail << "<td>";

			for (REPORT_ENTRY& Fail : Feature.Fails)
			{
				Out << "<details><summary><span class=mut>" << Fail.strTime << " " << Html(Fail.strBot) << "</span> " << Html(Fail.strText) << "</summary><pre>" << Html(Fail.strBefore) << "</pre></details>";
			}

			if (Feature.Fails.empty())
			{
				Out << "<span class=mut>" << Html(Feature.strLastOk) << "</span>";
			}
		}
	}

	Out << "</table><h2>Dòng lỗi trong log server</h2>";

	if (this->m_Server.empty())
	{
		Out << "<p class=mut>Chưa thấy dòng lỗi nào từ lúc bot chạy.</p>";
	}
	else
	{
		Out << "<table><tr><th>Server và nội dung<th>Số lần</tr>";

		for (auto& Pair : this->m_Server)
		{
			Out << "<tr><td>";

			for (REPORT_ENTRY& Line : Pair.second.Fails)
			{
				Out << "<div><span class=mut>" << Line.strTime << " " << Html(Line.strBot) << "</span> " << Html(Line.strText) << "</div>";
			}

			Out << "<td class=n>" << Pair.second.iFail;
		}

		Out << "</table>";
	}

	Out << "<h2>Các bot</h2><table><tr><th>Bot<th>Đang làm<th>Level<th>Zen<th>Bản đồ<th>Giết quái<th>Chết<th>Rớt mạng</tr>" << this->m_strStatus << "</table>";
	Out << "<h2>Diễn biến gần đây</h2><table><tr><th>Giờ<th>Bot<th>Việc</tr>";

	for (int i = (int)this->m_Timeline.size() - 1; i >= 0 && i >= (int)this->m_Timeline.size() - 120; i--)
	{
		Out << "<tr><td class=mut>" << this->m_Timeline[i].strTime << "<td>" << Html(this->m_Timeline[i].strBot) << "<td>" << Html(this->m_Timeline[i].strText);
	}

	Out << "</table></html>";
	Out.close();
	MoveFileExA((strFile + ".tmp").c_str(), strFile.c_str(), MOVEFILE_REPLACE_EXISTING);
}
