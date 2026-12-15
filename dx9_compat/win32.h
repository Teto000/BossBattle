//===================================================
//
// Win32基本型・API互換ヘッダー(SDK非依存・ウィンドウは作らないスタブ)
// Author : Claude Code
//
//===================================================
#ifndef _DX9_COMPAT_WIN32_H_
#define _DX9_COMPAT_WIN32_H_

#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <chrono>

//=======================================
// 基本型(非Windowsでも32bit幅に揃える)
//=======================================
typedef float FLOAT;
typedef int BOOL;
typedef int INT;
typedef unsigned int UINT;
typedef unsigned short WORD;
typedef unsigned char BYTE;
#ifdef _WIN32
typedef long LONG;
typedef unsigned long DWORD;
typedef long HRESULT;
#else
typedef int LONG;
typedef unsigned int DWORD;
typedef int HRESULT;
#endif

//=======================================
// 結果コードと真偽値(windows.hと同一定義。先に定義済みなら何もしない)
// 非Windowsではlongが64bitのため、E_FAILは32bitの負値にしてFAILEDが真になるようにする
//=======================================
#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#ifndef _HRESULT_TYPEDEF_
#define _HRESULT_TYPEDEF_(_sc) ((HRESULT)_sc)
#endif
#ifndef S_OK
#define S_OK ((HRESULT)0L)
#endif
#ifndef S_FALSE
#define S_FALSE ((HRESULT)1L)
#endif
#ifndef E_FAIL
#ifdef _WIN32
#define E_FAIL _HRESULT_TYPEDEF_(0x80004005L)
#else
#define E_FAIL ((HRESULT)(int)0x80004005u)
#endif
#endif
#ifndef FAILED
#define FAILED(hr) (((HRESULT)(hr)) < 0)
#endif
#ifndef SUCCEEDED
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#endif
#define FACILITY_WIN32 7
#define HRESULT_FROM_WIN32(x) ((HRESULT)(x) <= 0 ? ((HRESULT)(x)) : ((HRESULT)(((x) & 0x0000FFFF) | (FACILITY_WIN32 << 16) | 0x80000000)))

//=======================================
// 呼び出し規約とポインタ幅の型
//=======================================
#ifdef _WIN32
#define WINAPI __stdcall
#define CALLBACK __stdcall
#else
#define WINAPI
#define CALLBACK
#endif
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef intptr_t LRESULT;
typedef void* HANDLE;
typedef char* LPSTR;

//=======================================
// ハンドル型(別の種類のハンドルを渡すと型エラーになる)
//=======================================
#define DECLARE_HANDLE(name) struct name##__ { int unused; }; typedef struct name##__* name
DECLARE_HANDLE(HWND);
DECLARE_HANDLE(HINSTANCE);
DECLARE_HANDLE(HCURSOR);
DECLARE_HANDLE(HICON);
DECLARE_HANDLE(HBRUSH);
DECLARE_HANDLE(HMENU);

//=======================================
// 文字列(ANSI固定。Unicode構成は対象外)
//=======================================
typedef char TCHAR;
typedef const TCHAR* LPCTSTR;
#define _T(x) x

//=======================================
// 構造体(メンバ順は実SDKと同一。位置指定初期化のため)
//=======================================
typedef struct tagRECT
{
	LONG left;
	LONG top;
	LONG right;
	LONG bottom;
} RECT;

typedef struct tagPOINT
{
	LONG x;
	LONG y;
} POINT;

typedef LRESULT (CALLBACK* WNDPROC)(HWND, UINT, WPARAM, LPARAM);

typedef struct tagWNDCLASSEX
{
	UINT cbSize;
	UINT style;
	WNDPROC lpfnWndProc;
	int cbClsExtra;
	int cbWndExtra;
	HINSTANCE hInstance;
	HICON hIcon;
	HCURSOR hCursor;
	HBRUSH hbrBackground;
	LPCTSTR lpszMenuName;
	LPCTSTR lpszClassName;
	HICON hIconSm;
} WNDCLASSEX;

typedef struct tagMSG
{
	HWND hwnd;
	UINT message;
	WPARAM wParam;
	LPARAM lParam;
	DWORD time;
	POINT pt;
} MSG;

struct GUID
{
	unsigned int Data1;
	unsigned short Data2;
	unsigned short Data3;
	unsigned char Data4[8];
};
typedef const GUID& REFGUID;
typedef const GUID& REFIID;

//=======================================
// 定数(ウィンドウ・メッセージ・GDI・ファイル・COM・CRTデバッグ)
//=======================================
#define CS_CLASSDC 0x0040
#define COLOR_WINDOW ((intptr_t)5)
#define WS_OVERLAPPEDWINDOW 0x00CF0000u
#define CW_USEDEFAULT ((int)0x80000000)
#define PM_REMOVE 0x0001
#define WM_CREATE 0x0001
#define WM_DESTROY 0x0002
#define WM_QUIT 0x0012
#define WM_KEYDOWN 0x0100
#define VK_ESCAPE 0x1B
#define IDC_ARROW ((LPCTSTR)(uintptr_t)32512)
#define MB_ICONWARNING 0x00000030
#define IDOK 1
#define TIMERR_NOERROR 0
#define COINIT_MULTITHREADED 0x0
#define SHIFTJIS_CHARSET 128
#define OUT_DEFAULT_PRECIS 0
#define DEFAULT_QUALITY 0
#define DEFAULT_PITCH 0
#define DT_LEFT 0
#define GENERIC_READ 0x80000000u
#define FILE_SHARE_READ 0x00000001
#define OPEN_EXISTING 3
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define INVALID_SET_FILE_POINTER ((DWORD)-1)
#define _CRTDBG_ALLOC_MEM_DF 0x01
#define _CRTDBG_LEAK_CHECK_DF 0x20
#define _CrtSetDbgFlag(f) 0

