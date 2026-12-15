//===================================================
//
// Direct3D9互換ヘッダー(SDK非依存・描画は行わないスタブ)
// Author : Claude Code
//
//===================================================
#ifndef _DX9_COMPAT_D3D9_H_
#define _DX9_COMPAT_D3D9_H_

#include <vector>
#include "win32.h"

//=======================================
// 色(0xAARRGGBB)の型と組み立てマクロ
//=======================================
typedef DWORD D3DCOLOR;
#define D3DCOLOR_ARGB(a, r, g, b) ((D3DCOLOR)((((a) & 0xffu) << 24) | (((r) & 0xff) << 16) | (((g) & 0xff) << 8) | ((b) & 0xff)))
#define D3DCOLOR_RGBA(r, g, b, a) D3DCOLOR_ARGB(a, r, g, b)

//=======================================
// 色(float4成分。マテリアル・ライトの色メンバ)
//=======================================
struct D3DCOLORVALUE
{
	float r, g, b, a;
};

//=======================================
// 3次元ベクトル(D3DXVECTOR3の基底。ライトの方向メンバ)
//=======================================
struct D3DVECTOR
{
	FLOAT x, y, z;
};

//=======================================
// 4x4行列(D3DXMATRIXの基底。SetTransformに渡す型)
//=======================================
struct D3DMATRIX
{
	union
	{
		struct
		{
			FLOAT _11, _12, _13, _14;
			FLOAT _21, _22, _23, _24;
			FLOAT _31, _32, _33, _34;
			FLOAT _41, _42, _43, _44;
		};
		FLOAT m[4][4];
	};
};

//=======================================
// マテリアル(SetMaterialに渡す色と光沢)
//=======================================
struct D3DMATERIAL9
{
	D3DCOLORVALUE Diffuse, Ambient, Specular, Emissive;
	float Power;
};

//=======================================
// 定数(実使用のみ。値は実DX9 SDKと同じ)
//=======================================
#define D3D_SDK_VERSION 32
#define D3DADAPTER_DEFAULT 0
#define D3DCLEAR_TARGET 0x00000001
#define D3DCLEAR_ZBUFFER 0x00000002
#define D3DCREATE_SOFTWARE_VERTEXPROCESSING 0x00000020
#define D3DCREATE_HARDWARE_VERTEXPROCESSING 0x00000040
#define D3DPRESENT_RATE_DEFAULT 0x00000000
#define D3DPRESENT_INTERVAL_DEFAULT 0x00000000
#define D3DUSAGE_WRITEONLY 0x00000008
#define D3DFVF_XYZ 0x002
#define D3DFVF_XYZRHW 0x004
#define D3DFVF_NORMAL 0x010
#define D3DFVF_DIFFUSE 0x040
#define D3DFVF_TEX1 0x100

enum D3DDEVTYPE { D3DDEVTYPE_HAL = 1, D3DDEVTYPE_REF = 2 };
enum D3DSWAPEFFECT { D3DSWAPEFFECT_DISCARD = 1 };
enum D3DFORMAT { D3DFMT_X8R8G8B8 = 22, D3DFMT_D16 = 80, D3DFMT_INDEX16 = 101 };
enum D3DPOOL { D3DPOOL_MANAGED = 1 };
enum D3DPRIMITIVETYPE { D3DPT_LINELIST = 2, D3DPT_TRIANGLELIST = 4, D3DPT_TRIANGLESTRIP = 5 };
enum D3DLIGHTTYPE { D3DLIGHT_DIRECTIONAL = 3 };
enum D3DTRANSFORMSTATETYPE { D3DTS_VIEW = 2, D3DTS_PROJECTION = 3, D3DTS_WORLD = 256 };

