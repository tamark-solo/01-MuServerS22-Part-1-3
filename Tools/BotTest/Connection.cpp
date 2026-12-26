//////////////////////////////////////////////////////////////////////
// Connection.cpp
#include "stdafx.h"
#include "Connection.h"
#include "ProtocolTranslate.h"
#include <WS2tcpip.h>

static const BYTE g_btXorFilter[32] =	// spe.h, CStreamPacketEngine_Server
{
	0xAB, 0x11, 0xCD, 0xFE, 0x18, 0x23, 0xC5, 0xA3, 0xCA, 0x33, 0xC1, 0xCC, 0x66, 0x67, 0x21, 0xF3,
	0x32, 0x12, 0x15, 0x35, 0x29, 0xFF, 0xFE, 0x1D, 0x44, 0xEF, 0xCD, 0x41, 0x26, 0x3C, 0x4E, 0x4D,
};

// the server has one table per direction; the bot needs both the other way round
struct WIRE_TABLE
{
	WORD wCode[0x10000];	// (head << 8 | sub) -> the same of the other side
	bool bSet[0x10000];

	WIRE_TABLE(bool (*Translate)(BYTE*, BYTE*))
	{
		memset(this->bSet, 0, sizeof(this->bSet));

		for (int iPass = 0; iPass < 2; iPass++)	// translated codes win over the codes that stay as they are
		{
			for (int i = 0; i < 0x10000; i++)
			{
				BYTE btHead = i >> 8;
				BYTE btSub = i & 0xFF;
				bool bChanged = Translate(&btHead, &btSub);
				int iTo = btHead << 8 | btSub;

				if (bChanged == (iPass == 0) && this->bSet[iTo] == false)
				{
					this->bSet[iTo] = true;
					this->wCode[iTo] = i;
				}
			}
		}
	}
};

static void Apply(const WIRE_TABLE& Table, BYTE* lpHead, BYTE* lpSub)
{
	int iCode = *lpHead << 8 | (lpSub != NULL ? *lpSub : 0);

	if (Table.bSet[iCode])
	{
		*lpHead = Table.wCode[iCode] >> 8;

		if (lpSub != NULL)
		{
			*lpSub = Table.wCode[iCode] & 0xFF;
		}
	}
}

void TranslateToWire(BYTE* lpHead, BYTE* lpSub)
{
	static WIRE_TABLE* lpTable = new WIRE_TABLE(&ProtocolTranslateS22P13Recv);
	Apply(*lpTable, lpHead, lpSub);
}

void TranslateFromWire(BYTE* lpHead, BYTE* lpSub)
{
	static WIRE_TABLE* lpTable = new WIRE_TABLE(&ProtocolTranslateS22P13Send);
	Apply(*lpTable, lpHead, lpSub);
}

CConnection::CConnection()
{
	this->m_Socket = INVALID_SOCKET;
	this->m_btSendSerial = 0;
	this->m_dwJoinKey = 0;
	this->m_dwLastReceive = 0;
}

CConnection::~CConnection()
{
	this->Close();
}

bool CConnection::Open(const char* lpszServer, int iPort, const char* lpszOwnIP)
{
	this->Close();
	this->m_strError.clear();
	this->m_vtBuffer.clear();
	this->m_btSendSerial = 0;
	this->m_dwJoinKey = 0;
	this->m_SendCryptor.Open(0);
	this->m_RecvCryptor.Open(0);
	this->m_Socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

	sockaddr_in Address{};
	Address.sin_family = AF_INET;

	if (lpszOwnIP[0] != 0)
	{
		Address.sin_addr.s_addr = inet_addr(lpszOwnIP);

		if (bind(this->m_Socket, (sockaddr*)&Address, sizeof(Address)) != 0)
		{
			this->m_strError = "bind " + std::to_string(WSAGetLastError());
			this->Close();
			return false;
		}
	}

	Address.sin_port = htons(iPort);
	Address.sin_addr.s_addr = inet_addr(lpszServer);

	if (connect(this->m_Socket, (sockaddr*)&Address, sizeof(Address)) != 0)
	{
		this->m_strError = "connect " + std::to_string(WSAGetLastError());
		this->Close();
		return false;
	}

	u_long ulMode = 1;
	BOOL bNoDelay = TRUE;
	ioctlsocket(this->m_Socket, FIONBIO, &ulMode);
	setsockopt(this->m_Socket, IPPROTO_TCP, TCP_NODELAY, (const char*)&bNoDelay, sizeof(bNoDelay));
	this->m_dwLastReceive = GetTickCount();
	return true;
}

