//===================================================
//
// mac用エントリーポイント(段階2: WinMainを起動しタイトル画面を回す。頂点色とテクスチャを描画する)
// Author : Claude Code
//
//===================================================

//----------------------
// インクルード
//----------------------
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <OpenGL/gl3.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "renderer.h"
#include "mode.h"
#include "fade.h"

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
	bool g_bStartGame = false;	// --start-mode game: フェードイン後にゲーム画面へ遷移する(確認用)
	const int START_MODE_FRAME = 60;	// タイトルのフェードイン(約50フレーム)が終わるまで待つ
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
		glClearDepth(z);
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
// 画面表示フック
//================================
static void HookPresent()
{
	if (g_pDumpPath != nullptr && g_nMaxFrames > 0 && g_nFrame + 1 == g_nMaxFrames)
	{
		DumpFrame(g_pDumpPath);
	}
	SDL_GL_SwapWindow(g_pWindow);
	g_nFrame++;
}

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
		else if (std::strcmp(argv[i], "--start-mode") == 0 && std::strcmp(argv[i + 1], "game") == 0)
		{
			g_bStartGame = true;
		}
	}

	for (int i = 1; i < argc; i++)
	{
		if (std::strcmp(argv[i], "--frames") == 0 || std::strcmp(argv[i], "--dump-frame") == 0 || std::strcmp(argv[i], "--hidden") == 0)
		{
			g_bHidden = true;
		}
	}

	if (SDL_Init(SDL_INIT_VIDEO) != 0)
	{
		std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
		return 1;
	}

	//WebGL2 に載る範囲に揃えるため core 3.3 を要求
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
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
	D3D9Hooks::Get().Clear = HookClear;
	D3D9Hooks::Get().Present = HookPresent;
	D3D9Hooks::Get().Draw = PlatformGLDraw;
	D3D9Hooks::Get().DecodeImage = PlatformDecodeImage;
	D3D9Hooks::Get().DeleteTexture = HookDeleteTexture;

	WinMain(nullptr, nullptr, nullptr, 1);
	PlatformGLCheckError("end of frames");

	SDL_GL_DeleteContext(context);
	SDL_DestroyWindow(g_pWindow);
	SDL_Quit();
	return 0;
}