enum D3DRENDERSTATETYPE
{
	D3DRS_ZENABLE = 7, D3DRS_FILLMODE = 8, D3DRS_ALPHATESTENABLE = 15, D3DRS_SRCBLEND = 19, D3DRS_DESTBLEND = 20,
	D3DRS_CULLMODE = 22, D3DRS_ALPHAREF = 24, D3DRS_ALPHAFUNC = 25, D3DRS_ALPHABLENDENABLE = 27, D3DRS_FOGENABLE = 28,
	D3DRS_FOGCOLOR = 34, D3DRS_FOGTABLEMODE = 35, D3DRS_FOGSTART = 36, D3DRS_FOGEND = 37, D3DRS_FOGDENSITY = 38,
	D3DRS_LIGHTING = 137, D3DRS_BLENDOP = 171
};

enum D3DBLEND { D3DBLEND_ZERO = 1, D3DBLEND_ONE = 2, D3DBLEND_SRCALPHA = 5, D3DBLEND_INVSRCALPHA = 6 };
enum D3DBLENDOP { D3DBLENDOP_ADD = 1, D3DBLENDOP_REVSUBTRACT = 3 };
enum D3DCULL { D3DCULL_NONE = 1, D3DCULL_CCW = 3 };
enum D3DCMPFUNC { D3DCMP_GREATER = 5 };
enum D3DFILLMODE { D3DFILL_WIREFRAME = 2, D3DFILL_SOLID = 3 };
enum D3DFOGMODE { D3DFOG_EXP = 1, D3DFOG_LINEAR = 3 };

enum D3DSAMPLERSTATETYPE { D3DSAMP_ADDRESSU = 1, D3DSAMP_ADDRESSV = 2, D3DSAMP_MAGFILTER = 5, D3DSAMP_MINFILTER = 6 };
enum D3DTEXTUREFILTERTYPE { D3DTEXF_POINT = 1, D3DTEXF_LINEAR = 2 };
enum D3DTEXTUREADDRESS { D3DTADDRESS_WRAP = 1, D3DTADDRESS_CLAMP = 3 };

enum D3DTEXTURESTAGESTATETYPE { D3DTSS_ALPHAOP = 4, D3DTSS_ALPHAARG1 = 5, D3DTSS_ALPHAARG2 = 6 };
enum D3DTEXTUREOP { D3DTOP_MODULATE = 4 };
#define D3DTA_CURRENT 0x00000001
#define D3DTA_TEXTURE 0x00000002

//=======================================
// ライト(SetLightに渡す光源の設定)
//=======================================
struct D3DLIGHT9
{
	D3DLIGHTTYPE Type;
	D3DCOLORVALUE Diffuse, Specular, Ambient;
	D3DVECTOR Position, Direction;
	float Range, Falloff, Attenuation0, Attenuation1, Attenuation2, Theta, Phi;
};

//=======================================
// ビューポート(描画領域。メンバ宣言のみで使用)
//=======================================
struct D3DVIEWPORT9
{
	DWORD X, Y, Width, Height;
	float MinZ, MaxZ;
};

//=======================================
// 矩形(Clearの対象領域)
//=======================================
struct D3DRECT
{
	LONG x1, y1, x2, y2;
};

//=======================================
// ディスプレイモード(GetAdapterDisplayModeの結果)
//=======================================
struct D3DDISPLAYMODE
{
	UINT Width, Height, RefreshRate;
	D3DFORMAT Format;
};

//=======================================
// デバイス生成パラメータ(CreateDeviceに渡す設定)
//=======================================
struct D3DPRESENT_PARAMETERS
{
	UINT BackBufferWidth, BackBufferHeight;
	D3DFORMAT BackBufferFormat;
	UINT BackBufferCount;
	DWORD MultiSampleType, MultiSampleQuality;
	D3DSWAPEFFECT SwapEffect;
	void* hDeviceWindow;
	BOOL Windowed, EnableAutoDepthStencil;
	D3DFORMAT AutoDepthStencilFormat;
	DWORD Flags;
	UINT FullScreen_RefreshRateInHz, PresentationInterval;
};

