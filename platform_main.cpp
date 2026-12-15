//===================================================
//
// mac・Web用エントリーポイント(WinMainの起動と、SDLの窓・入力・音声・GLをフックへ渡す)
// Author : Claude Code
//
//===================================================

//----------------------
// インクルード
//----------------------
#define SDL_MAIN_HANDLED
#include <SDL.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <GLES3/gl3.h>
#else
#include <OpenGL/gl3.h>
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "dx9_compat/dinput.h"
#include "dx9_compat/xaudio2.h"
#include "renderer.h"
#include "mode.h"
#include "fade.h"
#include "application.h"

//----------------------
// 関数宣言(main.cppの本番エントリーとplatform_gl.cppの描画)
//----------------------
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int);
bool PlatformGLInit();
void PlatformGLCheckError(const char* pWhere);
void PlatformGLDraw(const D3D9DrawCall& call);
bool PlatformDecodeImage(const char* path, int& w, int& h, std::vector<unsigned char>& rgba);

//----------------------
// フック用の状態
//----------------------
namespace
{
	SDL_Window* g_pWindow = nullptr;
	int g_nMaxFrames = 0;	// 0以下は無制限
	int g_nFrame = 0;
	bool g_bHidden = false;	// 窓を表示しない(自動確認用)
	const char* g_pDumpPath = nullptr;	// 最終フレームをPPMで書き出す先(nullptrなら書き出さない)
	bool g_bQuit = false;
	const char* g_pDumpAudioPath = nullptr;	// --dump-audio: デバイスを開かず、毎フレーム分のミックス結果をWAVへ書き出す先
	std::vector<int16_t> g_DumpAudio;
	const int DUMP_AUDIO_RATE = 48000;
	const int DUMP_AUDIO_FRAMES = DUMP_AUDIO_RATE / 60;	// 1フレーム(60Hz)あたりのサンプル数
	int g_nAudioRate = DUMP_AUDIO_RATE;
	bool g_bStartGame = false;	// --start-mode game: フェードイン後にゲーム画面へ遷移する(確認用)
	const int START_MODE_FRAME = 60;	// タイトルのフェードイン(約50フレーム)が終わるまで待つ

