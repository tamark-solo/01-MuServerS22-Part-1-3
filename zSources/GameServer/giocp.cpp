// Giocp.cpp
//------------------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
//------------------------------------------

// GS-N 0.99.60T 0x00473020 - Status : Completed :)
//	GS-N	1.00.18	JPN	0x00489FD0	-	Completed
#include "stdafx.h"
#include "LuaExecutor.h"
#include "IOCPAntiFlood.h"
#include "spe.h"
#include "giocp.h"
#include "TLog.h"
#include "GameMain.h"
#include "GameServer.h"
#include "user.h"
#include "configread.h"
#include "SessionCryptor.h"
#include "MobileCryptor.h"
#include "ProtocolTranslate.h"
#include "PacketObfuscation.h"
#include "AttackSpeedData.h"

CIOCP IOCP;

void CIOCP::GiocpInit()
{
	ExSendBuf=new unsigned char[MAX_EXSENDBUF_SIZE];
}

void CIOCP::GiocpDelete()
{
	delete[] ExSendBuf;
}

bool CIOCP::CreateGIocp(int server_port)
{
	unsigned long ThreadID;
	
	g_ServerPort=server_port;

	InitializeCriticalSection(&criti);
	m_bLockReady = true;

	g_IocpThreadHandle=CreateThread( NULL, 0, (LPTHREAD_START_ROUTINE)IocpServerWorkerEP, this, 0, &ThreadID);

	if ( g_IocpThreadHandle == 0 )
	{
		g_Log.Add("CreateThread() failed with error %d", GetLastError());
		return 0;
	}
	else
	{
		return 1;
	}	
}

// Local integration (GS shutdown, WM_DESTROY before GameMainFree): closing the listen socket ends the accept loop of
// IocpServerWorker; its __finally posts IOCP_SHUTDOWN_KEY to every worker and waits for them before closing the port.
// 9.5 terminated the threads with handles already closed at creation (no effect), so they kept running on the freed gObj
void CIOCP::DestroyGIocp()
{
	if ( g_IocpThreadHandle == NULL )
	{
		return;
	}

	SOCKET Listen = g_Listen;

	g_Listen = INVALID_SOCKET;

	if ( Listen != INVALID_SOCKET )
	{
		closesocket(Listen);
	}

	if ( WaitForSingleObject(g_IocpThreadHandle, 10000) == WAIT_TIMEOUT )
	{
		g_Log.AddC(TColor::Red, "[IOCP] Accept thread did not end, terminated");
		TerminateThread(g_IocpThreadHandle, 0);
	}

	CloseHandle(g_IocpThreadHandle);
	g_IocpThreadHandle = NULL;
}

bool CIOCP::CreateListenSocket()
{
	sockaddr_in InternetAddr;
	int nRet;

	g_Listen=WSASocket(AF_INET, SOCK_STREAM, IPPROTO_IP, NULL, 0, WSA_FLAG_OVERLAPPED);

	if ( g_Listen == -1 )
	{
		g_Log.Add("WSASocket() failed with error %d", WSAGetLastError() );
		return 0;
	}
	else
	{
		InternetAddr.sin_family=AF_INET;
		InternetAddr.sin_addr.S_un.S_addr=htonl(0);
		InternetAddr.sin_port=htons(g_ServerPort);
		nRet=::bind(g_Listen, (sockaddr*)&InternetAddr, 16);
		
		if ( nRet == -1 )
		{
			g_Log.MsgBox("Bind error - server cannot be launched twice. Please terminate game server and restart.");
			SendMessage(ghWnd, WM_CLOSE, 0,0);	// Kill aplication
			return 0 ;
		}
		else
		{
			nRet=listen(g_Listen, 5);
			if (nRet == -1)
			{
				g_Log.Add("listen() failed with error %d", WSAGetLastError());
				return 0;
			}
			else
			{
				return 1;
			}
		}
	} 
}

