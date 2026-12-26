#ifndef MAINGFX_H
#define MAINGFX_H

// Shared main GFx entry points. The main constructs and destroys its own
// values; no replacement SDK Value class or fabricated object layout is used.
#define MAIN_GFX_FRAMEWORK		0x020D23B8	// CGFxFramework of the main.
#define MAIN_GFX_VALUE_CTOR		0x007F6C2F	// thiscall(value).
#define MAIN_GFX_VALUE_DTOR		0x007F6C5D	// thiscall(value).
#define MAIN_GFX_GAME_INVOKE		0x0083D217	// thiscall(framework,name,result,args,count).

#define MAIN_GFX_FRAME_RELEASE	0x0069B3C4	// thiscall(frame pointer): gives back the reference at +4 (0x0069B5C0).

// The frame getters of CGFxFramework (0x00698C8E, 0x00698D18, ...) fill a counted pointer of 8 bytes: the frame and its
// reference. A 4 byte local lets them write over the saved ebp of the caller, and without the release the count only grows.
class CMainGFxFrame
{
public:
	CMainGFxFrame(DWORD dwGetter)
	{
		this->m_lpFrame = NULL;
		this->m_lpReference = NULL;

		((void*(__thiscall*)(void*, void*))dwGetter)((void*)MAIN_GFX_FRAMEWORK, this);
	}

	~CMainGFxFrame()
	{
		((void(__thiscall*)(void*))MAIN_GFX_FRAME_RELEASE)(this);
	}

	BYTE* Get() const { return this->m_lpFrame; }

private:
	CMainGFxFrame(const CMainGFxFrame&);
	CMainGFxFrame& operator=(const CMainGFxFrame&);

	BYTE* m_lpFrame;		// +0x00
	void* m_lpReference;	// +0x04
};

static_assert(sizeof(CMainGFxFrame) == 8, "CMainGFxFrame must be 8 bytes");

// Discriminants proved by IGC_dump.dll10D595A0 and10D607D0, with their
// conversion purpose. Only the tags used by the Lua bridge are declared.
enum eGFxLuaValueType
{
	GFX_VALUE_NULL = 1,
	GFX_VALUE_BOOLEAN = 2,
	GFX_VALUE_NUMBER = 3,
	GFX_VALUE_STRING = 4,
	GFX_VALUE_WSTRING = 5,
	GFX_VALUE_TYPE_MASK = 0x0F,
	GFX_VALUE_MANAGED = 0x40,
	MAX_GFX_LUA_ARGUMENTS = 8,
};

#endif
