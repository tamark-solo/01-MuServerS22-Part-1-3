//////////////////////////////////////////////////////////////////////
// MapFog.h
// S22 fog of each map, dump IGC.dll 22.1.1.0 T4: object 10F95F28 (no RTTI, constructor 10D2EFE0 in the static init);
// the name of the class is local.
//
// Loaded/active tables each contain200 entries; scripts override the cached
// current entry. Main fog density and mode keep their real float/GLenum types.
// Init patches the native fog setup; blend hooks adapt fog color to the main's
// current blend factors. This SDK class groups the native free/owned helpers.
#ifndef MAPFOG_H
#define MAPFOG_H

namespace pugi
{
	class xml_node;
}

#define MAPFOG_MAX_MAP				200			// dump 10D2F2A1: map index <= 0xC7

#define MAIN_FOG_ENABLE				0x0C280045	// BYTE: fog of the main on / off
#define MAIN_FOG_DENSITY				0x0209A608	// float density, main sub_16291E7/16298D9 glFogf(GL_FOG_DENSITY).
#define MAIN_FOG_COLOR				0x0209A60C	// float[4]: fog color of the main (RGBA)
#define MAIN_GL_FOGF				0x01D525D8	// void (__stdcall*)(GLenum, GLfloat): glFogf of the main

// dump 10D2F240 / 10D2F0A0: entry of the table (0x1C bytes)
struct MAP_FOG_INFO
{
	BYTE bEnable;		// +0x00 fog on
	float fColor[3];	// +0x04 RGB
	float fStart;		// +0x10 GL_FOG_START
	float fEnd;			// +0x14 GL_FOG_END, also the culling distance (+0x2BE4)
	float fDensity;			// +0x18 GL_FOG_DENSITY
};

class CMapFog
{
public:
	CMapFog();	// dump 10D2EFE0

	void Init();	// sub_10D2F370
	void Load(pugi::xml_node Fog);	// sub_10D2F4A0
	void SetEnable(bool bEnable);	// sub_10D2F020
	void InstallBlendHooks();	// sub_10D2F830
	void OverrideInfo(const MAP_FOG_INFO* lpInfo);	// sub_10D2F7C0, current-map Lua override.
	void Update();				// dump 10D2F0A0
	static void SyncBlendState();	// dump 125F47B0 (S22 Part 1-3), after a glPopAttrib of the DLL
	MAP_FOG_INFO* GetInfo();	// dump 10D2F240
	float GetCullDistance()
	{
		return this->m_fCullDistance;
	}	// 10F98B0C, read by CCameraNew 10D17FC0 / 10D195E0

private:
	static void ApplyBlendColor();
	static void APIENTRY BlendFunc(GLenum Source, GLenum Destination);
	static void APIENTRY Enable(GLenum Capability);
	static void APIENTRY Disable(GLenum Capability);
	static void PatchAppliedColor(DWORD dwAddress, const float* lpColor);
	static void (APIENTRY* m_lpBlendFunc)(GLenum, GLenum);
	static void (APIENTRY* m_lpEnable)(GLenum);
	static void (APIENTRY* m_lpDisable)(GLenum);
	static bool m_bBlendEnabled;
	static GLenum m_SourceBlend;
	static GLenum m_DestinationBlend;

	MAP_FOG_INFO m_MapInfo[MAPFOG_MAX_MAP];		// +0x0000 active table, selected by SetEnable
	MAP_FOG_INFO m_LoadedInfo[MAPFOG_MAX_MAP];	// +0x15E0 loaded XML table, copied by SetEnable.
	MAP_FOG_INFO m_Current;						// +0x2BC0 entry of the current map (cleared outside the game scene)
	int m_iMap;									// +0x2BDC (-1) map of m_Current
	int m_iFogMode;								// +0x2BE0 (GL_LINEAR/GL_EXP/GL_EXP2), patched into main by Init
	float m_fCullDistance;						// +0x2BE4 fEnd with CConfig +0x6B and Culling, else 0

	static bool m_bLastValid;					// 10F98B4C
	static bool m_bLastFog;						// 10F98B4D
	static MAP_FOG_INFO m_Last;					// 10F98B30 last applied entry
	static float m_fAppliedColor[3];			// 10F98B10 color applied (0 when off), read by the GL hooks of the VM
	static float m_fFogColor[4];				// 10EDF8AC color given to the main (alpha 1)
	static int m_iBlendState;					// 10EDF8C0 state of 10D2F730, reset to -1 when the fog is applied
};

extern CMapFog gMapFog;	// dump 10F95F28
#endif