void CConnection::Close()
{
	if (this->m_Socket != INVALID_SOCKET)
	{
		closesocket(this->m_Socket);
		this->m_Socket = INVALID_SOCKET;
	}
}

// main.exe: codes of the client, then XOR over the body, then (C3 / C4) serial and session cipher
bool CConnection::Send(void* lpPacket, int iSize, bool bEncrypt)
{
	if (this->IsOpen() == false || iSize < 3 || iSize > 2000)
	{
		return false;
	}

	BYTE btPlain[2100];
	BYTE btWire[2300];
	memcpy(btPlain, lpPacket, iSize);

	bool bWord = btPlain[0] == 0xC2;
	int iHead = bWord ? 3 : 2;

	if (bWord)
	{
		btPlain[1] = iSize >> 8;
		btPlain[2] = iSize & 0xFF;
	}
	else
	{
		btPlain[0] = 0xC1;
		btPlain[1] = iSize;
	}

	TranslateToWire(&btPlain[iHead], (iSize > iHead + 1) ? &btPlain[iHead + 1] : NULL);

	for (int i = iHead + 1; i < iSize; i++)
	{
		btPlain[i] ^= btPlain[i - 1] ^ g_btXorFilter[i % 32];
	}

	int iWire = iSize;

	if (bEncrypt == false)
	{
		memcpy(btWire, btPlain, iSize);
	}
	else
	{
		btPlain[iHead - 1] = this->m_btSendSerial++;	// takes the place of the last size byte
		int iCipher = this->m_SendCryptor.Encrypt(0, &btWire[iHead], &btPlain[iHead - 1], iSize - iHead + 1);
		iWire = iCipher + iHead;
		btWire[0] = bWord ? 0xC4 : 0xC3;

		if (bWord)
		{
			btWire[1] = iWire >> 8;
			btWire[2] = iWire & 0xFF;
		}
		else
		{
			btWire[1] = iWire;
		}
	}

	return send(this->m_Socket, (const char*)btWire, iWire, 0) == iWire;
}

bool CConnection::Receive()
{
	char szBuffer[16384];

	while (this->IsOpen())
	{
		int iSize = recv(this->m_Socket, szBuffer, sizeof(szBuffer), 0);

		if (iSize > 0)
		{
			this->m_vtBuffer.insert(this->m_vtBuffer.end(), szBuffer, szBuffer + iSize);
			this->m_dwLastReceive = GetTickCount();
			continue;
		}

		if (iSize < 0 && WSAGetLastError() == WSAEWOULDBLOCK)
		{
			return true;
		}

		this->m_strError = (iSize == 0) ? "server closed the connection" : "connection lost " + std::to_string(WSAGetLastError());
		this->Close();
		return false;
	}

	return false;
}