	// SDLスキャンコードとDIKの対応。pNameは--press-keyで指定できるキー(使用中の19種)だけ付ける
	struct KeyMap
	{
		SDL_Scancode scancode;
		unsigned char dik;
		const char* pName;
	};
	const KeyMap KEY_MAP[] =
	{
		{ SDL_SCANCODE_W, 0x11, "W" }, { SDL_SCANCODE_A, 0x1E, "A" }, { SDL_SCANCODE_S, 0x1F, "S" }, { SDL_SCANCODE_D, 0x20, "D" },
		{ SDL_SCANCODE_Q, 0x10, "Q" }, { SDL_SCANCODE_E, 0x12, "E" }, { SDL_SCANCODE_Y, 0x15, "Y" }, { SDL_SCANCODE_B, 0x30, "B" },
		{ SDL_SCANCODE_U, 0x16, "U" }, { SDL_SCANCODE_I, 0x17, "I" }, { SDL_SCANCODE_O, 0x18, "O" }, { SDL_SCANCODE_P, 0x19, "P" },
		{ SDL_SCANCODE_SPACE, 0x39, "SPACE" }, { SDL_SCANCODE_RETURN, 0x1C, "RETURN" }, { SDL_SCANCODE_LSHIFT, 0x2A, "LSHIFT" },
		{ SDL_SCANCODE_1, 0x02, "1" }, { SDL_SCANCODE_2, 0x03, "2" }, { SDL_SCANCODE_3, 0x04, "3" }, { SDL_SCANCODE_F4, 0x3E, "F4" },
		// 以下は「任意キー」(チュートリアル・リザルト)用
		{ SDL_SCANCODE_C, 0x2E, nullptr }, { SDL_SCANCODE_F, 0x21, nullptr }, { SDL_SCANCODE_G, 0x22, nullptr }, { SDL_SCANCODE_H, 0x23, nullptr },
		{ SDL_SCANCODE_J, 0x24, nullptr }, { SDL_SCANCODE_K, 0x25, nullptr }, { SDL_SCANCODE_L, 0x26, nullptr }, { SDL_SCANCODE_M, 0x32, nullptr },
		{ SDL_SCANCODE_N, 0x31, nullptr }, { SDL_SCANCODE_R, 0x13, nullptr }, { SDL_SCANCODE_T, 0x14, nullptr }, { SDL_SCANCODE_V, 0x2F, nullptr },
		{ SDL_SCANCODE_X, 0x2D, nullptr }, { SDL_SCANCODE_Z, 0x2C, nullptr },
		{ SDL_SCANCODE_4, 0x05, nullptr }, { SDL_SCANCODE_5, 0x06, nullptr }, { SDL_SCANCODE_6, 0x07, nullptr }, { SDL_SCANCODE_7, 0x08, nullptr },
		{ SDL_SCANCODE_8, 0x09, nullptr }, { SDL_SCANCODE_9, 0x0A, nullptr }, { SDL_SCANCODE_0, 0x0B, nullptr },
		{ SDL_SCANCODE_ESCAPE, 0x01, nullptr }, { SDL_SCANCODE_BACKSPACE, 0x0E, nullptr }, { SDL_SCANCODE_TAB, 0x0F, nullptr },
		{ SDL_SCANCODE_RSHIFT, 0x36, nullptr }, { SDL_SCANCODE_LCTRL, 0x1D, nullptr }, { SDL_SCANCODE_RCTRL, 0x9D, nullptr },
		{ SDL_SCANCODE_LALT, 0x38, nullptr }, { SDL_SCANCODE_RALT, 0xB8, nullptr },
		{ SDL_SCANCODE_UP, 0xC8, nullptr }, { SDL_SCANCODE_DOWN, 0xD0, nullptr }, { SDL_SCANCODE_LEFT, 0xCB, nullptr }, { SDL_SCANCODE_RIGHT, 0xCD, nullptr },
		{ SDL_SCANCODE_F1, 0x3B, nullptr }, { SDL_SCANCODE_F2, 0x3C, nullptr }, { SDL_SCANCODE_F3, 0x3D, nullptr },
		{ SDL_SCANCODE_F5, 0x3F, nullptr }, { SDL_SCANCODE_F6, 0x40, nullptr }, { SDL_SCANCODE_F7, 0x41, nullptr }, { SDL_SCANCODE_F8, 0x42, nullptr },
		{ SDL_SCANCODE_F9, 0x43, nullptr }, { SDL_SCANCODE_F10, 0x44, nullptr }, { SDL_SCANCODE_F11, 0x57, nullptr }, { SDL_SCANCODE_F12, 0x58, nullptr },
	};

	// --press-key: 開始～終了フレーム(両端含む)の間、dikを押下中として扱う(確認用)
	struct PressKey
	{
		unsigned char dik;
		int nStart;
		int nEnd;
	};
	std::vector<PressKey> g_PressKeys;
}

//================================
// メッセージ取得フック(SDLのイベントから終了を判定する)
//================================
static BOOL HookPeekMessage(MSG* pMsg)
{
	SDL_Event event;
	bool bPolled = false;
	while (SDL_PollEvent(&event))
	{
		bPolled = true;
		if (event.type == SDL_QUIT
			|| (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE))
		{
			g_bQuit = true;
		}
	}

	if (g_bQuit || (g_nMaxFrames > 0 && g_nFrame >= g_nMaxFrames))
	{
		std::memset(pMsg, 0, sizeof(MSG));
		pMsg->message = WM_QUIT;
		return TRUE;
	}

	// 遷移はUpdateの前でしか安全に呼べない。1回だけ要求する
	if (g_bStartGame && g_nFrame >= START_MODE_FRAME && CMode::GetFade() != nullptr)
	{
		CMode::GetFade()->SetFade(CMode::MODE_GAME);
		g_bStartGame = false;
	}

	if (!bPolled)
	{
		SDL_Delay(1);	// 待機中にCPUを使い切らない
	}
	return FALSE;
}

//================================
// キー状態フック(SDLの実キーと--press-keyの注入をDIKの256要素へ変換する)
//================================
static void HookGetKeyboardState(unsigned char* keys256)
{
	const Uint8* pState = SDL_GetKeyboardState(nullptr);
	for (const KeyMap& map : KEY_MAP)
	{
		if (pState[map.scancode])
		{
			keys256[map.dik] = 0x80;
		}
	}
	for (const PressKey& key : g_PressKeys)
	{
		if (key.nStart <= g_nFrame && g_nFrame <= key.nEnd)
		{
			keys256[key.dik] = 0x80;
		}
	}
}