//=======================================
// テクスチャ(CPU側のRGBA8ピクセルを保持。GPUへの転送はプラットフォーム側が初回描画時に行う)
//=======================================
struct IDirect3DTexture9
{
	IDirect3DTexture9(int w, int h, std::vector<unsigned char>& rgba) : width(w), height(h) { pixels.swap(rgba); }
	~IDirect3DTexture9();
	IDirect3DTexture9(const IDirect3DTexture9&) = delete;
	IDirect3DTexture9& operator = (const IDirect3DTexture9&) = delete;

	unsigned long Release() { delete this; return 0; }

	int width, height;
	std::vector<unsigned char> pixels;	// RGBA8。行は上から下
	mutable unsigned int glHandle = 0;	// プラットフォーム側のテクスチャ番号(0は未転送)
};
typedef IDirect3DTexture9* LPDIRECT3DTEXTURE9;

//=======================================
// 頂点バッファ(確保したメモリをLockでそのまま返す)
//=======================================
struct IDirect3DVertexBuffer9
{
	explicit IDirect3DVertexBuffer9(UINT length) : m_pData(new unsigned char[length ? length : 1]()), m_length(length) {}
	~IDirect3DVertexBuffer9() { delete[] m_pData; }
	IDirect3DVertexBuffer9(const IDirect3DVertexBuffer9&) = delete;
	IDirect3DVertexBuffer9& operator = (const IDirect3DVertexBuffer9&) = delete;

	HRESULT Lock(UINT offset, UINT, void** ppbData, DWORD) { *ppbData = m_pData + offset; return S_OK; }
	HRESULT Unlock() { return S_OK; }
	unsigned long Release() { delete this; return 0; }
	const void* Data() const { return m_pData; }
	UINT Size() const { return m_length; }

private:
	unsigned char* m_pData;
	UINT m_length;
};
typedef IDirect3DVertexBuffer9* LPDIRECT3DVERTEXBUFFER9;

//=======================================
// インデックスバッファ(確保したメモリをLockでそのまま返す)
//=======================================
struct IDirect3DIndexBuffer9
{
	explicit IDirect3DIndexBuffer9(UINT length) : m_pData(new unsigned char[length ? length : 1]()), m_length(length) {}
	~IDirect3DIndexBuffer9() { delete[] m_pData; }
	IDirect3DIndexBuffer9(const IDirect3DIndexBuffer9&) = delete;
	IDirect3DIndexBuffer9& operator = (const IDirect3DIndexBuffer9&) = delete;

	HRESULT Lock(UINT offset, UINT, void** ppbData, DWORD) { *ppbData = m_pData + offset; return S_OK; }
	HRESULT Unlock() { return S_OK; }
	unsigned long Release() { delete this; return 0; }
	const void* Data() const { return m_pData; }
	UINT Size() const { return m_length; }

private:
	unsigned char* m_pData;
	UINT m_length;
};
typedef IDirect3DIndexBuffer9* LPDIRECT3DINDEXBUFFER9;

//=======================================
// 描画1回分の情報(Drawフックに渡す。頂点・インデックスはデバイスが保持するバッファを指す)
//=======================================
struct D3D9DrawCall
{
	static const UINT MAX_LIGHTS = 8;

	D3DPRIMITIVETYPE type;
	DWORD fvf;
	const void* pVertices;	// ストリーム先頭(オフセット加算済み)
	UINT vertexBytes;
	UINT stride;
	const void* pIndices;	// 16bit。非インデックス描画ではnullptr
	UINT startIndex;
	UINT startVertex;	// 非インデックス描画の開始頂点
	INT baseVertex;
	UINT primCount;
	D3DMATRIX world, view, proj;
	DWORD zEnable, cullMode, alphaBlend, srcBlend, destBlend;
	UINT width, height;	// バックバッファ(XYZRHWの座標系)
	const IDirect3DTexture9* pTexture;	// ステージ0。未設定はnullptr
	DWORD minFilter, magFilter, addressU, addressV;	// ステージ0のサンプラー
	DWORD alphaTest, alphaRef, alphaFunc;
	D3DMATERIAL9 material;
	DWORD lighting;	// D3DRS_LIGHTING
	UINT numLights;	// 有効なライトだけを詰めた数
	D3DLIGHT9 lights[MAX_LIGHTS];	// 平行光のみ。方向はワールド空間
};

