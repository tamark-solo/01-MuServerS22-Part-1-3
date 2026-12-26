//////////////////////////////////////////////////////////////////////
// ModelView.cpp
#include "stdafx.h"
#include "ModelView.h"
#include "HookManager.h"
#include "CustomMonster.h"
#include "UIRender.h"
#include "FontRenderer.h"
#include "MapAttrExt.h"
#include "MainModel.h"
#include "MainGame.h"
#include "MapFog.h"
#include <algorithm>
#include <cmath>
#include <cfloat>
#include <climits>

CModelView gModelView;
BYTE* g_lpModelViewCharacter = NULL;

// dump 1262DA95..1262DAE6: the state of the main that the preview changes, saved and restored as these byte ranges. They were one
// block in the older main (0x0C138DB0); the main 1.21.25.0 and later keep them apart, so they are listed one by one.
struct MAIN_STATE_RANGE
{
	DWORD dwAddress;
	int iSize;
};

static const MAIN_STATE_RANGE g_MainStateRanges[] =
{
	{ 0x0C28020C, 0x1C },	// viewport origin, screen center and blend mode
	{ 0x0C2800FA, 2 },		// main 0165AD4E and MAIN_ALPHA_TEST_ENABLE
	{ 0x0C280104, 1 },
	{ 0x0C280044, 1 },
	{ 0x0C280020, 0x18 },	// perspective and viewport size
	{ MAIN_FOG_ENABLE, 1 },
	{ MAIN_TEXTURE_ENABLE, 2 },		// and the depth test at +1 (main 0165B7C6)
	{ MAIN_CULL_FACE_ENABLE, 2 },	// and MAIN_DEPTH_MASK_ENABLE at +1
	{ MAIN_CAMERA_MATRIX, 48 },
	{ MAIN_CACH_TEXTURE, 4 },
};

#define MAIN_STATE_BYTES	(0x1C + 2 + 1 + 1 + 0x18 + 1 + 2 + 2 + 48 + 4)

static void CopyMainState(BYTE* lpBuffer, bool bRestore)
{
	for (int i = 0; i < _countof(g_MainStateRanges); i++)
	{
		void* lpMain = reinterpret_cast<void*>(g_MainStateRanges[i].dwAddress);

		memcpy(bRestore ? lpMain : lpBuffer, bRestore ? lpBuffer : lpMain, g_MainStateRanges[i].iSize);
		lpBuffer += g_MainStateRanges[i].iSize;
	}
}

typedef void (__cdecl* tCreateCharacterData)(BYTE* lpCharacter, int iValue2, int iValue3, int iValue4, float fValue5);
typedef void (__thiscall* tCharacterInitObject)(BYTE* lpObject);

static DWORD g_dwCreateCharacterNext = MAIN_CREATE_CHARACTER_NEXT;
static DWORD g_dwCreateCharacter = (DWORD)&CModelView::CreateCharacter;

// Local storage initialization for the four slots used by sub_10D680A0.
// The main CHARACTER constructor runs lazily on first acquisition.
CModelView::CModelView()
{
	memset(this->m_Slots, 0, sizeof(this->m_Slots));

	for (int i = 0; i < MAX_MODEL_PREVIEWS; i++)
	{
		this->m_Slots[i].iMonster = -1;
	}
}

// dump 10D68A20 (jmp at 0x113A256): with a slot pending the creation goes to CreateCharacter (same arguments and
// return address), else the replaced prologue push ebp / mov ebp, esp / sub esp, 0x18
static void __declspec(naked) CreateCharacterHook()
{
	__asm
	{
		CMP g_lpModelViewCharacter, 0;
		JNE SLOT;
		PUSH EBP;
		MOV EBP, ESP;
		SUB ESP, 0x18;
		JMP DWORD PTR DS:[g_dwCreateCharacterNext];
	SLOT:
		JMP DWORD PTR DS:[g_dwCreateCharacter];
	}
}