DWORD CIOCP::IocpServerWorker(void * p)
{
	SYSTEM_INFO SystemInfo;
	DWORD ThreadID;
	SOCKET Accept;
	int nRet;
	int ClientIndex;
	sockaddr_in cAddr;
	in_addr cInAddr;
	int cAddrlen;
	_PER_SOCKET_CONTEXT * lpPerSocketContext;
	int RecvBytes;
	unsigned long Flags;
	
	

	cAddrlen=16;
	lpPerSocketContext=0;
	Flags=0;

	GetSystemInfo(&SystemInfo);

	g_dwThreadCount = SystemInfo.dwNumberOfProcessors * 2;

	if ( g_dwThreadCount > MAX_IO_THREAD_HANDLES )
	{
		g_dwThreadCount = MAX_IO_THREAD_HANDLES;
		g_Log.AddC(TColor::Orange, "[WARNING]: IOCP Thread Handles set to 16");
	}

	__try
	{

		g_CompletionPort=CreateIoCompletionPort(INVALID_HANDLE_VALUE, 0, 0, 0);

		if ( g_CompletionPort == NULL )
		{
			g_Log.Add("CreateIoCompletionPort failed with error: %d", GetLastError());
			__leave;
		}

		for (int n = 0; n<g_dwThreadCount; n++)
		{
			HANDLE hThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)ServerWorkerThreadEP, this, 0, &ThreadID);

			if ( hThread == 0 )
			{
				g_Log.Add("CreateThread() failed with error %d", GetLastError() );
				__leave;
			}

			g_ThreadHandles[n] = hThread;	// kept open: __finally waits for the worker on shutdown
		}

		if ( CreateListenSocket() == 0 )
		{

		}
		else
		{
			while ( true )
			{
				Accept = WSAAccept(g_Listen, (sockaddr*)&cAddr, &cAddrlen, NULL, 0 );

				if ( Accept == -1 )
				{
					if ( g_Listen == INVALID_SOCKET )	// local: closed by DestroyGIocp
					{
						break;
					}

					EnterCriticalSection(&criti);
					g_Log.Add("WSAAccept() failed with error %d", WSAGetLastError() );
					LeaveCriticalSection(&criti);
					continue;
				}

				EnterCriticalSection(&criti);
				memcpy(&cInAddr, &cAddr.sin_addr  , sizeof(cInAddr) );

				// S22 (dump CIOCP::IocpServerWorker): connections of one IP, AntiHack.ini [AntiFlood]
				if (g_ConfigRead.antihack.AntiFloodEnable == true && g_IOCPAntiFlood.IsFlood(inet_ntoa(cInAddr)) == true)
				{
					closesocket(Accept);
					LeaveCriticalSection(&criti);
					continue;
				}

				ClientIndex = gObjAddSearch(Accept, inet_ntoa(cInAddr) );

				if ( ClientIndex == -1 || !ObjectMaxRange(ClientIndex) )
				{
					g_Log.AddC(TColor::Red,  "error-L2 : ClientIndex = -1");
					closesocket(Accept);
					LeaveCriticalSection(&criti);
					continue;
				}

				if (UpdateCompletionPort(Accept, ClientIndex, 1) == 0 )
				{
					g_Log.AddC(TColor::Azure, "error-L1 : %d %d CreateIoCompletionPort failed with error %d", Accept, ClientIndex, GetLastError() );
					closesocket(Accept);
					LeaveCriticalSection(&criti);
					continue;
				}

				if (gObjAdd(Accept, inet_ntoa(cInAddr), ClientIndex) == -1 )
				{
					g_Log.AddC(TColor::Azure, "error-L1 : %d %d gObjAdd() failed with error %d", Accept, ClientIndex, GetLastError() );
					LeaveCriticalSection(&criti);
					closesocket(Accept);
					continue;
				}

				// dump IocpServerWorker 1402E08D6..1402E0B6F: C3/C4 sessions of the new connection
				bool bRecvSession = g_RecvSessionCryptor.Open(ClientIndex);
				bool bSendSession = g_SendSessionCryptor.Open(ClientIndex);

				if (bRecvSession == false || bSendSession == false)
				{
					g_RecvSessionCryptor.Close(ClientIndex);
					g_SendSessionCryptor.Close(ClientIndex);
					g_Log.AddC(TColor::Azure, "error-L1 : %d %d Open Set Crypto Open failed with error", Accept, ClientIndex);
					LeaveCriticalSection(&criti);
					closesocket(Accept);
					continue;
				}

				memset(&gObj[ClientIndex].PerSocketContext->IOContext[0].Overlapped, 0, sizeof(WSAOVERLAPPED));
				memset(&gObj[ClientIndex].PerSocketContext->IOContext[1].Overlapped, 0, sizeof(WSAOVERLAPPED));

				gObj[ClientIndex].PerSocketContext->IOContext[0].wsabuf.buf = (char*)&gObj[ClientIndex].PerSocketContext->IOContext[0].Buffer;
				gObj[ClientIndex].PerSocketContext->IOContext[0].wsabuf.len = MAX_IO_BUFFER_SIZE;
				gObj[ClientIndex].PerSocketContext->IOContext[0].nTotalBytes = 0;
				gObj[ClientIndex].PerSocketContext->IOContext[0].nSentBytes = 0;
				gObj[ClientIndex].PerSocketContext->IOContext[0].nWaitIO = 0;
				gObj[ClientIndex].PerSocketContext->IOContext[0].nSecondOfs = 0;
				gObj[ClientIndex].PerSocketContext->IOContext[0].IOOperation = 0;
				gObj[ClientIndex].PerSocketContext->IOContext[1].wsabuf.buf = (char*)gObj[ClientIndex].PerSocketContext->IOContext[1].Buffer;
				gObj[ClientIndex].PerSocketContext->IOContext[1].wsabuf.len = MAX_IO_BUFFER_SIZE;
				gObj[ClientIndex].PerSocketContext->IOContext[1].nTotalBytes = 0;
				gObj[ClientIndex].PerSocketContext->IOContext[1].nSentBytes = 0;
				gObj[ClientIndex].PerSocketContext->IOContext[1].nWaitIO = 0;
				gObj[ClientIndex].PerSocketContext->IOContext[1].nSecondOfs = 0;
				gObj[ClientIndex].PerSocketContext->IOContext[1].IOOperation = 1;
				gObj[ClientIndex].PerSocketContext->m_socket = Accept;
				gObj[ClientIndex].PerSocketContext->nIndex = ClientIndex;

				nRet = WSARecv(Accept, &gObj[ClientIndex].PerSocketContext->IOContext[0].wsabuf , 1, (unsigned long*)&RecvBytes, &Flags, 
						&gObj[ClientIndex].PerSocketContext->IOContext[0].Overlapped, NULL);

				if ( nRet == -1 )
				{
					if ( WSAGetLastError() != WSA_IO_PENDING )
					{
						g_Log.AddC(TColor::Azure, "error-L1 : WSARecv() failed with error %d", WSAGetLastError() );
						gObj[ClientIndex].PerSocketContext->IOContext[0].nWaitIO = 4;
						CloseClient(gObj[ClientIndex].PerSocketContext, 0);
						LeaveCriticalSection(&criti);
						continue;
					}
				}

				gObj[ClientIndex].PerSocketContext->IOContext[0].nWaitIO  = 1;
				gObj[ClientIndex].PerSocketContext->dwIOCount++;

				LeaveCriticalSection(&criti);
				GSProtocol.GCSendPlatformHandshake(ClientIndex); // S22: join result follows the verified 0xFB handshake
			}
		}
	}
	__finally
	{
		
		if ( g_CompletionPort != NULL )
		{
			// local: IOCP_SHUTDOWN_KEY instead of key 0 (9.5 made each worker close gObj[0]) and wait before closing the port
			for ( int i = 0 ; i < g_dwThreadCount ; i++ )
			{
				PostQueuedCompletionStatus( g_CompletionPort , 0, IOCP_SHUTDOWN_KEY, 0);
			}

			for ( int i = 0 ; i < g_dwThreadCount ; i++ )
			{
				if ( g_ThreadHandles[i] == NULL )
				{
					continue;
				}

				if ( WaitForSingleObject(g_ThreadHandles[i], 5000) == WAIT_TIMEOUT )
				{
					TerminateThread(g_ThreadHandles[i], 0);
				}

				CloseHandle(g_ThreadHandles[i]);
				g_ThreadHandles[i] = NULL;
			}
		}

		if ( g_CompletionPort != NULL )
		{
			CloseHandle(g_CompletionPort);
			g_CompletionPort = NULL;
		}
		if ( g_Listen != INVALID_SOCKET )
		{
			closesocket( g_Listen);
			g_Listen = INVALID_SOCKET;
		}
	}

	return 1;
		
}

