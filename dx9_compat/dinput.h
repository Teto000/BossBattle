//===================================================
//
// DirectInput互換ヘッダー(SDK非依存・キー状態はフック経由)
// Author : Claude Code
//
//===================================================
#ifndef _DX9_COMPAT_DINPUT_H_
#define _DX9_COMPAT_DINPUT_H_

#include "win32.h"

//=======================================
// バージョンとGUID(値は任意の固定値)
//=======================================
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION (0x0800)
#endif

const GUID GUID_SysKeyboard = { 0x6F1D2B61, 0xD5A0, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
const GUID IID_IDirectInput8 = { 0xBF798031, 0x483A, 0x4DA2, { 0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00 } };

//=======================================
// データフォーマットと協調レベル
//=======================================
struct DIDATAFORMAT {};
const DIDATAFORMAT c_dfDIKeyboard = {};

#define DISCL_NONEXCLUSIVE 0x00000002
#define DISCL_FOREGROUND 0x00000004

//=======================================
// 使用中のキーコード
//=======================================
#define DIK_1 0x02
#define DIK_2 0x03
#define DIK_3 0x04
#define DIK_Q 0x10
#define DIK_W 0x11
#define DIK_E 0x12
#define DIK_A 0x1E
#define DIK_S 0x1F
#define DIK_D 0x20
#define DIK_F4 0x3E
#define DIK_Y 0x15
#define DIK_U 0x16
#define DIK_I 0x17
#define DIK_O 0x18
#define DIK_P 0x19
#define DIK_RETURN 0x1C
#define DIK_LSHIFT 0x2A
#define DIK_B 0x30
#define DIK_SPACE 0x39

//=======================================
// キー状態のフック(プラットフォーム側が差し込む。未設定ならキー未押下)
// 配列はDIK_*を添字にした256要素で、押下中は0x80を立てる
//=======================================
struct DInputHooks
{
	void (*GetKeyboardState)(unsigned char* keys256);

	static DInputHooks& Get()
	{
		static DInputHooks s_Hooks = {};
		return s_Hooks;
	}
};

//=======================================
// 入力デバイス(全メソッド成功。デバイスはキーボードだけなのでGUIDは見ない)
//=======================================
struct IDirectInputDevice8
{
	HRESULT SetDataFormat(const DIDATAFORMAT*) { return S_OK; }
	HRESULT SetCooperativeLevel(HWND, DWORD) { return S_OK; }
	HRESULT Acquire() { return S_OK; }
	HRESULT Unacquire() { return S_OK; }
	HRESULT GetDeviceState(DWORD cbData, void* lpvData)
	{
		memset(lpvData, 0, cbData);
		if (DInputHooks::Get().GetKeyboardState != nullptr && cbData == 256)
		{
			DInputHooks::Get().GetKeyboardState(static_cast<unsigned char*>(lpvData));
		}
		return S_OK;
	}
	DWORD Release() { return 0; }
};
typedef IDirectInputDevice8* LPDIRECTINPUTDEVICE8;

//=======================================
// DirectInputオブジェクト(関数内staticの実体を返す)
//=======================================
struct IDirectInput8
{
	HRESULT CreateDevice(REFGUID, LPDIRECTINPUTDEVICE8* ppDevice, void*)
	{
		static IDirectInputDevice8 s_Device;
		*ppDevice = &s_Device;
		return S_OK;
	}
	DWORD Release() { return 0; }
};
typedef IDirectInput8* LPDIRECTINPUT8;

inline HRESULT DirectInput8Create(HINSTANCE, DWORD, REFIID, void** ppvOut, void*)
{
	static IDirectInput8 s_Input;
	*ppvOut = &s_Input;
	return S_OK;
}

#endif // !_DX9_COMPAT_DINPUT_H_
