//////////////////////////////////////////////////////////////////////
// MapFog.cpp
#include "stdafx.h"
#include "MapFog.h"
#include "HookManager.h"
#include "..\Library\Pugixml\src\pugixml.hpp"
#include "Config.h"
#include "MapAttrExt.h"
#include "CharacterInfo.h"

CMapFog gMapFog;

bool CMapFog::m_bLastValid = false;
bool CMapFog::m_bLastFog = false;
MAP_FOG_INFO CMapFog::m_Last = {};
float CMapFog::m_fAppliedColor[3] = { 0.0f, 0.0f, 0.0f };
float CMapFog::m_fFogColor[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
int CMapFog::m_iBlendState = -1;
void (APIENTRY* CMapFog::m_lpBlendFunc)(GLenum, GLenum) = NULL;
void (APIENTRY* CMapFog::m_lpEnable)(GLenum) = NULL;
void (APIENTRY* CMapFog::m_lpDisable)(GLenum) = NULL;
bool CMapFog::m_bBlendEnabled = false;
GLenum CMapFog::m_SourceBlend = GL_ONE;
GLenum CMapFog::m_DestinationBlend = GL_ZERO;

// dump 10D2EFE0
CMapFog::CMapFog()
{
	memset(this, 0, sizeof(*this));

	this->m_iMap = -1;
	this->m_iFogMode = GL_LINEAR;
	this->m_fCullDistance = 0.0f;
}

// dump 10D2F240: outside the game scene the cleared entry; in it the entry of the current map (once per map change)
MAP_FOG_INFO* CMapFog::GetInfo()
{
	if (*(int*)(MAIN_SCENE) != 6)
	{
		this->m_iMap = -1;

		memset(&this->m_Current, 0, sizeof(this->m_Current));

		return &this->m_Current;
	}

	int iMap = *(int*)(MAIN_MAP_NUMBER);

	if (iMap != this->m_iMap)
	{
		this->m_iMap = iMap;

		memset(&this->m_Current, 0, sizeof(this->m_Current));

		if ((unsigned int)iMap < MAPFOG_MAX_MAP)
		{
			memcpy(&this->m_Current, &this->m_MapInfo[iMap], sizeof(MAP_FOG_INFO));
		}
	}

	return &this->m_Current;
}

// dump 10D2F0A0: applies the entry to the fog of the main when it or the option changes
void CMapFog::Update()
{
	MAP_FOG_INFO* lpInfo = this->GetInfo();

	this->m_fCullDistance = (g_Config.GetOption6B() != false && g_Config.GetCulling() != false && lpInfo->fEnd > 0.0f) ? lpInfo->fEnd : 0.0f;

	bool bFog = g_Config.GetOption6B() != false && g_Config.GetFog() != false;

	if (m_bLastValid != false && bFog == m_bLastFog && memcmp(&m_Last, lpInfo, sizeof(MAP_FOG_INFO)) == 0)
	{
		return;
	}

	m_bLastFog = bFog;
	m_bLastValid = true;

	memcpy(&m_Last, lpInfo, sizeof(MAP_FOG_INFO));

	if (lpInfo->bEnable == 0 || bFog == false)
	{
		*(BYTE*)(MAIN_FOG_ENABLE) = 0;

		m_fAppliedColor[0] = 0.0f;
		m_fAppliedColor[1] = 0.0f;
		m_fAppliedColor[2] = 0.0f;
		return;
	}

	*(BYTE*)(MAIN_FOG_ENABLE) = 1;

	m_fFogColor[0] = lpInfo->fColor[0];
	m_fFogColor[1] = lpInfo->fColor[1];
	m_fFogColor[2] = lpInfo->fColor[2];

	m_iBlendState = -1;

	memcpy((void*)MAIN_FOG_COLOR, m_fFogColor, sizeof(m_fFogColor));

	*(float*)(MAIN_FOG_DENSITY) = lpInfo->fDensity;

	void(__stdcall* lpFogf)(GLenum, GLfloat) = *(void(__stdcall**)(GLenum, GLfloat))(MAIN_GL_FOGF);

	lpFogf(GL_FOG_START, lpInfo->fStart);
	lpFogf = *(void(__stdcall**)(GLenum, GLfloat))(MAIN_GL_FOGF);
	lpFogf(GL_FOG_END, lpInfo->fEnd);

	m_fAppliedColor[0] = lpInfo->fColor[0];
	m_fAppliedColor[1] = lpInfo->fColor[1];
	m_fAppliedColor[2] = lpInfo->fColor[2];
}

// S22 IGC_dump.dll sub_10D2F7C0: bind a Lua fog override to the current
// map. The next GetInfo does not replace it until the actual map changes.
void CMapFog::OverrideInfo(const MAP_FOG_INFO* lpInfo)
{
	this->m_iMap = *(int*)MAIN_MAP_NUMBER;
	this->m_Current = *lpInfo;
}

// S22 IGC_dump.dll sub_10D2F4A0: Fog XML mode and200 loaded entries.
// strtoul uses base0, so hexadecimal colors keep their0x prefix. Near/Far
// are world units and Density is the original float GL_FOG_DENSITY value.
void CMapFog::Load(pugi::xml_node Fog)
{
	const char* lpszMode = Fog.attribute("Mode").as_string("Linear");

	if (_stricmp(lpszMode, "Exp") == 0)
	{
		this->m_iFogMode = GL_EXP;
	}
	else if (_stricmp(lpszMode, "Exp2") == 0)
	{
		this->m_iFogMode = GL_EXP2;
	}

	for (pugi::xml_node Map = Fog.child("Map"); Map; Map = Map.next_sibling("Map"))
	{
		unsigned int iMap = Map.attribute("Number").as_int(-1);

		if (iMap >= MAPFOG_MAX_MAP)
		{
			continue;
		}

		DWORD dwColor = strtoul(Map.attribute("Color").as_string("0"), NULL, 0);
		MAP_FOG_INFO* lpInfo = &this->m_LoadedInfo[iMap];

		lpInfo->bEnable = Map.attribute("Enable").as_bool(true);
		lpInfo->fColor[0] = static_cast<float>((dwColor >> 16) & 0xFF) / 255.0f;
		lpInfo->fColor[1] = static_cast<float>((dwColor >> 8) & 0xFF) / 255.0f;
		lpInfo->fColor[2] = static_cast<float>(dwColor & 0xFF) / 255.0f;
		lpInfo->fStart = Map.attribute("Near").as_float(0.0f);
		lpInfo->fEnd = Map.attribute("Far").as_float(0.0f);
		lpInfo->fDensity = Map.attribute("Density").as_float(0.0f);
	}
}

// S22 IGC_dump.dll sub_10D2F020: copy the loaded table, or clear all
// active entries, then invalidate the per-map cache for the next Update.
void CMapFog::SetEnable(bool bEnable)
{
	if (bEnable != false)
	{
		memcpy(this->m_MapInfo, this->m_LoadedInfo, sizeof(this->m_MapInfo));
	}
	else
	{
		memset(this->m_MapInfo, 0, sizeof(this->m_MapInfo));
	}

	this->m_iMap = -1;
}

// S22 IGC_dump.dll sub_10D2F6E0: replace the original main color load by
// MOV EAX,[appliedComponent] / MOV [ESP],EAX; keep all following instructions.
void CMapFog::PatchAppliedColor(DWORD dwAddress, const float* lpColor)
{
	SetByte(dwAddress, 0xA1);
	ChangeAddress(dwAddress + 1, reinterpret_cast<DWORD>(lpColor));
	SetByte(dwAddress + 5, 0x89);
	SetByte(dwAddress + 6, 0x04);
	SetByte(dwAddress + 7, 0x24);
}

// S22 IGC_dump.dll sub_10D2F370: suppress five original fog writes, use
// the loaded mode at both main setup sites, preserve main glEnable routing,
// and supply the three applied fog components to its sky clear-color pass.
void CMapFog::Init()
{
	MemSet(0x0166309F, ASM_NOP, 7);
	MemSet(0x01668FE1, ASM_NOP, 7);
	MemSet(0x01669830, ASM_NOP, 7);
	MemSet(0x0166ABCE, ASM_NOP, 7);
	MemSet(0x0166CE4E, ASM_NOP, 7);
	ChangeAddress(0x0165C18D, this->m_iFogMode);
	ChangeAddress(0x0165C5F7, this->m_iFogMode);
	ChangeAddress(0x0165BBBF, 0x01D526CC);

	CMapFog::PatchAppliedColor(0x01663A44, &CMapFog::m_fAppliedColor[0]);
	CMapFog::PatchAppliedColor(0x01663A3B, &CMapFog::m_fAppliedColor[1]);
	CMapFog::PatchAppliedColor(0x01663A32, &CMapFog::m_fAppliedColor[2]);
}

// S22 IGC_dump.dll sub_10D2F830/10D2F800: each main IAT slot is changed
// only when it is not already our hook. Retain the previous function so an
// existing hook's behavior remains in the chain; never call this slot again
// from our wrapper, which would recurse.
void CMapFog::InstallBlendHooks()
{
	DWORD dwHook = reinterpret_cast<DWORD>(&CMapFog::BlendFunc);

	if (*(DWORD*)0x01D52694 != dwHook)
	{
		CMapFog::m_lpBlendFunc = *(void(APIENTRY**)(GLenum, GLenum))0x01D52694;
		SetMemory(0x01D52694, &dwHook, sizeof(dwHook));
	}

	dwHook = reinterpret_cast<DWORD>(&CMapFog::Enable);

	if (*(DWORD*)0x01D526CC != dwHook)
	{
		CMapFog::m_lpEnable = *(void(APIENTRY**)(GLenum))0x01D526CC;
		SetMemory(0x01D526CC, &dwHook, sizeof(dwHook));
	}

	dwHook = reinterpret_cast<DWORD>(&CMapFog::Disable);

	if (*(DWORD*)0x01D526D0 != dwHook)
	{
		CMapFog::m_lpDisable = *(void(APIENTRY**)(GLenum))0x01D526D0;
		SetMemory(0x01D526D0, &dwHook, sizeof(dwHook));
	}
}

// S22 IGC_dump.dll sub_10D2F2E0: preserve the main call before updating
// its source/destination blend factors and dependent fog color.
void APIENTRY CMapFog::BlendFunc(GLenum Source, GLenum Destination)
{
	CMapFog::m_lpBlendFunc(Source, Destination);
	CMapFog::m_SourceBlend = Source;
	CMapFog::m_DestinationBlend = Destination;
	CMapFog::ApplyBlendColor();
}

// S22 IGC_dump.dll sub_10D2F340: only GL_BLEND changes the tracked state.
void APIENTRY CMapFog::Enable(GLenum Capability)
{
	CMapFog::m_lpEnable(Capability);

	if (Capability == GL_BLEND)
	{
		CMapFog::m_bBlendEnabled = true;
		CMapFog::ApplyBlendColor();
	}
}

// S22 IGC_dump.dll sub_10D2F310: preserve all capabilities, update only
// GL_BLEND, and restore the normal fog color when blending is disabled.
void APIENTRY CMapFog::Disable(GLenum Capability)
{
	CMapFog::m_lpDisable(Capability);

	if (Capability == GL_BLEND)
	{
		CMapFog::m_bBlendEnabled = false;
		CMapFog::ApplyBlendColor();
	}
}

// dump 125F47B0 (S22 Part 1-3): glPopAttrib changes the blend state behind the hooks, so read it back and apply the fog color again
void CMapFog::SyncBlendState()
{
	GLint iSource = GL_ONE;
	GLint iDestination = GL_ZERO;

	glGetIntegerv(GL_BLEND_SRC, &iSource);
	glGetIntegerv(GL_BLEND_DST, &iDestination);

	CMapFog::m_SourceBlend = iSource;
	CMapFog::m_DestinationBlend = iDestination;
	CMapFog::m_bBlendEnabled = glIsEnabled(GL_BLEND) == GL_TRUE;
	CMapFog::m_iBlendState = -1;
	CMapFog::ApplyBlendColor();
}

// S22 IGC_dump.dll sub_10D2F730: additive/inverse-color blends use black
// fog; source-color or DST_COLOR/ZERO blends use white; other modes use the
// current configured RGBA. Skip identical states, preserving native order.
void CMapFog::ApplyBlendColor()
{
	int iState = 0;

	if (CMapFog::m_bBlendEnabled != false)
	{
		if (CMapFog::m_DestinationBlend == GL_ONE || CMapFog::m_DestinationBlend == GL_ONE_MINUS_SRC_COLOR)
		{
			iState = 1;
		}
		else if (CMapFog::m_DestinationBlend == GL_SRC_COLOR || (CMapFog::m_SourceBlend == GL_DST_COLOR && CMapFog::m_DestinationBlend == GL_ZERO))
		{
			iState = 2;
		}
	}

	if (iState == CMapFog::m_iBlendState)
	{
		return;
	}

	CMapFog::m_iBlendState = iState;

	const float Black[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
	const float White[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float* lpColor = (iState == 1) ? Black : ((iState == 2) ? White : CMapFog::m_fFogColor);

	memcpy(reinterpret_cast<void*>(MAIN_FOG_COLOR), lpColor, sizeof(float) * 4);
	(*(void(APIENTRY**)(GLenum, const GLfloat*))0x01D525D4)(GL_FOG_COLOR, reinterpret_cast<const GLfloat*>(MAIN_FOG_COLOR));
}