//=======================================
// デバイスのフック(プラットフォーム側が差し込む。未設定なら何もしない)
//=======================================
struct D3D9Hooks
{
	void (*Clear)(DWORD flags, D3DCOLOR color, float z);
	void (*Present)();
	void (*Draw)(const D3D9DrawCall& call);
	bool (*DecodeImage)(const char* path, int& w, int& h, std::vector<unsigned char>& rgba);	// RGBA8へデコード
	void (*DeleteTexture)(unsigned int glHandle);

	static D3D9Hooks& Get()
	{
		static D3D9Hooks s_Hooks = {};
		return s_Hooks;
	}
};

inline IDirect3DTexture9::~IDirect3DTexture9()
{
	if (glHandle != 0 && D3D9Hooks::Get().DeleteTexture) D3D9Hooks::Get().DeleteTexture(glHandle);
}

//=======================================
// デバイス(描画は行わず成功を返す。行列とマテリアルだけ保存する)
// TODO: 実描画の方式(OpenGL/WebGL等)が決まったら、描画・状態設定と頂点/インデックスバッファの描画を実装する
//=======================================
struct IDirect3DDevice9
{
	IDirect3DDevice9()
	{
		for (int i = 0; i < 4; i++)
			for (int j = 0; j < 4; j++)
					m_mtxWorld.m[i][j] = m_mtxView.m[i][j] = m_mtxProj.m[i][j] = (i == j) ? 1.0f : 0.0f;

		// D3D9の既定値(使うものだけ)
		m_renderState[D3DRS_ZENABLE] = TRUE;
		m_renderState[D3DRS_CULLMODE] = D3DCULL_CCW;
		m_renderState[D3DRS_ALPHABLENDENABLE] = FALSE;
		m_renderState[D3DRS_SRCBLEND] = D3DBLEND_ONE;
		m_renderState[D3DRS_DESTBLEND] = D3DBLEND_ZERO;
		m_renderState[D3DRS_LIGHTING] = TRUE;
	}

	void SetBackBufferSize(UINT width, UINT height) { m_width = width; m_height = height; }

	HRESULT BeginScene() { return S_OK; }
	HRESULT EndScene() { return S_OK; }
	HRESULT Present(const void*, const void*, void*, const void*)
	{
		if (D3D9Hooks::Get().Present) D3D9Hooks::Get().Present();
		return S_OK;
	}
	HRESULT Clear(DWORD, const D3DRECT*, DWORD flags, D3DCOLOR color, float z, DWORD)
	{
		if (D3D9Hooks::Get().Clear) D3D9Hooks::Get().Clear(flags, color, z);
		return S_OK;
	}