//================================
// --press-key の値(名前@開始[-終了])を解析して登録する
//================================
static void AddPressKey(const char* pArg)
{
	const char* pAt = std::strchr(pArg, '@');
	const KeyMap* pFound = nullptr;
	if (pAt != nullptr)
	{
		for (const KeyMap& map : KEY_MAP)
		{
			if (map.pName != nullptr && std::strlen(map.pName) == static_cast<size_t>(pAt - pArg)
				&& std::strncmp(map.pName, pArg, pAt - pArg) == 0)
			{
				pFound = &map;
				break;
			}
		}
	}
	if (pFound == nullptr)
	{
		std::fprintf(stderr, "--press-key: unknown key or bad format: %s\n", pArg);
		return;
	}

	char* pEnd = nullptr;
	PressKey key = { pFound->dik, static_cast<int>(std::strtol(pAt + 1, &pEnd, 10)), 0 };
	key.nEnd = (*pEnd == '-') ? static_cast<int>(std::strtol(pEnd + 1, nullptr, 10)) : key.nStart;
	g_PressKeys.push_back(key);
}

//================================
// 画面クリアフック
//================================
static void HookClear(DWORD flags, D3DCOLOR color, float z)
{
	GLbitfield mask = 0;
	if (flags & D3DCLEAR_TARGET)
	{
		glClearColor(((color >> 16) & 0xff) / 255.0f, ((color >> 8) & 0xff) / 255.0f,
					 (color & 0xff) / 255.0f, ((color >> 24) & 0xff) / 255.0f);
		mask |= GL_COLOR_BUFFER_BIT;
	}
	if (flags & D3DCLEAR_ZBUFFER)
	{
		glClearDepthf(z);
		mask |= GL_DEPTH_BUFFER_BIT;
	}
	glDepthMask(GL_TRUE);	// 深度書き込みを止めた描画の後でもクリアできるようにする
	glClear(mask);
}

//================================
// 描画中のバックバッファをPPM(P6)で書き出す(GLは下端が先頭なので上下を反転する)
//================================
static void DumpFrame(const char* pPath)
{
	int nWidth = 0, nHeight = 0;
	SDL_GL_GetDrawableSize(g_pWindow, &nWidth, &nHeight);
	std::vector<unsigned char> pixels(static_cast<size_t>(nWidth) * nHeight * 3);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, nWidth, nHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

	FILE* pFile = std::fopen(pPath, "wb");
	if (pFile == nullptr)
	{
		std::fprintf(stderr, "cannot open dump file: %s\n", pPath);
		return;
	}
	std::fprintf(pFile, "P6\n%d %d\n255\n", nWidth, nHeight);
	for (int y = nHeight - 1; y >= 0; y--)
	{
		std::fwrite(&pixels[static_cast<size_t>(y) * nWidth * 3], 1, static_cast<size_t>(nWidth) * 3, pFile);
	}
	std::fclose(pFile);
}

//================================
// テクスチャ削除フック
//================================
static void HookDeleteTexture(unsigned int handle)
{
	GLuint texture = handle;
	glDeleteTextures(1, &texture);
}

//================================
// オーディオデバイスのコールバック(ミキサーへ丸投げする)
//================================
static void SDLCALL AudioCallback(void*, Uint8* pStream, int nLen)
{
	XAudio2Mix(reinterpret_cast<int16_t*>(pStream), nLen / 4, g_nAudioRate);
}

