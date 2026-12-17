//===================================================
//
// XInput互換ヘッダー(SDK非依存・パッド未接続を返すスタブ)
// Author : Claude Code
//
//===================================================
#ifndef _DX9_COMPAT_XINPUT_H_
#define _DX9_COMPAT_XINPUT_H_

#include "win32.h"

//=======================================
// 型・定数(win32.hにSHORTとERROR_*が無いためここで補う)
//=======================================
typedef short SHORT;

#ifndef ERROR_SUCCESS
#define ERROR_SUCCESS 0L
#endif
#ifndef ERROR_DEVICE_NOT_CONNECTED
#define ERROR_DEVICE_NOT_CONNECTED 1167L
#endif

#define XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE 7849
#define XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE 8689

struct XINPUT_GAMEPAD
{
	WORD wButtons;
	BYTE bLeftTrigger;
	BYTE bRightTrigger;
	SHORT sThumbLX;
	SHORT sThumbLY;
	SHORT sThumbRX;
	SHORT sThumbRY;
};

struct XINPUT_STATE
{
	DWORD dwPacketNumber;
	XINPUT_GAMEPAD Gamepad;
};

struct XINPUT_VIBRATION
{
	WORD wLeftMotorSpeed;
	WORD wRightMotorSpeed;
};

//=======================================
// XInput関数(常に未接続を返す)
// TODO: 入力の方式(Gamepad API等)が決まったら、実際のパッド状態と振動を実装する
//=======================================
inline void XInputEnable(BOOL) {}
inline DWORD XInputGetState(DWORD, XINPUT_STATE*) { return ERROR_DEVICE_NOT_CONNECTED; }
inline DWORD XInputSetState(DWORD, XINPUT_VIBRATION*) { return ERROR_DEVICE_NOT_CONNECTED; }

#endif // !_DX9_COMPAT_XINPUT_H_
