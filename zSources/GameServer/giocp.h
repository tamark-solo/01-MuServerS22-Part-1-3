// Giocp.h
//------------------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
//------------------------------------------

#ifndef GIOCP_H
#define GIOCP_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define HIDE_ERRORL10
#define MAX_EXSENDBUF_SIZE 14048
#define MAX_IO_BUFFER_SIZE		32768
#define MAX_IO_THREAD_HANDLES	16
#define IOCP_SHUTDOWN_KEY		((ULONG_PTR)-1)	// local: completion key posted to end the worker threads (no gObj index)

struct _PER_IO_CONTEXT
{ 
	WSAOVERLAPPED Overlapped; // 0
	WSABUF wsabuf; 
	unsigned char Buffer[MAX_IO_BUFFER_SIZE]; // 1C
	unsigned char BufferSecond[MAX_IO_BUFFER_SIZE]; // 178C
	int nSecondOfs; // 2EFC
	int nTotalBytes;	// 2F00
	int nSentBytes; // 2F04
	int IOOperation; // 2F08
	int nWaitIO; // 2F0C

}; 


struct _PER_SOCKET_CONTEXT
{
	SOCKET m_socket;	// 0
	int nIndex;	// 4
	_PER_IO_CONTEXT IOContext[2];	// 8
	int dwIOCount;	// 5E28
}; 

class CIOCP
{
public:

	void GiocpInit();
	void GiocpDelete();
	bool CreateGIocp(int server_port);
	void DestroyGIocp();
	bool CreateListenSocket();
	bool RecvDataParse(_PER_IO_CONTEXT * lpIOContext, int uIndex);
	bool RecvMobileDataParse(BYTE * lpRecv, int iSize, int uIndex);	// C6 branch of RecvDataParse (dump 1402E0F3F..1402E11B8)
	bool DataSend(int aIndex, unsigned char* lpMsg, DWORD dwSize, bool Encrypt = true);
	bool IoSendSecond(_PER_SOCKET_CONTEXT * lpPerSocketContext);
	bool IoMoreSend(_PER_SOCKET_CONTEXT * lpPerSocketContext);
	bool UpdateCompletionPort(SOCKET sd, int ClientIndex, BOOL bAddToList);
	void CloseClient(_PER_SOCKET_CONTEXT * lpPerSocketContext, int result);
	void CloseClient(int index);
	void CloseOffClient(int index);	// the socket of an offline character only
	void ResponErrorCloseClient(int index);

private:

	unsigned char* ExSendBuf;
	int g_ServerPort;
	HANDLE g_IocpThreadHandle;
	HANDLE g_ThreadHandles[MAX_IO_THREAD_HANDLES];
	friend class CNetLock;
	CRITICAL_SECTION criti;
	bool m_bLockReady;	// criti exists (CreateGIocp)
	enum SOCKET_FLAG;
	DWORD g_dwThreadCount;
	HANDLE g_CompletionPort;	
	SOCKET g_Listen;

	static void IocpServerWorkerEP(void *pThis)
	{
			CIOCP *pt = (CIOCP*)pThis;
			pt->IocpServerWorker(pThis);
	}

	static void ServerWorkerThreadEP(void *pThis)
	{
			CIOCP *pt = (CIOCP*)pThis;
			pt->ServerWorkerThread();
	}

	DWORD WINAPI IocpServerWorker(void * p);
	DWORD WINAPI ServerWorkerThread();

};

extern CIOCP IOCP;

// The network threads hold criti while they handle a packet and while they take a character out of the game (CloseClient -> gObjDel),
// and enter the locks of the features from there. Any other thread (timer, DataServer answers) that sends a packet while it holds such a
// lock waits for criti in the opposite order: both threads stood still, and the whole GameServer with them (2026-12-27: DGAnsLoad of the
// recovery potion against GDReqSave of a character that left). So: criti first, then the lock of the feature. criti can be entered again.
class CNetLock
{
public:
	CNetLock() : m_bEntered(Enter()) {}
	~CNetLock() { Leave(this->m_bEntered); }

	// for the functions with __try, which cannot have objects with a destructor
	static bool Enter()
	{
		if (IOCP.m_bLockReady == false)
		{
			return false;
		}

		EnterCriticalSection(&IOCP.criti);
		return true;
	}

	static void Leave(bool bEntered)
	{
		if (bEntered)
		{
			LeaveCriticalSection(&IOCP.criti);
		}
	}

private:
	CNetLock(const CNetLock &);
	CNetLock & operator=(const CNetLock &);
	bool m_bEntered;
};

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

