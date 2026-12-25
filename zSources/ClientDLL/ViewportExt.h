//////////////////////////////////////////////////////////////////////
// ViewportExt.h
// S22 extra state of the viewport players, dump IGC.dll 22.1.1.0 T4: RTTI CViewportExt (vftable 10E8F084), object
// 10FE3A90 (0x12C4 bytes).
//
// 400 entries {object index, flag item, flag effect}: the flag item (20 * 512 + byte) of every player comes with the
// viewport (C2 12, 10D7CA50) and with C1 41:11 (10D79D70); CFlagSystem creates / releases the flag effect of the entry
// (model = item + 0xAED) and sets the flag of the hero.
// The native C1:14 handler reads header bytes instead of player indices. The SDK
// deliberately fixes that defect against the paired GS count+index producer.
#ifndef VIEWPORTEXT_H
#define VIEWPORTEXT_H

#define MAX_VIEWPORT_EXT			400			// dump 10DBA899
#define VIEWPORT_EXT_NO_FLAG		0xFFFFFFFF
#define VIEWPORT_EXT_FLAG_ITEM		0x2800		// dump 10D79D7C: item 20 * 512 + byte of the packet

// entry (dump 0x0C bytes at +0x04)
struct VIEWPORT_EXT_INFO
{
	WORD wIndex;			// +0x00 object index, 0 = free
	DWORD dwFlag;			// +0x04 flag item, VIEWPORT_EXT_NO_FLAG none
	BYTE* lpEffect;			// +0x08 effect object of the main (malloc 0x3EC, 0x72C0B3), freed with free
};

class CViewportExt
{
public:
	CViewportExt();				// dump 10DBA890
	virtual ~CViewportExt();	// dump 10DBA8C0 (scalar deleting 10DBA8D0)

	int Add(WORD wIndex);							// dump 10DBA900: entry of the index, or a free one (-1 full)
	void Remove(WORD wIndex);						// dump 10DBA960
	VIEWPORT_EXT_INFO* Get(WORD wIndex);			// dump 10DBA9C0
	void SetFlag(WORD wIndex, DWORD dwFlag);		// dump 10DBA9F0

	bool GCViewportPlayerRecv(BYTE* lpMsg, int iSize);			// dump 10D7CA50 (C2 12)
	bool GCViewportDestroyRecv(BYTE* lpMsg, int iSize);		// dump 10D7CAD0 (C1 14)
	bool GCFlagRecv(BYTE* lpMsg, int iSize);					// dump 10D79D70 (C1 41:11)

private:
	VIEWPORT_EXT_INFO m_Info[MAX_VIEWPORT_EXT];		// +0x04
};

extern CViewportExt gViewportExt;	// dump 10FE3A90
#endif
