#ifndef CLIENTMODELREGISTRY_H
#define CLIENTMODELREGISTRY_H

#include <string>
#include <unordered_map>

// SDK owner for the original free model-name helpers2D610/2D690/2D7E0.
// Lookup keys are full path+filename, lowercase, with '/' replaced by '\'.
// Two maps retain native replacement/collision behavior; IDs below 15102 are
// tracked by the OpenModel call hook. This owns names, never main BMD objects.
class CClientModelRegistry
{
public:
	void Init();
	void Record(int iModel, const char* lpszPath, const char* lpszFile);
	int Find(const char* lpszName);

private:
	static std::string Normalize(std::string Name);
	std::unordered_map<std::string, int> m_NameToModel;
	std::unordered_map<int, std::string> m_ModelToName;
};

extern CClientModelRegistry gClientModelRegistry;

#endif