// dump 10D68A40
void CModelView::Init()
{
	SetOp(MAIN_CREATE_CHARACTER, ASM_JMP, (DWORD)&CreateCharacterHook);
}

// dump 10D68230: the pending slot takes the data of the main creation and the index of the character
BYTE* __cdecl CModelView::CreateCharacter(int iIndex, int iValue2, int iValue3, int iValue4, float fValue5)
{
	BYTE* lpCharacter = g_lpModelViewCharacter;

	g_lpModelViewCharacter = NULL;

	((tCreateCharacterData)MAIN_CREATE_CHARACTER_DATA)(lpCharacter, iValue2, iValue3, iValue4, fValue5);
	((tCharacterInitObject)MAIN_CHARACTER_INIT_OBJECT)(lpCharacter + 0x35B4);

	*(WORD*)(lpCharacter + 0x46) = (WORD)iIndex;
	*(WORD*)(lpCharacter + 0x35C2) = (WORD)iIndex;

	return lpCharacter;
}

// S22 IGC_dump.dll sub_10D680A0: first free slot, main constructor once.
int CModelView::Acquire()
{
	for (int i = 0; i < MAX_MODEL_PREVIEWS; i++)
	{
		MODEL_PREVIEW_SLOT* lpSlot = &this->m_Slots[i];

		if (lpSlot->bAllocated)
		{
			continue;
		}

		if (lpSlot->bInitialized == false)
		{
			((void(__thiscall*)(BYTE*))0x0106B1F4)(lpSlot->Character);
			lpSlot->bInitialized = true;
		}

		lpSlot->bAllocated = true;
		return i;
	}

	return -1;
}

// S22 IGC_dump.dll sub_10D68A60: readiness is the stored monster type.
bool CModelView::IsReady(int iSlot) const
{
	return static_cast<unsigned int>(iSlot) < MAX_MODEL_PREVIEWS && this->m_Slots[iSlot].iMonster >= 0;
}

// S22 IGC_dump.dll sub_10D68A90: original types0..988 or configured customs.
bool CModelView::IsMonsterType(int iMonster)
{
	return iMonster >= 0 && (iMonster <= 988 || gCustomMonster.GetInfo(iMonster) != NULL);
}

// S22 IGC_dump.dll sub_10D681F0: main releases CHARACTER and its OBJECT.
void CModelView::ClearCharacter(int iSlot)
{
	if (this->IsReady(iSlot))
	{
		MODEL_PREVIEW_SLOT* lpSlot = &this->m_Slots[iSlot];

		((void(__cdecl*)(BYTE*, BYTE*))0x0115C263)(lpSlot->Character, lpSlot->Character + 0x325C);
		lpSlot->iMonster = -1;
	}
}

// S22 IGC_dump.dll sub_10D68DA0: release character before returning the slot.
void CModelView::Release(int iSlot)
{
	if (static_cast<unsigned int>(iSlot) < MAX_MODEL_PREVIEWS)
	{
		this->ClearCharacter(iSlot);
		this->m_Slots[iSlot].bAllocated = false;
	}
}

// Local VM lifecycle integration of sub_10D68DA0. At DLL shutdown the main
// may already be gone; discard local ownership without entering its APIs.
void CModelView::Reset(bool bReleaseCharacters)
{
	for (int i = 0; i < MAX_MODEL_PREVIEWS; i++)
	{
		if (bReleaseCharacters)
		{
			this->Release(i);
		}
		else
		{
			this->m_Slots[i].iMonster = -1;
			this->m_Slots[i].bAllocated = false;
		}
	}
}