	HRESULT SetRenderState(D3DRENDERSTATETYPE state, DWORD value)
	{
		if (static_cast<unsigned>(state) < RENDER_STATE_MAX) m_renderState[state] = value;
		return S_OK;
	}
	HRESULT SetSamplerState(DWORD stage, D3DSAMPLERSTATETYPE type, DWORD value)
	{
		// ステージ0のみ保持する
		if (stage == 0)
		{
			if (type == D3DSAMP_MINFILTER) m_minFilter = value;
			else if (type == D3DSAMP_MAGFILTER) m_magFilter = value;
			else if (type == D3DSAMP_ADDRESSU) m_addressU = value;
			else if (type == D3DSAMP_ADDRESSV) m_addressV = value;
		}
		return S_OK;
	}
	HRESULT SetTextureStageState(DWORD, D3DTEXTURESTAGESTATETYPE, DWORD) { return S_OK; }
	HRESULT SetTexture(DWORD stage, IDirect3DTexture9* pTexture)
	{
		if (stage == 0) m_pTexture = pTexture;
		return S_OK;
	}
	HRESULT SetStreamSource(UINT stream, IDirect3DVertexBuffer9* pVB, UINT offset, UINT stride)
	{
		if (stream == 0)
		{
			m_pVB = pVB;
			m_vbOffset = offset;
			m_vbStride = stride;
		}
		return S_OK;
	}
	HRESULT SetIndices(IDirect3DIndexBuffer9* pIB) { m_pIB = pIB; return S_OK; }
	HRESULT SetFVF(DWORD fvf) { m_fvf = fvf; return S_OK; }
	HRESULT SetLight(DWORD index, const D3DLIGHT9* pLight)
	{
		if (index < D3D9DrawCall::MAX_LIGHTS) m_lights[index] = *pLight;
		return S_OK;
	}
	HRESULT LightEnable(DWORD index, BOOL enable)
	{
		if (index < D3D9DrawCall::MAX_LIGHTS) m_lightEnabled[index] = enable != FALSE;
		return S_OK;
	}
	HRESULT DrawPrimitive(D3DPRIMITIVETYPE type, UINT startVertex, UINT primCount)
	{
		D3D9DrawCall call;
		if (BuildDrawCall(type, primCount, call))
		{
			call.startVertex = startVertex;
			D3D9Hooks::Get().Draw(call);
		}
		return S_OK;
	}
	HRESULT DrawIndexedPrimitive(D3DPRIMITIVETYPE type, INT baseVertex, UINT, UINT, UINT startIndex, UINT primCount)
	{
		D3D9DrawCall call;
		if (m_pIB && BuildDrawCall(type, primCount, call))
		{
			call.pIndices = m_pIB->Data();
			call.startIndex = startIndex;
			call.baseVertex = baseVertex;
			D3D9Hooks::Get().Draw(call);
		}
		return S_OK;
	}

	HRESULT SetTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX* pMatrix)
	{
		if (D3DMATRIX* p = Transform(state)) *p = *pMatrix;
		return S_OK;
	}
	HRESULT GetTransform(D3DTRANSFORMSTATETYPE state, D3DMATRIX* pMatrix)
	{
		if (D3DMATRIX* p = Transform(state)) *pMatrix = *p;
		return S_OK;
	}
	HRESULT SetMaterial(const D3DMATERIAL9* pMaterial) { m_material = *pMaterial; return S_OK; }
	HRESULT GetMaterial(D3DMATERIAL9* pMaterial) { *pMaterial = m_material; return S_OK; }

	HRESULT CreateVertexBuffer(UINT length, DWORD, DWORD, D3DPOOL, IDirect3DVertexBuffer9** ppVertexBuffer, void*)
	{
		*ppVertexBuffer = new IDirect3DVertexBuffer9(length);
		return S_OK;
	}
	HRESULT CreateIndexBuffer(UINT length, DWORD, D3DFORMAT, D3DPOOL, IDirect3DIndexBuffer9** ppIndexBuffer, void*)
	{
		*ppIndexBuffer = new IDirect3DIndexBuffer9(length);
		return S_OK;
	}

	unsigned long Release() { delete this; return 0; }