//================================
// ミックス結果を44バイトヘッダー付きWAVで書き出し、統計をstderrへ出す
//================================
static void WriteDumpAudio(const char* pPath)
{
	int nPeak = 0;
	size_t nNonZero = 0;
	for (int16_t sample : g_DumpAudio)
	{
		const int nAbs = sample < 0 ? -static_cast<int>(sample) : sample;
		nPeak = nAbs > nPeak ? nAbs : nPeak;
		nNonZero += sample != 0 ? 1 : 0;
	}
	std::fprintf(stderr, "[audio] frames=%zu peak=%d nonzero=%zu\n", g_DumpAudio.size() / 2, nPeak, nNonZero);

	FILE* pFile = std::fopen(pPath, "wb");
	if (pFile == nullptr)
	{
		std::fprintf(stderr, "cannot open dump audio file: %s\n", pPath);
		return;
	}
	const uint32_t nBytes = static_cast<uint32_t>(g_DumpAudio.size() * 2);
	const uint32_t aHeader[] = { 0x46464952u, 36 + nBytes, 0x45564157u, 0x20746d66u, 16, 0x00020001u,
								 static_cast<uint32_t>(DUMP_AUDIO_RATE), static_cast<uint32_t>(DUMP_AUDIO_RATE) * 4, 0x00100004u, 0x61746164u, nBytes };
	std::fwrite(aHeader, sizeof(aHeader), 1, pFile);	// 実行環境(リトルエンディアン)のままRIFFヘッダーになる
	std::fwrite(g_DumpAudio.data(), 1, nBytes, pFile);
	std::fclose(pFile);
}

//================================
// 画面表示フック
//================================
static void HookPresent()
{
	if (g_pDumpAudioPath != nullptr)
	{
		const size_t nOld = g_DumpAudio.size();
		g_DumpAudio.resize(nOld + DUMP_AUDIO_FRAMES * 2);
		XAudio2Mix(&g_DumpAudio[nOld], DUMP_AUDIO_FRAMES, DUMP_AUDIO_RATE);
	}
	if (g_pDumpPath != nullptr && g_nMaxFrames > 0 && g_nFrame + 1 == g_nMaxFrames)
	{
		DumpFrame(g_pDumpPath);
	}
	SDL_GL_SwapWindow(g_pWindow);
	g_nFrame++;
}

#ifdef __EMSCRIPTEN__
//================================
// Web用ループ(rAFに載せて、時間を蓄積して1/60秒ごとにUpdateする)
// main.cppのWinMainと同じ「Init→Update→Draw」を持つため、main.cppの流れを変えたらここも合わせる
//================================
namespace
{
	CApplication* g_pWebApp = nullptr;
	double g_dWebLast = 0.0;
	double g_dWebAccum = 0.0;
	const double WEB_STEP_MS = 1000.0 / 60.0;
	const int WEB_MAX_UPDATES = 3;	// 背景タブからの復帰などで時間が溜まっても、1回のrAFで回す更新数を抑える
}

static void WebOneFrame()
{
	SDL_Event event;
	while (SDL_PollEvent(&event))
	{
		// ESC・SDL_QUITでは終了しない(窓が無いため)。キー状態はSDL_GetKeyboardStateで読む
	}

	const double dNow = emscripten_get_now();
	g_dWebAccum += dNow - g_dWebLast;
	g_dWebLast = dNow;

	int nUpdate = 0;
	while (g_dWebAccum >= WEB_STEP_MS && nUpdate < WEB_MAX_UPDATES)
	{
		g_pWebApp->Update();
		g_dWebAccum -= WEB_STEP_MS;
		nUpdate++;
	}
	if (nUpdate == WEB_MAX_UPDATES)
	{
		g_dWebAccum = 0.0;
	}
	if (nUpdate > 0)
	{
		g_pWebApp->Draw();	// Presentはレンダラー経由でHookPresentが呼ばれる
	}
}

static void RunWebLoop()
{
	g_pWebApp = new CApplication;
	g_pWebApp->Init(nullptr, nullptr);
	g_dWebLast = emscripten_get_now();
	emscripten_set_main_loop(WebOneFrame, 0, 1);	// 戻らない
}
#endif

