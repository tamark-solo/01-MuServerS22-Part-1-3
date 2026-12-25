#ifndef MAINMODEL_H
#define MAINMODEL_H

// Shared main model/character ABI entry points. The DLL borrows these owners;
// it does not create another main BMD/OBJECT representation.
#define MAX_BONES					256			// S5 name; S22 sub_10D8346A/10D839B0 cache capacity.
#define MAX_VERTICES				15000		// S5 name; S22 per-mesh XYZ stride180000, intensity60000.
#define MAIN_BMD_ANIMATION			0x0108404D	// thiscall(BMD*,8 args), sub_10D880D0.
#define MAIN_MODEL_TRANSFORM_BY_OBJECT_BONE 0x01085952 // thiscall(BMD*,result,OBJECT*,bone,relative), sub_10D88E50.
#define MAIN_OBJECT_BONE_MATRIX		0x0106D11C	// thiscall(OBJECT*,bone), borrowed matrix orNULL.
#define MAIN_BONE_QUATERNION		0x07488A38	// S5 BoneQuaternion float4 scratch, sub_10D88429.
#define MAIN_PARENT_MATRIX			0x07775F0C	// S5 ParentMatrix float[3][4], sub_10D886EE.
#define MAIN_BMD_RENDER_MESH		0x01087FDE	// thiscall BMD,11args/ret44; native84EC0/55F0.
#define MAIN_BMD_TRANSFORM			0x01084C62	// thiscall(BMD*,12 arguments), sub_10D83350.
#define MAIN_BONE_SCALE				0x0209A02C	// S5 BoneScale global, read by sub_10D83350.
#define MAIN_INTENSITY_TRANSFORM		0x07489848	// S5 IntensityTransform; secondary S22 light array.
#define MAIN_RENDER_BODY_SHADOW		0x0108B847	// thiscall(BMD*, five ints), sub_10D81880.
#define MAIN_LIGHT_VECTOR			0x0A81EFC0	// S5 LightVector float3, native84270.
#define MAIN_LIGHT_TRANSFORM		0x08E5F300	// S5 LightTransform RGB, per-mesh15000*3 floats.
#define MAIN_CHROME					0x0A81EFD8	// S5 g_chrome[MAX_VERTICES][2], sub_10D83A40/84270.
#define MAIN_VERTEX_TRANSFORM		0x07D34A80	// Existing float XYZ, mesh stride180000; sub_10D81A20.
#define MAIN_IN_BATTLE_CASTLE		0x0069C442	// BOOL cdecl(map), main map30.
#define MAIN_IS_AQUILA_MAP			0x00AFC005	// bool cdecl(map), main map145.
#define MAIN_CREATE_CHARACTER		0x0115F314	// cdecl(index,model,x,y,float angle), sub_10D2C040/10D68230.
#define MAIN_GET_MODELS				0x006A39A3	// cdecl(), model manager, sub_10D2C5A0/10D4D620.
#define MAIN_GET_MODEL_DATA			0x00A0257E	// thiscall(manager,DWORD model,BMD**), sub_10D8A270.
#define MAIN_GET_BONE_MATRIX			0x0106D17A	// thiscall(OBJECT,string,bool), sub_10D8A180.
#define MAIN_GET_MODEL				0x00C425FD	// thiscall(manager,model), borrowed BMD*.
#define MAIN_ACCESS_MODEL			0x016303F8	// cdecl(model,path,file,number), custom-monster loader.
#define MAIN_OPEN_MODEL				0x016302A6	// cdecl(model,path,file,number), Map.LoadModel10D4D620.
#define MAIN_OPEN_TEXTURE			0x0162FC32	// cdecl(model,path,wrap,filter), same two consumers.
#define MAIN_MODEL_TRANSFORM_POSITION	0x01086122	// thiscall(BMD,matrix,local,world,bool translate), sub_10D4FB30.
#define MAIN_BONE_TRANSFORMS			0x07775F40	// Main shared3x4 matrices, fallback when OBJECT+318 isNULL.
#define MAIN_BONE_MATRIX_BYTES		48			// Native4FBFB..4FC09, one existing matrix stride.

// S5 _define.h KIND_PLAYER/MONSTER/NPC; S22 type hook10D2ACB0 keeps
// the same BYTE kind bits. General owner for the DLL's borrowed characters.
enum OBJECT_KIND : BYTE
{
	KIND_PLAYER = 1,
	KIND_MONSTER = 2,
	KIND_NPC = 4,
};

// Main model identities used by the DLL. Original S5 eMODEL names with direct
// S22 values, verified at main113A731 and IGC_dump.dll10D681B5.
enum eMODEL
{
	MODEL_PLAYER = 2710,	// dump 125F008F: 0xA96 (Part 1-1 2708)
	MODEL_SWORD = 2797,	// S5 eMODEL identity, item model base 0xAED (dump 1261353F, Part 1-1 2793)
	MODEL_LUA_FIRST = 15102,	// dump 12612212: 0x3AFE (Part 1-1 15098); dynamic slots 0..2999
};

// S5 RenderMesh flag names, direct S22 bits in native84B70. OIL differs
// from its S5 value. NORMAL_PROJECTED is the owned S22 descriptive name
// for100000, whose chrome builder matches CHROME2; no S5 name recovered.
enum RENDER_FLAGS
{
	RENDER_COLOR = 0x00000001,
	RENDER_TEXTURE = 0x00000002,
	RENDER_CHROME = 0x00000004,
	RENDER_METAL = 0x00000008,
	RENDER_LIGHTMAP = 0x00000010,
	RENDER_SHADOWMAP = 0x00000020,
	RENDER_BRIGHT = 0x00000040,
	RENDER_DARK = 0x00000080,
	RENDER_CHROME2 = 0x00000200,
	RENDER_WAVE = 0x00000400,
	RENDER_CHROME3 = 0x00000800,
	RENDER_CHROME4 = 0x00001000,
	RENDER_NODEPTH = 0x00002000,
	RENDER_CHROME5 = 0x00004000,
	RENDER_TEXTURE_ALPHA = 0x00008000,
	RENDER_CHROME6 = 0x00010000,
	RENDER_CHROME7 = 0x00020000,
	RENDER_CULL_DEPTH_MASK = 0x00040000,
	RENDER_OIL = 0x00080000,
	RENDER_NORMAL_PROJECTED = 0x00100000,
	RENDER_CLIP_BELOW_Z = 0x00200000,
	RENDER_TEXTURE_MULTIPLY = 0x00400000,
};

// S22 A41674/main107269A material classification, same owned FPS names.
enum BMD_TEXTURE_TYPE
{
	BMD_TEXTURE_NUDE = 1,
	BMD_TEXTURE_COTTON = 2,
};

#endif
