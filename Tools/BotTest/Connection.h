//////////////////////////////////////////////////////////////////////
// Connection.h
// One client connection: the same frames, encryption, handshake and masks as main.exe with IGC.dll.
// All codes above this class are those of ProtocolCodes.h; the wire codes of the Part 1-3 client are translated here.
#ifndef BOT_CONNECTION_H
#define BOT_CONNECTION_H

#include "SessionCryptor.h"

class CConnection
{
public:
	CConnection();
	~CConnection();

	bool Open(const char* lpszServer, int iPort, const char* lpszOwnIP);	// each bot has its own loopback address
	void Close();
	bool IsOpen() const { return this->m_Socket != INVALID_SOCKET; }
	SOCKET GetSocket() const { return this->m_Socket; }

	bool Send(void* lpPacket, int iSize, bool bEncrypt);	// C1 / C2 packet with the codes of ProtocolCodes.h
	bool Receive();											// false: the server closed the connection
	bool NextPacket(std::vector<BYTE>& vtPacket);			// next plain packet, C1 / C2 header
	void SetJoinKey(DWORD dwKey) { this->m_dwJoinKey = dwKey; }

	std::string m_strError;		// why the connection or a frame failed
	DWORD m_dwLastReceive;

private:
	void Unmask(BYTE* lpMsg, int iSize);
	void UnmaskRange(BYTE* lpMsg, int iSize, int iStart, int iCount, bool bJoinKey);

	SOCKET m_Socket;
	CSessionCryptor m_SendCryptor;
	CSessionCryptor m_RecvCryptor;
	BYTE m_btSendSerial;
	DWORD m_dwJoinKey;
	std::vector<BYTE> m_vtBuffer;
};

void TranslateToWire(BYTE* lpHead, BYTE* lpSub);	// ProtocolCodes.h -> client Part 1-3
void TranslateFromWire(BYTE* lpHead, BYTE* lpSub);

#endif