// S22 IGC_dump.dll sub_10D680F0: intercepted main construction into a slot.
// A constructor that returns another CHARACTER is cleaned without adopting it.
bool CModelView::SetMonster(int iSlot, int iMonster)
{
	if (static_cast<unsigned int>(iSlot) >= MAX_MODEL_PREVIEWS || this->m_Slots[iSlot].bAllocated == false)
	{
		return false;
	}

	this->ClearCharacter(iSlot);

	if (CModelView::IsMonsterType(iMonster) == false)
	{
		return false;
	}

	MODEL_PREVIEW_SLOT* lpSlot = &this->m_Slots[iSlot];
	BYTE* lpCharacter = lpSlot->Character;
	int iIndex = MODEL_PREVIEW_INDEX_BASE + iSlot;

	g_lpModelViewCharacter = lpCharacter;
	BYTE* lpCreated = ((BYTE*(__cdecl*)(int, int, int, int, float))0x0115F7EF)(iMonster, 1, 1, iIndex, 0.0f);
	bool bConstructed = g_lpModelViewCharacter == NULL;

	g_lpModelViewCharacter = NULL;

	if (lpCreated != lpCharacter)
	{
		if (lpCreated != NULL && *(short*)(lpCreated + 0x46) == iIndex)
		{
			((void(__cdecl*)(int))0x0115C0A9)(iIndex);
		}

		if (bConstructed)
		{
			((void(__cdecl*)(BYTE*, BYTE*))0x0115C263)(lpCharacter, lpCharacter + 0x325C);
		}

		return false;
	}

	((void(__cdecl*)(BYTE*, BYTE*, int))0x0115A716)(lpCharacter, lpCharacter + 0x325C, 0);

	if (*(int*)(lpCharacter + 0x32B8) == MODEL_PLAYER)
	{
		*(BYTE*)(lpCharacter + 0x3297) = 1;
	}

	*(BYTE*)(lpCharacter + 0x0F) = 1;
	*(short*)(lpCharacter + 0x48) = -1;
	lpSlot->iMonster = iMonster;
	lpSlot->bFit = false;
	return true;
}

// S22 IGC_dump.dll sub_10D68290: main perspective/view setup and rendering.
// Existing float buffers belong to main; no alternate math representation.
void CModelView::RenderModel(BYTE* lpCharacter, float fAngle, float fFrameAngle, float fAspect, float fFieldOfView, float fCenterHeight, bool bColor)
{
	BYTE* lpObject = lpCharacter + 0x325C;

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	((void(__cdecl*)(float, float, float, float))0x0165ADF9)(fFieldOfView, fAspect, 2000.0f, 20000.0f);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	((void(__cdecl*)(const void*))0x0165B650)((const void*)0x0C280070);
	glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
	glRotatef(-90.0f, 0.0f, 0.0f, 1.0f);
	glTranslatef(-10000.0f, 0.0f, -fCenterHeight);
	glRotatef(fFrameAngle, 0.0f, 0.0f, 1.0f);
	glTranslatef(-*(float*)(lpObject + 0x158), -*(float*)(lpObject + 0x15C), -*(float*)(lpObject + 0x160));
	*(float*)(lpObject + 0x164) = 0.0f;
	*(float*)(lpObject + 0x168) = 0.0f;
	*(float*)(lpObject + 0x16C) = fAngle;
	*(float*)(lpObject + 0xEC) = 1.0f;
	*(float*)(lpObject + 0xF0) = 1.0f;
	*(float*)(lpObject + 0xF4) = 1.0f;

	glDisable(GL_ALPHA_TEST);
	glEnable(GL_TEXTURE_2D);
	((void(__cdecl*)())0x0165B7C6)();
	((void(__cdecl*)())0x0165B80C)();
	((void(__cdecl*)())0x0165B852)();
	*(WORD*)MAIN_CULL_FACE_ENABLE = 0x0101;	// dump 1262D008: cull face and depth mask
	*(WORD*)MAIN_TEXTURE_ENABLE = 0x0101;	// dump 1262D016: texture and depth test
	glDepthFunc(GL_LEQUAL);
	glAlphaFunc(GL_GREATER, 0.25f);
	glDisable(GL_FOG);
	glClearDepth(1.0);
	glClear(GL_DEPTH_BUFFER_BIT);
	glColorMask(bColor, bColor, bColor, bColor);
	((void(__cdecl*)(BYTE*, BYTE*, int))0x01141C87)(lpCharacter, lpObject, 0);
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
}