DWORD CIOCP::ServerWorkerThread()
{
	HANDLE CompletionPort;
	DWORD dwIoSize;
	unsigned long RecvBytes;
	unsigned long Flags;
	DWORD dwSendNumBytes;
	BOOL bSuccess;
	int nRet;
#ifdef _WIN64
	ULONGLONG ClientIndex;
#else
	ULONG ClientIndex;
#endif
	_PER_SOCKET_CONTEXT * lpPerSocketContext;
	LPOVERLAPPED lpOverlapped;
	_PER_IO_CONTEXT * lpIOContext;
	
	

	CompletionPort=this->g_CompletionPort;
	dwSendNumBytes=0;
	bSuccess=0;
	lpPerSocketContext=0;
	lpOverlapped=0;
	lpIOContext=0;
	
	while ( true )
	{
		bSuccess=GetQueuedCompletionStatus( CompletionPort, &dwIoSize, &ClientIndex, &lpOverlapped, -1); // WAIT_FOREVER

		if ( lpOverlapped == NULL && ClientIndex == IOCP_SHUTDOWN_KEY )	// local: posted by the __finally of IocpServerWorker
		{
			return 0;
		}

		if(gObj[ClientIndex].m_socket == INVALID_SOCKET)
		{
			continue;
		}
		if (bSuccess == 0)
		{
			if (lpOverlapped != 0)
			{
				int aError = GetLastError();
				if ( (aError != ERROR_NETNAME_DELETED) && (aError != ERROR_CONNECTION_ABORTED) && (aError != ERROR_OPERATION_ABORTED) && (aError != ERROR_SEM_TIMEOUT) && (aError != ERROR_HOST_UNREACHABLE) )
				{
					EnterCriticalSection(&criti);
					g_Log.Add("Error Thread : GetQueueCompletionStatus( %d )", GetLastError());
					LeaveCriticalSection(&criti);
					return 0;
				}
			}
		}

		EnterCriticalSection(&criti);

		lpPerSocketContext=gObj[ClientIndex].PerSocketContext;
		lpPerSocketContext->dwIOCount --;

		if ( dwIoSize == 0 )
		{
			CloseClient(lpPerSocketContext, 0);
			LeaveCriticalSection(&criti);
			continue;
		}

		lpIOContext = (_PER_IO_CONTEXT *)lpOverlapped;

		if ( lpIOContext == 0 )
		{
			LeaveCriticalSection(&criti);
			continue;
		}

		if ( lpIOContext->IOOperation == 1 )
		{
			lpIOContext->nSentBytes += dwIoSize;

			if ( lpIOContext->nSentBytes >= lpIOContext->nTotalBytes )
			{
				lpIOContext->nWaitIO = 0;
						
				if ( lpIOContext->nSecondOfs > 0)
				{
					IoSendSecond(lpPerSocketContext);
				}
			}
			else
			{
				IoMoreSend(lpPerSocketContext);
			}
			
		}
		else if ( lpIOContext->IOOperation == 0 )
		{
			RecvBytes = 0;
			lpIOContext->nSentBytes += dwIoSize;

			if ( RecvDataParse(lpIOContext, lpPerSocketContext->nIndex ) == 0 )
			{
				g_Log.Add("error-L1 : Socket Header error %d, %d", WSAGetLastError(), lpPerSocketContext->nIndex);
				CloseClient(lpPerSocketContext, 0);
				LeaveCriticalSection(&criti);
				continue;
			}

			lpIOContext->nWaitIO = 0;
			Flags = 0;
			memset(&lpIOContext->Overlapped, 0, sizeof (WSAOVERLAPPED));
			lpIOContext->wsabuf.len = MAX_IO_BUFFER_SIZE - lpIOContext->nSentBytes;
			lpIOContext->wsabuf.buf = (char*)&lpIOContext->Buffer[lpIOContext->nSentBytes];
			lpIOContext->IOOperation = 0;
			if( lpPerSocketContext->m_socket != INVALID_SOCKET)
			{
				try
				{
				nRet = WSARecv(lpPerSocketContext->m_socket, &lpIOContext->wsabuf, 1, &RecvBytes, &Flags,
						&lpIOContext->Overlapped, NULL);
				}
				catch( const std::exception &e)
				{
					char text[1000];
					sprintf(text,"Exception %s was detected",e.what());
					MessageBoxA(0,text,0,0);
						///LeaveCriticalSection(&criti);
						//continue;
				}
			}
			else
			{
				LeaveCriticalSection(&criti);
				continue;
			}

			if ( nRet == -1 )
			{
				if ( WSAGetLastError() != WSA_IO_PENDING)
				{
					g_Log.Add("WSARecv() failed with error %d", WSAGetLastError() );
					CloseClient(lpPerSocketContext, 0);
					LeaveCriticalSection(&criti);
					continue;
				}
			}

			lpPerSocketContext->dwIOCount ++;
			lpIOContext->nWaitIO = 1;
		}
		LeaveCriticalSection(&criti);
		

	}

	return 1;
}