private:
	// 描画フックが未設定、またはバッファ未設定・primCount0以下のときはfalse
	bool BuildDrawCall(D3DPRIMITIVETYPE type, UINT primCount, D3D9DrawCall& call) const
	{
		if (!D3D9Hooks::Get().Draw || !m_pVB || static_cast<INT>(primCount) <= 0) return false;
		call = D3D9DrawCall();
		call.type = type;
		call.fvf = m_fvf;
		call.pVertices = static_cast<const unsigned char*>(m_pVB->Data()) + m_vbOffset;
		call.vertexBytes = m_pVB->Size() - m_vbOffset;
		call.stride = m_vbStride;
		call.primCount = primCount;
		call.world = m_mtxWorld;
		call.view = m_mtxView;
		call.proj = m_mtxProj;
		call.zEnable = m_renderState[D3DRS_ZENABLE];
		call.cullMode = m_renderState[D3DRS_CULLMODE];
		call.alphaBlend = m_renderState[D3DRS_ALPHABLENDENABLE];
		call.srcBlend = m_renderState[D3DRS_SRCBLEND];
		call.destBlend = m_renderState[D3DRS_DESTBLEND];
		call.width = m_width;
		call.height = m_height;
		call.pTexture = m_pTexture;
		call.minFilter = m_minFilter;
		call.magFilter = m_magFilter;
		call.addressU = m_addressU;
		call.addressV = m_addressV;
		call.alphaTest = m_renderState[D3DRS_ALPHATESTENABLE];
		call.alphaRef = m_renderState[D3DRS_ALPHAREF];
		call.alphaFunc = m_renderState[D3DRS_ALPHAFUNC];
		call.material = m_material;
		call.lighting = m_renderState[D3DRS_LIGHTING];
		call.numLights = 0;
		for (UINT i = 0; i < D3D9DrawCall::MAX_LIGHTS; i++)
		{
			if (m_lightEnabled[i]) call.lights[call.numLights++] = m_lights[i];
		}
		return true;
	}

	// ワールド・ビュー・プロジェクション以外は保存しない
	D3DMATRIX* Transform(D3DTRANSFORMSTATETYPE state)
	{
		return state == D3DTS_WORLD ? &m_mtxWorld : state == D3DTS_VIEW ? &m_mtxView : state == D3DTS_PROJECTION ? &m_mtxProj : nullptr;
	}

	static const unsigned RENDER_STATE_MAX = 256;	// D3DRENDERSTATETYPEの最大値は171

	D3DMATRIX m_mtxWorld, m_mtxView, m_mtxProj;
	D3DMATERIAL9 m_material = {};
	D3DLIGHT9 m_lights[D3D9DrawCall::MAX_LIGHTS] = {};
	bool m_lightEnabled[D3D9DrawCall::MAX_LIGHTS] = {};
	DWORD m_renderState[RENDER_STATE_MAX] = {};
	IDirect3DVertexBuffer9* m_pVB = nullptr;
	UINT m_vbOffset = 0, m_vbStride = 0;
	IDirect3DIndexBuffer9* m_pIB = nullptr;
	DWORD m_fvf = 0;
	UINT m_width = 0, m_height = 0;
	IDirect3DTexture9* m_pTexture = nullptr;
	DWORD m_minFilter = D3DTEXF_POINT, m_magFilter = D3DTEXF_POINT;	// D3D9の既定値
	DWORD m_addressU = D3DTADDRESS_WRAP, m_addressV = D3DTADDRESS_WRAP;
};
typedef IDirect3DDevice9* LPDIRECT3DDEVICE9;

//=======================================
// Direct3Dオブジェクト(ディスプレイモード取得とデバイス生成)
//=======================================
struct IDirect3D9
{
	HRESULT GetAdapterDisplayMode(UINT, D3DDISPLAYMODE* pMode)
	{
		pMode->Width = 1920;
		pMode->Height = 1080;
		pMode->RefreshRate = 60;
		pMode->Format = D3DFMT_X8R8G8B8;
		return S_OK;
	}
	HRESULT CreateDevice(UINT, D3DDEVTYPE, void*, DWORD, D3DPRESENT_PARAMETERS* pParams, IDirect3DDevice9** ppDevice)
	{
		*ppDevice = new IDirect3DDevice9;
		(*ppDevice)->SetBackBufferSize(pParams->BackBufferWidth, pParams->BackBufferHeight);
		return S_OK;
	}
	unsigned long Release() { delete this; return 0; }
};
typedef IDirect3D9* LPDIRECT3D9;

//=======================================
// Direct3Dオブジェクトの生成
//=======================================
inline IDirect3D9* Direct3DCreate9(UINT) { return new IDirect3D9; }

#endif