// S22 IGC_dump.dll sub_10D689D0: angular extent of a size at distance10000.
float CModelView::FieldOfView(float fSize)
{
	float fRadians = static_cast<float>(atan(static_cast<double>(fSize * 0.5f / 10000.0f)));

	return fRadians * 2.0f * 180.0f / 3.1415927410125732f;
}

// S22 IGC_dump.dll sub_10D688F0: fallback using the main OBJECT's bounds.
void CModelView::FitBounds(BYTE* lpObject, float fAspect, float* lpFieldOfView, float* lpCenterHeight)
{
	float fHeight = *(float*)(lpObject + 0x348);
	float fX = *(float*)(lpObject + 0x328);
	float fY = *(float*)(lpObject + 0x338);

	if (fHeight > 10.0f && fHeight < 5000.0f && fX >= 0.0f && fY >= 0.0f)
	{
		*lpCenterHeight = *(float*)(lpObject + 0x324) - *(float*)(lpObject + 0x160) + fHeight * 0.5f;
		float fRadius = static_cast<float>(sqrt(static_cast<double>(fX * fX + fY * fY)));

		float fWidth = fRadius / fAspect;
		float fSize = (fHeight > fWidth) ? fHeight : fWidth;

		*lpFieldOfView = CModelView::FieldOfView(fSize * 1.12f);
	}
}

// S22 IGC_dump.dll sub_10D68AC0 and10D68020: read depth, trim0.5% at
// either end of each occupied-pixel histogram, reverse GL rows to screen Y.
bool CModelView::ReadBounds(int iX, int iY, int iWidth, int iHeight, MODEL_PREVIEW_BOUNDS* lpBounds)
{
	if (iWidth <= 0 || iHeight <= 0 || static_cast<size_t>(iWidth) > std::vector<float>().max_size() / static_cast<size_t>(iHeight))
	{
		return false;
	}

	__int64 iBottom = (__int64)*(int*)MAIN_WINDOW_HEIGHT - iY - iHeight;

	if (iBottom < INT_MIN || iBottom > INT_MAX)
	{
		return false;
	}

	std::vector<float> Depth(static_cast<size_t>(iWidth) * iHeight, 2.0f);

	for (int i = 0; i < 16 && glGetError() != GL_NO_ERROR; i++)
	{
	}

	glReadPixels(iX, (int)iBottom, iWidth, iHeight, GL_DEPTH_COMPONENT, GL_FLOAT, Depth.data());

	if (glGetError() != GL_NO_ERROR || Depth[0] > 1.0f)
	{
		return false;
	}

	std::vector<unsigned int> Rows(iHeight, 0);
	std::vector<unsigned int> Columns(iWidth, 0);
	unsigned int iCount = 0;

	for (int y = 0; y < iHeight; y++)
	{
		for (int x = 0; x < iWidth; x++)
		{
			if (Depth[static_cast<size_t>(y) * iWidth + x] < 1.0f)
			{
				Rows[iHeight - y - 1]++;
				Columns[x]++;
				iCount++;
			}
		}
	}

	if (iCount == 0 || iCount == Depth.size())
	{
		return false;
	}

	unsigned int iThreshold = iCount / 200;
	std::vector<unsigned int>* Lists[] = { &Rows, &Columns };
	int* Starts[] = { &lpBounds->iTop, &lpBounds->iLeft };
	int* Ends[] = { &lpBounds->iBottom, &lpBounds->iRight };

	for (int i = 0; i < 2; i++)
	{
		std::vector<unsigned int>* lpList = Lists[i];
		int iFirst = 0;
		int iLast = static_cast<int>(lpList->size()) - 1;
		unsigned int iSum = 0;

		while (iFirst < iLast)
		{
			iSum += (*lpList)[iFirst];

			if (iSum > iThreshold)
			{
				break;
			}

			iFirst++;
		}

		iSum = 0;

		while (iLast > iFirst)
		{
			iSum += (*lpList)[iLast];

			if (iSum > iThreshold)
			{
				break;
			}

			iLast--;
		}

		*Starts[i] = iFirst;
		*Ends[i] = iLast;
	}

	return true;
}