//=======================================
// ウィンドウAPIのフック(プラットフォーム側が差し込む。未設定なら従来のスタブ動作)
//=======================================
struct Win32Hooks
{
	BOOL (*PeekMessage)(MSG*);

	static Win32Hooks& Get()
	{
		static Win32Hooks s_Hooks = {};
		return s_Hooks;
	}
};

//=======================================
// ウィンドウAPI(実ウィンドウは作らない。PeekMessageはフック未設定なら毎回WM_QUITを返し、Update/Drawは走らない)
// TODO: Webでの表示方式が決まったら、実ウィンドウ・メッセージループ・MessageBoxの表示を実装する
//=======================================
inline unsigned short RegisterClassEx(const WNDCLASSEX*) { return 1; }
inline BOOL AdjustWindowRect(RECT*, DWORD, BOOL) { return TRUE; }
inline HWND CreateWindow(LPCTSTR, LPCTSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, void*)
{
	static HWND__ s_Dummy;
	return &s_Dummy;
}
inline BOOL ShowWindow(HWND, int) { return TRUE; }
inline BOOL UpdateWindow(HWND) { return TRUE; }
inline BOOL DestroyWindow(HWND) { return TRUE; }
inline BOOL UnregisterClass(LPCTSTR, HINSTANCE) { return TRUE; }
inline BOOL PeekMessage(MSG* pMsg, HWND, UINT, UINT, UINT)
{
	if (Win32Hooks::Get().PeekMessage) return Win32Hooks::Get().PeekMessage(pMsg);
	memset(pMsg, 0, sizeof(MSG));
	pMsg->message = WM_QUIT;
	return TRUE;
}
inline BOOL TranslateMessage(const MSG*) { return TRUE; }
inline LRESULT DispatchMessage(const MSG*) { return 0; }
inline LRESULT DefWindowProc(HWND, UINT, WPARAM, LPARAM) { return 0; }
inline void PostQuitMessage(int) {}
inline HCURSOR LoadCursor(HINSTANCE, LPCTSTR) { return nullptr; }
inline int MessageBox(HWND, LPCTSTR text, LPCTSTR caption, UINT)
{
	fprintf(stderr, "[MessageBox] %s: %s\n", caption, text);
	return IDOK;
}

//=======================================
// 時間・COM(timeGetTimeはsteady_clock基準のミリ秒)
//=======================================
inline UINT timeBeginPeriod(UINT) { return TIMERR_NOERROR; }
inline UINT timeEndPeriod(UINT) { return TIMERR_NOERROR; }
inline DWORD timeGetTime()
{
	return (DWORD)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline HRESULT CoInitializeEx(void*, DWORD) { return S_OK; }
inline void CoUninitialize() {}

//=======================================
// ファイルI/O(HANDLEにFILE*を載せたfopenベースの実読み込み)
//=======================================
inline HANDLE CreateFile(LPCTSTR pFileName, DWORD, DWORD, void*, DWORD, DWORD, HANDLE)
{
	FILE* pFile = fopen(pFileName, "rb");
	return pFile != nullptr ? (HANDLE)pFile : INVALID_HANDLE_VALUE;
}
// FILE_BEGIN/CURRENT/ENDはSEEK_SET/CUR/ENDと同値
inline DWORD SetFilePointer(HANDLE hFile, LONG nDistance, LONG*, DWORD dwMethod)
{
	FILE* pFile = (FILE*)hFile;
	if (fseek(pFile, nDistance, (int)dwMethod) != 0)
	{
		return INVALID_SET_FILE_POINTER;
	}
	return (DWORD)ftell(pFile);
}
inline BOOL ReadFile(HANDLE hFile, void* pBuffer, DWORD dwSize, DWORD* pRead, void*)
{
	FILE* pFile = (FILE*)hFile;
	size_t nRead = fread(pBuffer, 1, dwSize, pFile);
	if (pRead != nullptr)
	{
		*pRead = (DWORD)nRead;
	}
	return ferror(pFile) ? FALSE : TRUE;
}
inline BOOL CloseHandle(HANDLE hFile) { return fclose((FILE*)hFile) == 0; }
inline DWORD GetLastError() { return (DWORD)errno; }

//=======================================
// 文字列・メモリ(wsprintfは実SDKと同じ1024文字上限)
//=======================================
inline int wsprintf(TCHAR* pBuf, LPCTSTR pFormat, ...)
{
	va_list args;
	va_start(args, pFormat);
	int nLen = vsnprintf(pBuf, 1024, pFormat, args);
	va_end(args);
	return nLen;
}
#define ZeroMemory(p, n) memset((p), 0, (n))

#endif // !_DX9_COMPAT_WIN32_H_
