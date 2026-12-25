//////////////////////////////////////////////////////////////////////
// FlagSystem.h
// S22 flag items (class / nation flags carried by the players), dump IGC.dll 22.1.1.0 T4: RTTI CFlagSystem (vftable
// 10E8618C), object 10F98C08 (8 bytes).
//
// Init (10D345B0) hooks the main:
// - call 0x16054DC (10D34420): models / textures 0x4C99 panda_pink, 0x4C9A flag_class_inven, 0x4C9B flag_nation_inven.
// - jmp 0x149B580 (10D34550): item models with the attribute 0x52 / 0x53 use 0x4C9A / 0x4C9B (10D33FA0).
// - call 0x115B3A6 / 0x115B3AF (10D341E0 / 10D34510): the flag effect of a viewport player (CViewportExt entry,
//   model flag + 0xAED) is created in the main scene and rendered; jmp 0x72CCCD (10D34280) frees it.
// - call 0x800A09 / 0x81E94A (10D340F0): flag item raised (durability 0xFE, or +0x70 == 1 for the checks 5 / 0x14).
// - jmp 0x803D94 / 0x8218B7 / 0x821BFB / 0xFEF791 / 0xFD5D29 (10D34320 / 10D34180 / 10D344C0 / 10D34030 / 10D33FF0):
//   the main item checks of the flag items (check 0x16 of 0x69C323): use toggles 0xFE / 0xFF, the hero flag of
//   CViewportExt follows the durability.
// - jmp 0x8DA60C (10D342F0): Lua callback of the main -> OnLuaCall (10D346C0): "requestFlagTradeWindow" sends
//   C1 BD:00 {2} and opens the window when no other window is open.
//
// C3 FA:AA (10D7C810, VM, emulated with _port\tools\emu\t_fa_aa.py) gives FlagItemOption.xml Enable of the server to
// SetTradeEnable (10D34790): +0x04 and the flag trade button of the main Lua UI (10D347A0).
#ifndef FLAGSYSTEM_H
#define FLAGSYSTEM_H

#define FLAG_MODEL_PANDA			0x05BA		// dump 125F9455 (Part 1-1 0x4C99)
#define FLAG_MODEL_CLASS			0x4C97		// dump 125F8FDD (Part 1-1 0x4C9A): item attribute 0x52
#define FLAG_MODEL_NATION			0x4C98		// dump 125F8FF3 (Part 1-1 0x4C9B): item attribute 0x53
#define FLAG_ITEM_MODEL				0x0AED		// dump 125F9253: model = item + 0xAED (Part 1-1 0xAE9)
#define FLAG_DURABILITY_RAISED		0xFE		// dump 10D34081
#define FLAG_DURABILITY_LOWERED		0xFF

#define MAIN_HERO					0x0A857CD4	// CHARACTER* of the hero
#define MAIN_SCENE_FLAG				0x020CD6C8	// int SceneFlag (6 = main scene)
#define MAIN_ITEM_HAS_CHECK			0x0069C4F4	// bool __thiscall (item, check)
#define MAIN_ITEM_HAS_CHECK3		0x006C5914	// bool __thiscall (item, check)
#define MAIN_ITEM_ATTRIBUTE			0x00A43509	// returns the item attribute object (no arguments; the dump pushes item / attribute before it)
#define MAIN_ITEM_ATTRIBUTE_IS		0x00A44965	// bool __thiscall (object, item, attribute), removes the two arguments
#define MAIN_LOAD_ITEM_MODEL		0x016303F8	// (model, dir, file, -1) cdecl
#define MAIN_LOAD_ITEM_TEXTURE		0x0162FC32	// (model, dir, 0x2901, 0x2600) cdecl
#define MAIN_FLAG_EFFECT_CREATE		0x0072D854	// thiscall (object, model, 2, 0 x 7), returns the object
#define MAIN_FLAG_EFFECT_RENDER		0x0072DAE7	// thiscall (effect, character)

class CFlagSystem
{
public:
	CFlagSystem();			// dump 10D33F90
	virtual ~CFlagSystem();	// dump 10D33F60

	void Init();			// dump 10D345B0
	void SetTradeEnable(bool bEnable);	// dump 10D34790
	void UpdateTradeButton();			// dump 10D347A0

	static void __stdcall OnLuaCall(const char* lpszName);	// dump 10D346C0 (thiscall in the dump, this not used)
	static int GetFlagModel(int iItem);					// dump 10D33FA0
	static bool __stdcall IsFlagRaised(BYTE* lpItem);	// dump 10D340F0
	static void __cdecl CreateFlagEffect(BYTE* lpCharacter);	// dump 10D341E0
	static void __cdecl RenderFlagEffect(BYTE* lpCharacter);	// dump 10D34510
	static void __cdecl LoadModels();					// dump 10D34420
	static BYTE* __cdecl ReleaseFlagEffect(WORD wIndex);	// local part of 10D34280

private:
	bool m_bTradeEnable;	// +0x04 C3 FA:AA FlagItemOption (10D34790)
};

extern CFlagSystem gFlagSystem;	// dump 10F98C08
#endif