bool CConnection::NextPacket(std::vector<BYTE>& vtPacket)
{
	std::vector<BYTE>& Buffer = this->m_vtBuffer;

	if (Buffer.size() < 3)
	{
		return false;
	}

	BYTE btType = Buffer[0];
	bool bWord = btType == 0xC2 || btType == 0xC4;
	int iHead = bWord ? 3 : 2;
	int iSize = bWord ? (Buffer[1] << 8 | Buffer[2]) : Buffer[1];

	if (btType < 0xC1 || btType > 0xC4 || iSize <= iHead)
	{
		char szText[100];
		sprintf_s(szText, "bad frame %02X %02X %02X", Buffer[0], Buffer[1], Buffer[2]);
		this->m_strError = szText;
		this->Close();
		return false;
	}

	if ((int)Buffer.size() < iSize)
	{
		return false;
	}

	if (btType == 0xC1 || btType == 0xC2)
	{
		vtPacket.assign(Buffer.begin(), Buffer.begin() + iSize);
	}
	else
	{
		std::vector<BYTE> Plain(iSize + 64);
		int iPlain = this->m_RecvCryptor.Decrypt(0, &Plain[0], &Buffer[iHead], iSize - iHead);	// serial, head, body

		if (iPlain < 2)
		{
			this->m_strError = "decryption failed";
			this->Close();
			return false;
		}

		int iTotal = iPlain - 1 + iHead;
		vtPacket.assign(iTotal, 0);
		vtPacket[0] = bWord ? 0xC2 : 0xC1;
		vtPacket[1] = bWord ? iTotal >> 8 : iTotal;

		if (bWord)
		{
			vtPacket[2] = iTotal & 0xFF;
		}

		memcpy(&vtPacket[iHead], &Plain[1], iPlain - 1);
	}

	Buffer.erase(Buffer.begin(), Buffer.begin() + iSize);
	TranslateFromWire(&vtPacket[iHead], ((int)vtPacket.size() > iHead + 1) ? &vtPacket[iHead + 1] : NULL);
	this->Unmask(&vtPacket[0], (int)vtPacket.size());
	return true;
}

// PacketObfuscation.cpp the other way round
void CConnection::UnmaskRange(BYTE* lpMsg, int iSize, int iStart, int iCount, bool bJoinKey)
{
	if (iStart + iCount + 4 > iSize)
	{
		return;
	}

	BYTE btInput[7];
	BYTE btDigest[CryptoPP::Weak1::MD5::DIGESTSIZE];
	memcpy(&btInput[0], &lpMsg[iStart + iCount], 4);
	memcpy(&btInput[4], &this->m_dwJoinKey, 3);
	CryptoPP::Weak1::MD5().CalculateDigest(btDigest, btInput, bJoinKey ? 7 : 4);

	for (int i = 0; i < iCount; i++)
	{
		lpMsg[iStart + i] ^= btDigest[i % sizeof(btDigest)];
	}
}

void CConnection::Unmask(BYTE* lpMsg, int iSize)
{
	if (lpMsg[0] != 0xC1 || iSize < 4)
	{
		return;
	}

	BYTE btSub = lpMsg[3];

	switch (lpMsg[2])
	{
		case 0x90:	if (btSub == 0x02) this->UnmaskRange(lpMsg, iSize, 4, 13, false);	break;
		case 0x41:	if (btSub == 0x00) this->UnmaskRange(lpMsg, iSize, 4, 18, true);	break;
		case 0xB7:	this->UnmaskRange(lpMsg, iSize, 3, 19, true);						break;
		case 0xD3:	this->UnmaskRange(lpMsg, iSize, 3, 21, true);						break;
		case 0xC3:
			if (btSub == 0x01) this->UnmaskRange(lpMsg, iSize, 4, 20, true);
			else if (btSub == 0x44 || btSub == 0x47) this->UnmaskRange(lpMsg, iSize, 4, 18, true);
			break;
		case 0x4E:
			if (btSub == 0x00) this->UnmaskRange(lpMsg, iSize, 4, 18, true);
			else if (btSub == 0x05) this->UnmaskRange(lpMsg, iSize, 4, 19, true);
			break;
		case 0x71:
			if (btSub == 0x11) this->UnmaskRange(lpMsg, iSize, 4, 18, true);
			else if (btSub == 0x18) this->UnmaskRange(lpMsg, iSize, 4, 20, true);
			break;
		case 0xF6:
			if (btSub == 0x70 || btSub == 0x71) this->UnmaskRange(lpMsg, iSize, 4, lpMsg[1] - 8, true);
			break;
	}
}