// dump RecvDataParse 1402E12AA..1402E12CF (C3), 1402E13F3..1402E1418 (C4), 1402E14CB..1402E14F0 (C1 / C2): every packet is
// counted after it is extracted (PlayerData+0xA850, cleared every second); at AntiHack.ini [AntiHack] PacketLimit
// (g_ConfigRead+2360, read at 1402E12C5) the user is logged (1402E16BF..1402E16FA) and gets FA:A5 (1402E1701 ->
// GCSendDisableReconnect 140615B70, closed 5 seconds later) and the parse stops. The C6 frame of a mobile client skips the log
static bool RecvPacketPerSecondCheck(int uIndex)
{
	LPOBJ lpObj = &gObj[uIndex];

	lpObj->m_PlayerData->PacketsPerSecond++;

	if ( lpObj->m_PlayerData->PacketsPerSecond < g_ConfigRead.data.common.PacketLimit )
	{
		return true;
	}

	g_Log.AddC(TColor::Red, "[Anti-Hack][%s][%s][%s] Packets Per Second: %d / %d,", lpObj->AccountID, lpObj->Name,
		lpObj->m_PlayerData->Ip_addr, lpObj->m_PlayerData->PacketsPerSecond, g_ConfigRead.data.common.PacketLimit);

	GSProtocol.GCSendDisableReconnect(uIndex);
	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_1402E0E80: complete receive/decrypt/frame owner.
// Local corrections: retain partial headers, reject impossible lengths and forward the full rebuilt C1/C2 size; C6 and native trace metrics are preserved.
bool CIOCP::RecvDataParse(_PER_IO_CONTEXT * lpIOContext, int uIndex)
{
	if (lpIOContext == NULL || ObjectMaxRange(uIndex) == FALSE)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[uIndex];

	if (lpObj->m_PlayerData == NULL || lpIOContext->nSentBytes < 0 || lpIOContext->nSentBytes > MAX_IO_BUFFER_SIZE)
	{
		return false;
	}

	unsigned char* recvbuf;
	int lOfs;
	int size;
	BYTE headcode;
	BYTE xcode;

	if ( lpIOContext->nSentBytes < 3 )
	{
		return true;
	}

	lOfs=0;
	size=0;
	xcode=0;
	recvbuf = lpIOContext->Buffer;

	int recvsize = lpIOContext->nSentBytes;

	// dump RecvDataParse: the plain text buffer is as large as the receive buffer (a C4 frame decrypts up to its own size)
	unsigned char byDec[MAX_IO_BUFFER_SIZE];
	
	while ( true )
	{
		// A coalesced read can leave only part of the next header. Keep it until the next completion.
		if (lpIOContext->nSentBytes < sizeof(PBMSG_HEAD) ||
			((recvbuf[lOfs] == 0xC2 || recvbuf[lOfs] == 0xC4 || recvbuf[lOfs] == 0xC6) && lpIOContext->nSentBytes < sizeof(PWMSG_HEAD)))
		{
			if (lOfs > 0 && lpIOContext->nSentBytes > 0)
			{
				memmove(recvbuf, &recvbuf[lOfs], lpIOContext->nSentBytes);
			}

			break;
		}

		if ( recvbuf[lOfs] == 0xC1 ||
			 recvbuf[lOfs] == 0xC3 )
		{
			PBMSG_HEAD* lphead = (PBMSG_HEAD*)(recvbuf + lOfs);
			size = lphead->size;
			headcode = lphead->headcode;
			xcode = recvbuf[lOfs];
		}
		else if ( recvbuf[lOfs] == 0xC2 ||
			      recvbuf[lOfs] == 0xC4 ||
			      recvbuf[lOfs] == 0xC6 )	// dump 1402E0EFB: C6 = mobile frame, size as C2
		{
			PWMSG_HEAD* lphead = (PWMSG_HEAD*)(recvbuf + lOfs);
			size = ((WORD)(lphead->sizeH) << 8);
			size |= (WORD)(lphead->sizeL);
			headcode = lphead->headcode;
			xcode				= recvbuf[lOfs];
		}

		else
		{
			g_Log.Add("error-L1 : Header error (%s %d)lOfs:%d, size:%d",
											__FILE__, __LINE__,
											lOfs,
											lpIOContext->nSentBytes);

			lpIOContext->nSentBytes = 0;
			return FALSE;
		}

		int iHeaderSize = (xcode == 0xC1 || xcode == 0xC3) ? sizeof(PBMSG_HEAD) : sizeof(PWMSG_HEAD);

		if (size < iHeaderSize || size > MAX_IO_BUFFER_SIZE)
		{
			g_Log.Add("error-L1 : size %d",
				size);

			return false;
		}

		if ( size <= lpIOContext->nSentBytes )
		{
			if ( xcode == 0xC6 )
			{
				if ( this->RecvMobileDataParse(&recvbuf[lOfs], size, uIndex) == false )
				{
					return false;
				}
			}

			else if ( xcode == 0xC3 )
			{
				// dump RecvDataParse 1402E11E5..1402E1316: plain text = [serial][head][body], rebuilt as C1 (size ret+1)
				int ret = g_RecvSessionCryptor.Decrypt(uIndex, &byDec[2], &recvbuf[lOfs + 2], size - 2);

				// dump 1402E1212 -> 1402E1661: a failed decryption is logged and stops the parse (the client is closed)
				if (ret < 2)
				{
					g_Log.AddC(TColor::Red, "Decrypt1> Failed %d", uIndex);
					return false;
				}

				BYTE btSerial = byDec[2];

				headcode = byDec[3];
				byDec[1] = 0xC1;
				byDec[2] = ret + 1;

				CStreamPacketEngine_Server PacketStream;
				PacketStream.Clear();

				if (PacketStream.AddData(&byDec[1], ret + 1) == 0)
				{

					g_Log.AddC(TColor::Red,  "error-L1 : CStreamPacketEngine Adding Error : ip = %s account:%s name:%s HEAD:%x (%s,%d) State:%d",
						lpObj->m_PlayerData->Ip_addr,
						lpObj->AccountID, lpObj->Name,
						headcode,
						__FILE__, __LINE__,
						lpObj->Connected);

					return 0;
				}

				if ( PacketStream.ExtractPacket(byDec) != 0 )
				{
					g_Log.AddC(TColor::Red,  "error-L1 : CStreamPacketEngine ExtractPacket Error : ip = %s account:%s name:%s HEAD:%x (%s,%d) State:%d",
						lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, headcode, __FILE__, __LINE__, lpObj->Connected);

					return 0;
				}

				if ( RecvPacketPerSecondCheck(uIndex) == false )
				{
					return false;
				}

				g_AttackSpeedData.TracePacket(uIndex, false, byDec, ret);	// dump 1402E0E80 -> 1402AD080
				ProtocolTranslateS22P13Recv(&byDec[2], (ret + 1 > 3) ? &byDec[3] : NULL);
				headcode = byDec[2];
				GSProtocol.ProtocolCore(headcode, byDec, ret + 1, uIndex, 1, 0, btSerial);
			}

			else if ( xcode == 0xC4 )
			{
				// dump RecvDataParse 1402E1324..1402E145F: plain text = [serial][head][body], rebuilt as C2 (size ret+2)
				int ret = g_RecvSessionCryptor.Decrypt(uIndex, &byDec[3], &recvbuf[lOfs + 3], size - 3);

				// dump 1402E1351 -> 1402E16B3: a failed decryption is logged and stops the parse (the client is closed)
				if (ret < 2)
				{
					g_Log.AddC(TColor::Red, "Decrypt2> Failed %d", uIndex);
					return false;
				}

				BYTE btSerial = byDec[3];

				headcode = byDec[4];
				byDec[1] = 0xC2;
				WORD size = (ret &0xFFFF)+2;
				byDec[2] = SET_NUMBERH(size);
				byDec[3] = SET_NUMBERL(size);

				CStreamPacketEngine_Server PacketStream;

				PacketStream.Clear();
				if ( PacketStream.AddData(&byDec[1], ret+2) == 0 )
				{
					g_Log.AddC(TColor::Red,  "error-L1 : CStreamPacketEngine Adding Error : ip = %s account:%s name:%s HEAD:%x (%s,%d) State:%d",
						lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, headcode, __FILE__, __LINE__, lpObj->Connected);
					return false;
				}

				if ( PacketStream.ExtractPacket(byDec) != 0 )
				{
					g_Log.AddC(TColor::Red,  "error-L1 : CStreamPacketEngine ExtractPacket Error : ip = %s account:%s name:%s HEAD:%x (%s,%d) State:%d",
						lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, headcode, __FILE__, __LINE__, lpObj->Connected);
					return false;
				}

				if ( RecvPacketPerSecondCheck(uIndex) == false )
				{
					return false;
				}

				g_AttackSpeedData.TracePacket(uIndex, false, byDec, ret);
				ProtocolTranslateS22P13Recv(&byDec[3], (ret + 2 > 4) ? &byDec[4] : NULL);
				headcode = byDec[3];
				GSProtocol.ProtocolCore(headcode, byDec, ret + 2, uIndex, 1, 0, btSerial);
			}
			else
			{
				CStreamPacketEngine_Server ps;
				ps.Clear();

				if ( ps.AddData(&recvbuf[lOfs], size) == 0 )
				{
					g_Log.AddC(TColor::Red,  "error-L1 : CStreamPacketEngine Adding Error : ip = %s account:%s name:%s HEAD:%x (%s,%d) State:%d",
						lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, headcode, __FILE__, __LINE__, lpObj->Connected);
					return 0;
				}

				if ( ps.ExtractPacket(byDec) != 0 )
				{
					g_Log.AddC(TColor::Red,  "error-L1 : CStreamPacketEngine ExtractPacket Error : ip = %s account:%s name:%s HEAD:%x (%s,%d) State:%d",
						lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, headcode, __FILE__, __LINE__, lpObj->Connected);
					return 0;
				}

				if ( RecvPacketPerSecondCheck(uIndex) == false )
				{
					return 0;
				}

				g_AttackSpeedData.TracePacket(uIndex, false, byDec, size);
				if (byDec[0] == 0xC1 && size >= 3)
				{
					ProtocolTranslateS22P13Recv(&byDec[2], (size > 3) ? &byDec[3] : NULL);
					headcode = byDec[2];
				}
				else if (byDec[0] == 0xC2 && size >= 4)
				{
					ProtocolTranslateS22P13Recv(&byDec[3], (size > 4) ? &byDec[4] : NULL);
					headcode = byDec[3];
				}
				GSProtocol.ProtocolCore(headcode, byDec, size, uIndex, 0, 0, -1); // here
			}

			lOfs += size; // wait
			lpIOContext->nSentBytes  -= size;

			if ( lpIOContext->nSentBytes <= 0 )
			{
				break;
			}
		}
		else if ( lOfs > 0 )
		{
			// dump 1402E17EA..1402E17FB: the incomplete rest is moved down (under the receive buffer size) and the parse waits
			if ( lpIOContext->nSentBytes < MAX_IO_BUFFER_SIZE )
			{
				memmove(recvbuf, &recvbuf[lOfs], lpIOContext->nSentBytes);
				g_Log.Add("Message copy %d", lpIOContext->nSentBytes);
			}
			break;
		
		}
		else
		{
			break;
		}
		
	}

	return true;
}

// dump RecvDataParse 1402E0F3F..1402E11B8 (C6 frame of a mobile client, split out of RecvDataParse): plain text =
// [C1 | C2][serial][head][body] with the mobile codes, rebuilt as C1 / C2 with the PC codes. As in the dump the size of the
// rebuilt packet is the plain text size + 1 (C1) / + 2 (C2), one byte more than what is copied (that byte is 0 here, stack
// garbage in the dump), and the packet goes to ProtocolCore with that size, the mobile frame flag and the serial.
// A failure stops the parse of the whole buffer (false)
bool CIOCP::RecvMobileDataParse(BYTE * lpRecv, int iSize, int uIndex)
{
	BYTE byPlain[MAX_IO_BUFFER_SIZE];
	BYTE byPacket[MAX_IO_BUFFER_SIZE];

	int ret = g_MobileRecvCryptor.Decrypt(uIndex, byPlain, &lpRecv[3], iSize - 3);

	if ( ret < 0 )
	{
		g_Log.AddC(TColor::Red, "MobileDecrypt C6> Failed %d", uIndex);
		return false;
	}

	// local guard: the dump copies ret - 2 bytes without checking it (a plain text shorter than type + serial)
	if ( ret < 2 )
	{
		g_Log.AddC(TColor::Red, "MobileDecrypt C6> Failed %d", uIndex);
		return false;
	}

	BYTE btSerial = byPlain[1];
	BYTE headcode;
	WORD wSize;

	if ( byPlain[0] == 0xC1 )
	{
		wSize = (BYTE)(ret + 1);

		byPacket[0] = 0xC1;
		byPacket[1] = (BYTE)wSize;
		memcpy(&byPacket[2], &byPlain[2], ret - 2);
		byPacket[ret] = 0;
	}

	else if ( byPlain[0] == 0xC2 )
	{
		wSize = (WORD)(ret + 2);

		byPacket[0] = 0xC2;
		byPacket[1] = SET_NUMBERH(wSize);
		byPacket[2] = SET_NUMBERL(wSize);
		memcpy(&byPacket[3], &byPlain[2], ret - 2);
		byPacket[ret + 1] = 0;
	}

	else
	{
		g_Log.AddC(TColor::Red, "[Anti-Hack] Mobile client %d invalid original type 0x%02X", uIndex, byPlain[0]);
		return false;
	}

	CStreamPacketEngine_Server PacketStream;
	PacketStream.Clear();

	if ( PacketStream.AddData(byPacket, wSize) == 0 )
	{
		return false;
	}

	if ( PacketStream.ExtractPacket(byPacket) != 0 )
	{
		return false;
	}

	LPOBJ lpObj = &gObj[uIndex];

	lpObj->m_PlayerData->PacketsPerSecond++;

	if ( lpObj->m_PlayerData->PacketsPerSecond >= g_ConfigRead.data.common.PacketLimit )
	{
		GSProtocol.GCSendDisableReconnect(uIndex);
		return false;
	}

	if ( byPacket[0] == 0xC1 )
	{
		ProtocolTranslateRecv(&byPacket[2], (wSize > 3) ? &byPacket[3] : NULL);
		headcode = byPacket[2];
	}

	else
	{
		ProtocolTranslateRecv(&byPacket[3], (wSize > 4) ? &byPacket[4] : NULL);
		headcode = byPacket[3];
	}

	GSProtocol.ProtocolCore(headcode, byPacket, wSize, uIndex, 1, 1, btSerial);
	return true;
}

bool CIOCP::DataSend(int aIndex, unsigned char* lpMsg, DWORD dwSize, bool Encrypt)
{
	unsigned long SendBytes;
	_PER_SOCKET_CONTEXT * lpPerSocketContext;
	unsigned char * SendBuf;
	BYTE BUFFER[65535];

	if (aIndex < g_ConfigRead.server.GetObjectStartUserIndex())
	{
		return true;
	}

	#if(GAMESERVER_UPDATE>=2201)
	// S22 sub_1402E1870 -> sub_1402E0130: copy before IOCP locking.
	if (CLuaExecutor::CapturePacket(aIndex, lpMsg, dwSize, Encrypt))
	{
		return true;
	}
	#endif

	EnterCriticalSection(&criti);

	if (ObjectMaxRange(aIndex) == FALSE)
	{
		g_Log.Add("error-L2 : Index(%d) %x %x %x ", dwSize, lpMsg[0], lpMsg[1], lpMsg[2]);
		LeaveCriticalSection(&criti);
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	// not in the dump: an offline character (store / levelling) whose client is gone has nobody to send to. Every packet failed
	// (WSASend 10038, no crypto session) with a log line and a CloseClient
	// a player that just left (party lists and delayed messages still name his index) has no socket either
	if (lpObj->m_socket == INVALID_SOCKET)	// not by Type: gObjDel has already emptied the slot of a player that left
	{
		LeaveCriticalSection(&criti);
		return lpObj->m_bOff;
	}

	if (gStalkProtocol)
	{
		if (gStalkProtocolId[0] == lpObj->AccountID[0])
		{
			if (gStalkProtocolId[1] == lpObj->AccountID[1])
			{
				if (!strcmp(gStalkProtocolId, lpObj->AccountID))
				{
					g_Log.AddHeadHex("DATA SEND", lpMsg, dwSize);
				}
			}
		}
	}

	if (lpMsg[0] != 0xC1 && lpMsg[0] != 0xC2 &&
		lpMsg[0] != 0xC3 && lpMsg[0] != 0xC4)
	{
		g_Log.AddC(TColor::Red, "[ERROR] Trying to send packet without HEADER (%s)(%s)", lpObj->AccountID, lpObj->Name);
		LeaveCriticalSection(&criti);
		return FALSE;
	}

	// dump 1402E1870 / 1405CE2B0: a paused client (FA:40) only receives these heads
	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData != NULL && lpObj->m_PlayerData->m_bClientPause == true)
	{
		BYTE btHead = (lpMsg[0] == 0xC1 || lpMsg[0] == 0xC3) ? lpMsg[2] : lpMsg[3];

		switch (btHead)
		{
			case 0x26:
			case 0x41:
			case 0x81:
			case 0x86:
			case 0x90:
			case 0xC8:
			case 0xF7:
			{
				break;
			}

			default:
			{
				LeaveCriticalSection(&criti);
				return true;
			}
		}
	}

	g_AttackSpeedData.TracePacket(aIndex, true, lpMsg, dwSize);	// dump 1402E1870 -> 1402AD080

	// dump DataSend 1402E1A58..1402E1AF3: item data / join result masked in place before any encryption (every client)
	{
		bool bByteSize = lpMsg[0] == 0xC1 || lpMsg[0] == 0xC3;
		BYTE btHead = bByteSize ? lpMsg[2] : lpMsg[3];
		BYTE btSub = bByteSize ? lpMsg[3] : lpMsg[4];

		if (PacketObfuscationCheck(btHead, btSub) == true)
		{
			PacketObfuscationApply(aIndex, btHead, lpMsg, dwSize);
		}
	}

#ifdef EMU_NOCRYPT
	if (lpMsg[0] == 0xC3)
	{
		lpMsg[0] = 0xC1;
	}
	if (lpMsg[0] == 0xC4)
	{
		lpMsg[0] = 0xC2;
	}
#endif

#ifdef C3C4_DISABLECRYPT
	if (lpMsg[0] == 0xC3)
	{
		lpMsg[0] = 0xC1;
	}
	if (lpMsg[0] == 0xC4)
	{
		lpMsg[0] = 0xC2;
	}
#endif

	// dump DataSend 1402E1AF8..1402E1C74: to a client verified as MOBILE every packet (C1 / C3 and C2 / C4) goes as
	// C6 [size H][size L] + AES of [C1 | C2][send serial][head][body] with the mobile codes; a failed encryption drops it
	if (lpObj->m_iHandshakePlatform == 1 && lpObj->m_bPlatformVerified == true)
	{
		int iPlainSize;

		if (lpMsg[0] == 0xC1 || lpMsg[0] == 0xC3)
		{
			BUFFER[0] = 0xC1;
			BUFFER[1] = lpObj->m_PlayerData->m_SerialCheck.GetSendSerial();
			memcpy(&BUFFER[2], &lpMsg[2], dwSize - 2);
			ProtocolTranslateSend(&BUFFER[2], (dwSize > 3) ? &BUFFER[3] : NULL);
			iPlainSize = dwSize;
		}

		else
		{
			BUFFER[0] = 0xC2;
			BUFFER[1] = lpObj->m_PlayerData->m_SerialCheck.GetSendSerial();
			memcpy(&BUFFER[2], &lpMsg[3], dwSize - 3);
			ProtocolTranslateSend(&BUFFER[2], (dwSize > 4) ? &BUFFER[3] : NULL);
			iPlainSize = dwSize - 1;
		}

		// local guard: ExSendBuf (MAX_EXSENDBUF_SIZE) is smaller than the dump buffer (128000, its Max msg limit)
		if (g_MobileSendCryptor.Encrypt(aIndex, NULL, BUFFER, iPlainSize) + 3 > MAX_EXSENDBUF_SIZE)
		{
			g_Log.Add("Error : Max msg(%d) %s %d", dwSize, __FILE__, __LINE__);
			CloseClient(aIndex);
			LeaveCriticalSection(&criti);
			return false;
		}

		int ret = g_MobileSendCryptor.Encrypt(aIndex, &ExSendBuf[3], BUFFER, iPlainSize);

		if (ret < 0)
		{
			LeaveCriticalSection(&criti);
			return false;
		}

		ExSendBuf[0] = 0xC6;
		ExSendBuf[1] = SET_NUMBERH(ret + 3);
		ExSendBuf[2] = SET_NUMBERL(ret + 3);
		SendBuf = ExSendBuf;
		dwSize = ret + 3;
	}

	// dump DataSend 1402E1C79..1402E1D1B: the size byte is replaced by the send serial (NSerialCheck) while encrypting
	// S22 Part 1-3 PC opcode translation: copy to BUFFER so caller's lpMsg is never mutated
	else
	{
		if (dwSize > sizeof(BUFFER))
		{
			g_Log.Add("Error : Max msg(%d) %s %d", dwSize, __FILE__, __LINE__);
			CloseClient(aIndex);
			LeaveCriticalSection(&criti);
			return false;
		}

		memcpy(BUFFER, lpMsg, dwSize);

		if ((BUFFER[0] == 0xC1 || BUFFER[0] == 0xC3) && dwSize >= 3)
		{
			ProtocolTranslateS22P13Send(&BUFFER[2], (dwSize > 3) ? &BUFFER[3] : NULL);
		}
		else if ((BUFFER[0] == 0xC2 || BUFFER[0] == 0xC4) && dwSize >= 4)
		{
			ProtocolTranslateS22P13Send(&BUFFER[3], (dwSize > 4) ? &BUFFER[4] : NULL);
		}

		if (BUFFER[0] == 0xC3 || BUFFER[0] == 0xC4)
		{
			int ret;
			BYTE btsize;

			if (BUFFER[0] == 0xC3)
			{
				btsize = BUFFER[1];
				BUFFER[1] = lpObj->m_PlayerData->m_SerialCheck.GetSendSerial();
				ret = g_SendSessionCryptor.Encrypt(aIndex, &ExSendBuf[2], &BUFFER[1], dwSize - 1);
				BUFFER[1] = btsize;
				ExSendBuf[0] = 0xC3;
				ExSendBuf[1] = ret + 2;
				SendBuf = ExSendBuf;
				dwSize = ret + 2;
			}
			else
			{
				btsize = BUFFER[2];
				BUFFER[2] = lpObj->m_PlayerData->m_SerialCheck.GetSendSerial();
				ret = g_SendSessionCryptor.Encrypt(aIndex, &ExSendBuf[3], &BUFFER[2], dwSize - 2);
				BUFFER[2] = btsize;
				ExSendBuf[0] = 0xC4;
				ExSendBuf[1] = SET_NUMBERH(ret + 3);
				ExSendBuf[2] = SET_NUMBERL(ret + 3);
				SendBuf = ExSendBuf;
				dwSize = ret + 3;
			}

			// local guard: the dump has no check here and would send the 1/2 header bytes of an index without session
			if (ret < 0)
			{
				g_Log.AddC(TColor::Red, "[ERROR] Packet encrypt failed, no crypto session (%d)(%s)(%s)", aIndex, lpObj->AccountID, lpObj->Name);
				LeaveCriticalSection(&criti);
				return false;
			}
		}
		else
		{
			SendBuf = BUFFER;
		}
	}
	

	if ( lpObj->Connected < PLAYER_CONNECTED )
	{
		LeaveCriticalSection(&criti);
		return false;
	}

	lpPerSocketContext= lpObj->PerSocketContext;

	if ( dwSize > sizeof(lpPerSocketContext->IOContext[0].Buffer))
	{
		g_Log.Add("Error : Max msg(%d) %s %d", dwSize, __FILE__, __LINE__);
		CloseClient(aIndex);
		LeaveCriticalSection(&criti);
		return false;
	}

	_PER_IO_CONTEXT  * lpIoCtxt;

	lpIoCtxt = &lpPerSocketContext->IOContext[1];

	if ( lpIoCtxt->nWaitIO > 0 )
	{
		if ( ( lpIoCtxt->nSecondOfs + dwSize ) > MAX_IO_BUFFER_SIZE-1 )
		{
			g_Log.Add("(%d)error-L2 MAX BUFFER OVER %d %d %d [%s][%s]", aIndex, lpIoCtxt->nTotalBytes, lpIoCtxt->nSecondOfs, dwSize, lpObj->AccountID, lpObj->Name);
			lpIoCtxt->nWaitIO = 0;
			CloseClient(aIndex);
			LeaveCriticalSection(&criti);
			return true;
		}

		memcpy( &lpIoCtxt->BufferSecond[lpIoCtxt->nSecondOfs], SendBuf, dwSize);
		lpIoCtxt->nSecondOfs += dwSize;
		LeaveCriticalSection(&criti);
		return true;
	}

	lpIoCtxt->nTotalBytes = 0;
	
	if ( lpIoCtxt->nSecondOfs > 0 )
	{
		memcpy(lpIoCtxt->Buffer, lpIoCtxt->BufferSecond, lpIoCtxt->nSecondOfs);
		lpIoCtxt->nTotalBytes = lpIoCtxt->nSecondOfs;
		lpIoCtxt->nSecondOfs = 0;
	}

	if ( (lpIoCtxt->nTotalBytes+dwSize) > MAX_IO_BUFFER_SIZE-1 )
	{
		g_Log.Add("(%d)error-L2 MAX BUFFER OVER %d %d [%s][%s]", aIndex, lpIoCtxt->nTotalBytes, dwSize, lpObj->AccountID, lpObj->Name);
		lpIoCtxt->nWaitIO = 0;
		CloseClient(aIndex);
		LeaveCriticalSection(&criti);
		return false;
	}

	memcpy( &lpIoCtxt->Buffer[lpIoCtxt->nTotalBytes], SendBuf, dwSize);
	lpIoCtxt->nTotalBytes += dwSize;
	lpIoCtxt->wsabuf.buf = (char*)&lpIoCtxt->Buffer;
	lpIoCtxt->wsabuf.len = lpIoCtxt->nTotalBytes;
	lpIoCtxt->nSentBytes = 0;
	lpIoCtxt->IOOperation = 1;
	

	if ( WSASend( lpObj->m_socket, &lpIoCtxt->wsabuf , 1, &SendBytes, 0, &lpIoCtxt->Overlapped, NULL) == -1 )
	{

		if ( WSAGetLastError() != WSA_IO_PENDING )	
		{
			lpIoCtxt->nWaitIO = 0;
			

			if ( lpIoCtxt->wsabuf.buf[0] == 0xC1 )
			{
				g_Log.Add("(%d)WSASend(%d) failed with error [%x][%x] %d %s ", __LINE__, aIndex, (BYTE)lpIoCtxt->wsabuf.buf[0],
					(BYTE)lpIoCtxt->wsabuf.buf[2], WSAGetLastError(), lpObj->m_PlayerData->Ip_addr);
			}
			else if ( lpIoCtxt->wsabuf.buf[0] == 0xC2 )
			{
				g_Log.Add("(%d)WSASend(%d) failed with error [%x][%x] %d %s ", __LINE__, aIndex, (BYTE)lpIoCtxt->wsabuf.buf[0],
					(BYTE)lpIoCtxt->wsabuf.buf[3], WSAGetLastError(), lpObj->m_PlayerData->Ip_addr);
			}
			CloseClient(aIndex);
			LeaveCriticalSection(&criti);
			return false;
		}
	}
	else
	{
		lpPerSocketContext->dwIOCount ++;
	}
	
	
	lpIoCtxt->nWaitIO = 1;
	LeaveCriticalSection(&criti);
	return true;
}



bool CIOCP::IoSendSecond(_PER_SOCKET_CONTEXT * lpPerSocketContext)
{
	unsigned long SendBytes;
	int aIndex;
	_PER_IO_CONTEXT * lpIoCtxt;

	EnterCriticalSection(&criti);
	aIndex = lpPerSocketContext->nIndex;
	lpIoCtxt = &lpPerSocketContext->IOContext[1];

	if ( lpIoCtxt->nWaitIO > 0 )
	{
		LeaveCriticalSection(&criti);
		return false;
	}

	if ( gObj[aIndex].m_socket == INVALID_SOCKET )	// not in the dump: the player left while a packet was on its way (WSASend 10038)
	{
		lpIoCtxt->nSecondOfs = 0;
		LeaveCriticalSection(&criti);
		return false;
	}

	lpIoCtxt->nTotalBytes = 0;
	if ( lpIoCtxt->nSecondOfs > 0 )
	{
		memcpy(lpIoCtxt->Buffer, lpIoCtxt->BufferSecond, lpIoCtxt->nSecondOfs);
		lpIoCtxt->nTotalBytes = lpIoCtxt->nSecondOfs;
		lpIoCtxt->nSecondOfs = 0;
	}
	else
	{
		LeaveCriticalSection(&criti);
		return false;
	}

	lpIoCtxt->wsabuf.buf = (char*)&lpIoCtxt->Buffer;
	lpIoCtxt->wsabuf.len = lpIoCtxt->nTotalBytes;
	lpIoCtxt->nSentBytes = 0;
	lpIoCtxt->IOOperation = 1;

	if ( WSASend(gObj[aIndex].m_socket, &lpIoCtxt->wsabuf, 1, &SendBytes, 0, &lpIoCtxt->Overlapped, NULL) == -1 )
	{
		if ( WSAGetLastError() != WSA_IO_PENDING )
		{
			g_Log.Add("WSASend(%d) failed with error %d %s ", __LINE__, WSAGetLastError(), gObj[aIndex].m_PlayerData->Ip_addr);
			CloseClient(aIndex);
			LeaveCriticalSection(&criti);
			return false;
		}
	}
	else
	{
		lpPerSocketContext->dwIOCount ++;
	}
	
	lpIoCtxt->nWaitIO = 1;
	LeaveCriticalSection(&criti);
	
	return true;
}

bool CIOCP::IoMoreSend(_PER_SOCKET_CONTEXT * lpPerSocketContext)
{
	unsigned long SendBytes;
	int aIndex;
	_PER_IO_CONTEXT * lpIoCtxt;

	EnterCriticalSection(&criti);
	aIndex = lpPerSocketContext->nIndex;
	lpIoCtxt = &lpPerSocketContext->IOContext[1];

	if ( (lpIoCtxt->nTotalBytes - lpIoCtxt->nSentBytes) < 0 || gObj[aIndex].m_socket == INVALID_SOCKET )
	{
		LeaveCriticalSection(&criti);
		return false;
	}

	lpIoCtxt->wsabuf.buf = (char*)&lpIoCtxt->Buffer[lpIoCtxt->nSentBytes];
	lpIoCtxt->wsabuf.len = lpIoCtxt->nTotalBytes - lpIoCtxt->nSentBytes;
	lpIoCtxt->IOOperation = 1;

	if ( WSASend(gObj[aIndex].m_socket, &lpIoCtxt->wsabuf, 1, &SendBytes, 0, &lpIoCtxt->Overlapped, NULL) == -1 )
	{
		if ( WSAGetLastError() != WSA_IO_PENDING )
		{
			g_Log.Add("WSASend(%d) failed with error %d %s ", __LINE__, WSAGetLastError(), gObj[aIndex].m_PlayerData->Ip_addr);
			CloseClient(aIndex);
			LeaveCriticalSection(&criti);
			return false;
		}
	}
	else
	{
		lpPerSocketContext->dwIOCount ++;
	}
	
	
	lpIoCtxt->nWaitIO = 1;
	LeaveCriticalSection(&criti);
	return true;
}

bool CIOCP::UpdateCompletionPort(SOCKET sd, int ClientIndex, BOOL bAddToList)
{
	_PER_SOCKET_CONTEXT * lpPerSocketContext = NULL;

	HANDLE cp = CreateIoCompletionPort((HANDLE) sd, g_CompletionPort, ClientIndex, 0);

	if ( cp == 0 )
	{
		g_Log.Add("CreateIoCompletionPort: %d", GetLastError() );
		return FALSE;
	}

	gObj[ClientIndex].PerSocketContext->dwIOCount = 0;
	return TRUE;
}

void CIOCP::CloseClient(_PER_SOCKET_CONTEXT * lpPerSocketContext, int result)
{
	int index = -1;
	index = lpPerSocketContext->nIndex ;

	if (index >= g_ConfigRead.server.GetObjectStartUserIndex() && index < g_ConfigRead.server.GetObjectMax())
	{
		if (gObj[index].m_bOff)
		{
			this->CloseOffClient(index);	// the character stays, the socket of its client does not
			return;
		}

		if (gObj[index].m_socket != INVALID_SOCKET)
		{
			g_RecvSessionCryptor.Close(index);	// dump 1402E2337
			g_SendSessionCryptor.Close(index);
			g_MobileRecvCryptor.Close(index);	// dump 1402E2358
			g_MobileSendCryptor.Close(index);

			if (closesocket(gObj[index].m_socket) == -1)
			{
				if (WSAGetLastError() != WSAENOTSOCK)
				{
					return;
				}
			}
			gObj[index].m_socket = INVALID_SOCKET;
		}

		gObjDel(index);
	}
}


// not in the dump: closes only the socket of an offline character, which leaves the server later with gObjDel
void CIOCP::CloseOffClient(int index)
{
	EnterCriticalSection(&criti);

	if ( gObj[index].m_socket != INVALID_SOCKET )
	{
		closesocket(gObj[index].m_socket);
		gObj[index].m_socket = INVALID_SOCKET;
	}

	LeaveCriticalSection(&criti);
}

void CIOCP::CloseClient(int index) // go to game
{
	if ( index < 0 || index > g_ConfigRead.server.GetObjectMax()-1 )
	{
		g_Log.Add("error-L1 : CloseClient index error");
		return;
	}

	if ( gObj[index].Connected == PLAYER_EMPTY )
	{
		g_Log.Add("error-L1 : CloseClient connect error");
		return;
	}

	EnterCriticalSection(&criti);

	g_RecvSessionCryptor.Close(index);	// dump 1402E2429
	g_SendSessionCryptor.Close(index);
	g_MobileRecvCryptor.Close(index);	// dump 1402E2448
	g_MobileSendCryptor.Close(index);

	if ( gObj[index].m_socket != INVALID_SOCKET && gObj[index].m_bOff == false )
	{
		closesocket(gObj[index].m_socket );
		gObj[index].m_socket = INVALID_SOCKET;
	}

	else
	{
	//	closesocket(gObj[index].m_socket );
	}

	LeaveCriticalSection(&criti);
}

void CIOCP::ResponErrorCloseClient(int index)
{
	if ( index < 0 || index > g_ConfigRead.server.GetObjectMax()-1 )
	{
		g_Log.Add("error-L1 : CloseClient index error");
		return;
	}

	if ( gObj[index].Connected == PLAYER_EMPTY )
	{
		g_Log.Add("error-L1 : CloseClient connect error");
		return;
	}

	EnterCriticalSection(&criti);

	g_RecvSessionCryptor.Close(index);	// dump 1402E2555
	g_SendSessionCryptor.Close(index);
	g_MobileRecvCryptor.Close(index);	// dump 1402E2574
	g_MobileSendCryptor.Close(index);

	closesocket(gObj[index].m_socket);
	gObj[index].m_socket = INVALID_SOCKET;
	gObjDel(index);

	LeaveCriticalSection(&criti);
}


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