//================================
// メイン関数
//================================
int main(int argc, char** argv)
{
	//自動確認用: --frames N で N フレーム描画して終了する(0以下は無制限)。--dump-frame <path> で最終フレームをPPMに書き出す
	//--frames / --dump-frame / --hidden のいずれかがあれば窓を隠す(最前面に出さない)
	for (int i = 1; i + 1 < argc; i++)
	{
		if (std::strcmp(argv[i], "--frames") == 0)
		{
			g_nMaxFrames = std::atoi(argv[i + 1]);
		}
		else if (std::strcmp(argv[i], "--dump-frame") == 0)
		{
			g_pDumpPath = argv[i + 1];
		}
		else if (std::strcmp(argv[i], "--dump-audio") == 0)
		{
			g_pDumpAudioPath = argv[i + 1];
		}
		else if (std::strcmp(argv[i], "--start-mode") == 0 && std::strcmp(argv[i + 1], "game") == 0)
		{
			g_bStartGame = true;
		}
		else if (std::strcmp(argv[i], "--press-key") == 0)
		{
			AddPressKey(argv[i + 1]);
		}
	}

	for (int i = 1; i < argc; i++)
	{
		if (std::strcmp(argv[i], "--frames") == 0 || std::strcmp(argv[i], "--dump-frame") == 0 || std::strcmp(argv[i], "--hidden") == 0)
		{
			g_bHidden = true;
		}
	}

	if (g_pDumpAudioPath != nullptr && g_nMaxFrames <= 0)
	{
		std::fprintf(stderr, "--dump-audio needs --frames: ignored\n");
		g_pDumpAudioPath = nullptr;
	}

	if (SDL_Init(SDL_INIT_VIDEO) != 0)
	{
		std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
		return 1;
	}

#ifdef __EMSCRIPTEN__
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
	SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);	// アルファ付きのキャンバスだと、クリアのアルファ0で背面が透ける
#else
	//WebGL2 に載る範囲に揃えるため core 3.3 を要求
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);

	g_pWindow = SDL_CreateWindow("BossBattle",
								 SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
								 SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_OPENGL | (g_bHidden ? SDL_WINDOW_HIDDEN : 0));
	SDL_GLContext context = g_pWindow ? SDL_GL_CreateContext(g_pWindow) : nullptr;
	if (context == nullptr)
	{
		std::fprintf(stderr, "window/GL context creation failed: %s\n", SDL_GetError());
		if (g_pWindow != nullptr)
		{
			SDL_DestroyWindow(g_pWindow);
		}
		SDL_Quit();
		return 1;
	}

	int nWidth = 0, nHeight = 0;
	SDL_GL_GetDrawableSize(g_pWindow, &nWidth, &nHeight);
	glViewport(0, 0, nWidth, nHeight);
	if (!PlatformGLInit())
	{
		SDL_GL_DeleteContext(context);
		SDL_DestroyWindow(g_pWindow);
		SDL_Quit();
		return 1;
	}
	PlatformGLCheckError("init");

	Win32Hooks::Get().PeekMessage = HookPeekMessage;
	DInputHooks::Get().GetKeyboardState = HookGetKeyboardState;
	D3D9Hooks::Get().Clear = HookClear;
	D3D9Hooks::Get().Present = HookPresent;
	D3D9Hooks::Get().Draw = PlatformGLDraw;
	D3D9Hooks::Get().DecodeImage = PlatformDecodeImage;
	D3D9Hooks::Get().DeleteTexture = HookDeleteTexture;

	//窓を表示するときだけデバイスを開く(失敗しても無音で続行する)
	SDL_AudioDeviceID audioDevice = 0;
	if (!g_bHidden && SDL_InitSubSystem(SDL_INIT_AUDIO) == 0)
	{
		SDL_AudioSpec want = {};
		SDL_AudioSpec have = {};
		want.freq = DUMP_AUDIO_RATE;
		want.format = AUDIO_S16SYS;
		want.channels = 2;
#ifdef __EMSCRIPTEN__
		want.samples = 2048;	//Webはメインスレッドで鳴るため音切れ対策
#else
		want.samples = 1024;
#endif
		want.callback = AudioCallback;
		audioDevice = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
		if (audioDevice != 0)
		{
			g_nAudioRate = have.freq;
			SDL_PauseAudioDevice(audioDevice, 0);
		}
		else
		{
			std::fprintf(stderr, "SDL_OpenAudioDevice failed: %s\n", SDL_GetError());
		}
	}

#ifdef __EMSCRIPTEN__
	RunWebLoop();
#else
	WinMain(nullptr, nullptr, nullptr, 1);
#endif
	if (audioDevice != 0)
	{
		SDL_CloseAudioDevice(audioDevice);
	}
	if (g_pDumpAudioPath != nullptr)
	{
		WriteDumpAudio(g_pDumpAudioPath);
	}
	PlatformGLCheckError("end of frames");

	SDL_GL_DeleteContext(context);
	SDL_DestroyWindow(g_pWindow);
	SDL_Quit();
	return 0;
}