// S22 IGC_dump.dll sub_10D684D0: four45-degree sample views, at most five
// framing passes; sub_10D688F0 supplies the original bounds-only fallback.
// Native arguments slot and CHARACTER are the same pointer at10D68FF5..FF6.
void CModelView::FitModel(MODEL_PREVIEW_SLOT* lpSlot, int iX, int iY, int iWidth, int iHeight, float fAngle)
{
	lpSlot->bFit = true;
	lpSlot->fFieldOfView = 1.0f;
	lpSlot->fCenterHeight = 75.0f;
	float fAspect = static_cast<float>(iWidth) / static_cast<float>(iHeight);
	float fProbeAngle = 6.0f;
	float fProbeCenter = 75.0f;
	float fHorizontalExtent = 0.0f;
	bool bFinished = false;

	for (int iPass = 0; iPass < 5 && bFinished == false; iPass++)
	{
		float fRadians = fProbeAngle * 0.5f * 3.1415927410125732f / 180.0f;
		float fExtent = static_cast<float>(tan(static_cast<double>(fRadians))) * 10000.0f;
		float fTop = -FLT_MAX;
		float fBottom = FLT_MAX;
		float fHorizontal = 0.0f;
		bool bFound = false;
		bool bVerticalEdge = false;
		bool bHorizontalEdge = false;

		for (int i = 0; i < 4; i++)
		{
			this->RenderModel(lpSlot->Character, fAngle, static_cast<float>(i) * 45.0f, fAspect, fProbeAngle, fProbeCenter, false);
			MODEL_PREVIEW_BOUNDS Bounds{};

			if (CModelView::ReadBounds(iX, iY, iWidth, iHeight, &Bounds) == false)
			{
				continue;
			}

			bFound = true;
			bVerticalEdge = bVerticalEdge || Bounds.iTop == 0 || Bounds.iBottom == iHeight - 1;
			bHorizontalEdge = bHorizontalEdge || Bounds.iLeft == 0 || Bounds.iRight == iWidth - 1;
			float fHalfHeight = static_cast<float>(iHeight) * 0.5f;
			float fHalfWidth = static_cast<float>(iWidth) * 0.5f;
			float fViewTop = (fHalfHeight - static_cast<float>(Bounds.iTop)) / fHalfHeight * fExtent + fProbeCenter;
			float fViewBottom = (fHalfHeight - static_cast<float>(Bounds.iBottom + 1)) / fHalfHeight * fExtent + fProbeCenter;
			float fLeft = fabs(static_cast<float>(Bounds.iLeft) - fHalfWidth) / fHalfWidth * fExtent * fAspect;
			float fRight = fabs(static_cast<float>(Bounds.iRight + 1) - fHalfWidth) / fHalfWidth * fExtent * fAspect;

			fTop = (std::max)(fTop, fViewTop);
			fBottom = (std::min)(fBottom, fViewBottom);
			fHorizontal = (std::max)(fHorizontal, (std::max)(fLeft, fRight));
		}

		if (bFound == false)
		{
			if (iPass == 0)
			{
				CModelView::FitBounds(lpSlot->Character + 0x325C, fAspect, &lpSlot->fFieldOfView, &lpSlot->fCenterHeight);
			}

			return;
		}

		if (bHorizontalEdge == false)
		{
			fHorizontalExtent = (std::max)(fHorizontalExtent, fHorizontal);
		}
		else
		{
			fHorizontal = (std::max)(fHorizontal, fHorizontalExtent);
		}

		float fHeight = (std::max)(fTop - fBottom, fHorizontal * 2.0f / fAspect / 1.4f);

		lpSlot->fCenterHeight = (fTop + fBottom) * 0.5f;
		lpSlot->fFieldOfView = CModelView::FieldOfView(fHeight * 1.12f);

		if (bVerticalEdge == false && (bHorizontalEdge == false || fHorizontalExtent != 0.0f))
		{
			if (fProbeAngle > lpSlot->fFieldOfView * 1.6f)
			{
				fProbeAngle = lpSlot->fFieldOfView * 1.3f;
			}
			else
			{
				bFinished = true;
			}
		}
		else
		{
			fProbeAngle *= 2.0f;
		}

		fProbeCenter = lpSlot->fCenterHeight;
	}
}

// S22 IGC_dump.dll sub_10D68DD0: animate with world0, save the exact main
// state byte ranges, fit from depth once, render, then restore GL/main state.
// These are opaque main buffers, not a second SDK matrix or OBJECT layout.
void CModelView::Render(int iSlot, float fX, float fY, float fWidth, float fHeight, float fAngle, float fZoom)
{
	if (this->IsReady(iSlot) == false)
	{
		return;
	}

	MODEL_PREVIEW_SLOT* lpSlot = &this->m_Slots[iSlot];
	BYTE* lpCharacter = lpSlot->Character;
	BYTE* lpObject = lpCharacter + 0x325C;

	if (*lpObject == 0)
	{
		return;
	}

	float fScreenX = CUIRender::ToScreenX(fX);
	float fScreenY = CUIRender::ToScreenY(fY);
	float fScreenWidth = CUIRender::ToScreenX(fWidth);
	float fScreenHeight = CUIRender::ToScreenY(fHeight);

	if (CUIRender::CanTruncateToInt(fScreenX) == false || CUIRender::CanTruncateToInt(fScreenY) == false ||
		CUIRender::CanTruncateToInt(fScreenWidth) == false || CUIRender::CanTruncateToInt(fScreenHeight) == false)
	{
		return;
	}

	int iX = static_cast<int>(fScreenX);
	int iY = static_cast<int>(fScreenY);
	int iWidth = static_cast<int>(fScreenWidth);
	int iHeight = static_cast<int>(fScreenHeight);

	if (iWidth <= 0 || iHeight <= 0 || static_cast<size_t>(iWidth) > std::vector<float>().max_size() / static_cast<size_t>(iHeight))
	{
		return;
	}

	__int64 iBottom = (__int64)*(int*)MAIN_WINDOW_HEIGHT - iY - iHeight;

	if (iBottom < INT_MIN || iBottom > INT_MAX)
	{
		return;
	}

	int iWorld = *(int*)MAIN_MAP_NUMBER;

	*(int*)MAIN_MAP_NUMBER = 0;
	((void(__cdecl*)(BYTE*, BYTE*))0x0118A926)(lpCharacter, lpObject);
	((void(__cdecl*)(BYTE*, BYTE*))0x01195037)(lpCharacter, lpObject);
	*(int*)MAIN_MAP_NUMBER = iWorld;

	BYTE MainState[MAIN_STATE_BYTES];

	CopyMainState(MainState, false);
	// dump 1262DB73: without this the main turns the fog of the map on again for each mesh (0165B968), and at the distance of the
	// preview the fog covers the whole model with one color
	*(BYTE*)MAIN_FOG_ENABLE = 0;
	glPushAttrib(GL_ALL_ATTRIB_BITS);
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	((void(__cdecl*)(int, int, int, int))0x0165AF47)(iX, iY, iWidth, iHeight);
	glEnable(GL_SCISSOR_TEST);
	glScissor(iX, (int)iBottom, iWidth, iHeight);

	if (lpSlot->bFit == false)
	{
		this->FitModel(lpSlot, iX, iY, iWidth, iHeight, fAngle);
	}

	this->RenderModel(lpCharacter, fAngle, 0.0f, static_cast<float>(iWidth) / static_cast<float>(iHeight), lpSlot->fFieldOfView / (std::max)(0.05f, fZoom), lpSlot->fCenterHeight, true);
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glPopAttrib();
	CopyMainState(MainState, true);
	CMapFog::SyncBlendState();	// dump 1262DD47 -> 125F47B0
}
