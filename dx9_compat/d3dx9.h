//===================================================
//
// DirectX9互換ヘッダー(SDK非依存・使う型を順次追加。D3D9本体はd3d9.hに依存)
// Author : Claude Code
//
//===================================================
#ifndef _DX9_COMPAT_D3DX9_H_
#define _DX9_COMPAT_D3DX9_H_

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>
#include "d3d9.h"
#include "xfile.h"

//=======================================
// 3次元ベクトル(位置・向き・サイズ)
//=======================================
struct D3DXVECTOR3 : public D3DVECTOR
{
	D3DXVECTOR3() {}	//実d3dx9と同じく未初期化
	D3DXVECTOR3(FLOAT fx, FLOAT fy, FLOAT fz) { x = fx; y = fy; z = fz; }

	D3DXVECTOR3& operator += (const D3DXVECTOR3& v) { x += v.x; y += v.y; z += v.z; return *this; }
	D3DXVECTOR3& operator -= (const D3DXVECTOR3& v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
	D3DXVECTOR3& operator *= (FLOAT f) { x *= f; y *= f; z *= f; return *this; }
	D3DXVECTOR3& operator /= (FLOAT f) { x /= f; y /= f; z /= f; return *this; }

	D3DXVECTOR3 operator + () const { return *this; }
	D3DXVECTOR3 operator - () const { return D3DXVECTOR3(-x, -y, -z); }

	D3DXVECTOR3 operator + (const D3DXVECTOR3& v) const { return D3DXVECTOR3(x + v.x, y + v.y, z + v.z); }
	D3DXVECTOR3 operator - (const D3DXVECTOR3& v) const { return D3DXVECTOR3(x - v.x, y - v.y, z - v.z); }
	D3DXVECTOR3 operator * (FLOAT f) const { return D3DXVECTOR3(x * f, y * f, z * f); }
	D3DXVECTOR3 operator / (FLOAT f) const { return D3DXVECTOR3(x / f, y / f, z / f); }

	friend D3DXVECTOR3 operator * (FLOAT f, const D3DXVECTOR3& v) { return D3DXVECTOR3(f * v.x, f * v.y, f * v.z); }

	bool operator == (const D3DXVECTOR3& v) const { return x == v.x && y == v.y && z == v.z; }
	bool operator != (const D3DXVECTOR3& v) const { return !(*this == v); }
};

//=======================================
// 円周率と度からラジアンへの変換(角度計算用)
//=======================================
#define D3DX_PI (3.14159265358979323846f)
#define D3DXToRadian(degree) ((degree) * (D3DX_PI / 180.0f))

//=======================================
// 2次元ベクトル(テクスチャ座標)
//=======================================
struct D3DXVECTOR2
{
	FLOAT x, y;

	D3DXVECTOR2() {}
	D3DXVECTOR2(FLOAT fx, FLOAT fy) : x(fx), y(fy) {}
};

//=======================================
// 4次元ベクトル(影用のライト方向)
//=======================================
struct D3DXVECTOR4
{
	FLOAT x, y, z, w;

	D3DXVECTOR4() {}
	D3DXVECTOR4(FLOAT fx, FLOAT fy, FLOAT fz, FLOAT fw) : x(fx), y(fy), z(fz), w(fw) {}
	D3DXVECTOR4(const D3DXVECTOR3& xyz, FLOAT fw) : x(xyz.x), y(xyz.y), z(xyz.z), w(fw) {}
};

//=======================================
// 平面(ax + by + cz + d = 0、影の投影面)
//=======================================
struct D3DXPLANE
{
	FLOAT a, b, c, d;

	D3DXPLANE() {}
	D3DXPLANE(FLOAT fa, FLOAT fb, FLOAT fc, FLOAT fd) : a(fa), b(fb), c(fc), d(fd) {}
};

//=======================================
// 4x4行列(ワールド・ビュー・プロジェクション。行ベクトル・行優先)
//=======================================
struct D3DXMATRIX : public D3DMATRIX
{
	D3DXMATRIX() {}
};

//=======================================
// 色(各成分0.0～1.0。0xAARRGGBBおよびD3DCOLORVALUEとの相互変換あり)
// 実SDKのDWORD変換と同等にunsigned intで受け渡す
//=======================================
struct D3DXCOLOR
{
	FLOAT r, g, b, a;

	D3DXCOLOR() {}
	D3DXCOLOR(FLOAT fr, FLOAT fg, FLOAT fb, FLOAT fa) : r(fr), g(fg), b(fb), a(fa) {}
	D3DXCOLOR(unsigned int argb)
		: r(((argb >> 16) & 0xff) / 255.0f), g(((argb >> 8) & 0xff) / 255.0f),
		  b((argb & 0xff) / 255.0f), a(((argb >> 24) & 0xff) / 255.0f) {}
	D3DXCOLOR(const D3DCOLORVALUE& c) : r(c.r), g(c.g), b(c.b), a(c.a) {}

	operator D3DCOLORVALUE() const { D3DCOLORVALUE c = { r, g, b, a }; return c; }
	operator unsigned int() const { return (Pack(a) << 24) | (Pack(r) << 16) | (Pack(g) << 8) | Pack(b); }

private:
	static unsigned int Pack(FLOAT f) { return f <= 0.0f ? 0 : f >= 1.0f ? 255 : (unsigned int)(f * 255.0f + 0.5f); }
};

//=======================================
// 行列の初期化(単位行列にする)
//=======================================
inline D3DXMATRIX* D3DXMatrixIdentity(D3DXMATRIX* pOut)
{
	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 4; j++)
			pOut->m[i][j] = (i == j) ? 1.0f : 0.0f;
	return pOut;
}

//=======================================
// 行列の乗算(ワールド行列の合成。pOutが入力と同一でも可)
//=======================================
inline D3DXMATRIX* D3DXMatrixMultiply(D3DXMATRIX* pOut, const D3DXMATRIX* pM1, const D3DXMATRIX* pM2)
{
	D3DXMATRIX t;
	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 4; j++)
			t.m[i][j] = pM1->m[i][0] * pM2->m[0][j] + pM1->m[i][1] * pM2->m[1][j]
			          + pM1->m[i][2] * pM2->m[2][j] + pM1->m[i][3] * pM2->m[3][j];
	*pOut = t;
	return pOut;
}

//=======================================
// 平行移動行列の作成
//=======================================
inline D3DXMATRIX* D3DXMatrixTranslation(D3DXMATRIX* pOut, FLOAT x, FLOAT y, FLOAT z)
{
	D3DXMatrixIdentity(pOut);
	pOut->_41 = x; pOut->_42 = y; pOut->_43 = z;
	return pOut;
}

//=======================================
// 回転行列の作成(y・x・z軸の順に回転)
//=======================================
inline D3DXMATRIX* D3DXMatrixRotationYawPitchRoll(D3DXMATRIX* pOut, FLOAT Yaw, FLOAT Pitch, FLOAT Roll)
{
	FLOAT sy = sinf(Yaw), cy = cosf(Yaw);
	FLOAT sp = sinf(Pitch), cp = cosf(Pitch);
	FLOAT sr = sinf(Roll), cr = cosf(Roll);
	D3DXMatrixIdentity(pOut);
	pOut->_11 = cr * cy + sr * sp * sy;
	pOut->_12 = sr * cp;
	pOut->_13 = -cr * sy + sr * sp * cy;
	pOut->_21 = -sr * cy + cr * sp * sy;
	pOut->_22 = cr * cp;
	pOut->_23 = sr * sy + cr * sp * cy;
	pOut->_31 = cp * sy;
	pOut->_32 = -sp;
	pOut->_33 = cp * cy;
	return pOut;
}

//=======================================
// ベクトルの内積
//=======================================
inline FLOAT D3DXVec3Dot(const D3DXVECTOR3* pV1, const D3DXVECTOR3* pV2)
{
	return pV1->x * pV2->x + pV1->y * pV2->y + pV1->z * pV2->z;
}

//=======================================
// ベクトルの外積(左手系。pOutが入力と同一でも可)
//=======================================
inline D3DXVECTOR3* D3DXVec3Cross(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV1, const D3DXVECTOR3* pV2)
{
	D3DXVECTOR3 t(pV1->y * pV2->z - pV1->z * pV2->y,
	              pV1->z * pV2->x - pV1->x * pV2->z,
	              pV1->x * pV2->y - pV1->y * pV2->x);
	*pOut = t;
	return pOut;
}

//=======================================
// ベクトルの正規化(長さ0のときは0ベクトル)
//=======================================
inline D3DXVECTOR3* D3DXVec3Normalize(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV)
{
	FLOAT len = sqrtf(D3DXVec3Dot(pV, pV));
	*pOut = (len > 0.0f) ? D3DXVECTOR3(pV->x / len, pV->y / len, pV->z / len) : D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	return pOut;
}

//=======================================
// 座標を行列で変換(wで割る)
//=======================================
inline D3DXVECTOR3* D3DXVec3TransformCoord(D3DXVECTOR3* pOut, const D3DXVECTOR3* pV, const D3DXMATRIX* pM)
{
	FLOAT x = pV->x * pM->_11 + pV->y * pM->_21 + pV->z * pM->_31 + pM->_41;
	FLOAT y = pV->x * pM->_12 + pV->y * pM->_22 + pV->z * pM->_32 + pM->_42;
	FLOAT z = pV->x * pM->_13 + pV->y * pM->_23 + pV->z * pM->_33 + pM->_43;
	FLOAT w = pV->x * pM->_14 + pV->y * pM->_24 + pV->z * pM->_34 + pM->_44;
	*pOut = D3DXVECTOR3(x / w, y / w, z / w);
	return pOut;
}

//=======================================
// ビュー行列の作成(カメラ用・左手系)
//=======================================
inline D3DXMATRIX* D3DXMatrixLookAtLH(D3DXMATRIX* pOut, const D3DXVECTOR3* pEye, const D3DXVECTOR3* pAt, const D3DXVECTOR3* pUp)
{
	D3DXVECTOR3 zaxis = *pAt - *pEye, xaxis, yaxis;
	D3DXVec3Normalize(&zaxis, &zaxis);
	D3DXVec3Cross(&xaxis, pUp, &zaxis);
	D3DXVec3Normalize(&xaxis, &xaxis);
	D3DXVec3Cross(&yaxis, &zaxis, &xaxis);
	D3DXMatrixIdentity(pOut);
	pOut->_11 = xaxis.x; pOut->_12 = yaxis.x; pOut->_13 = zaxis.x;
	pOut->_21 = xaxis.y; pOut->_22 = yaxis.y; pOut->_23 = zaxis.y;
	pOut->_31 = xaxis.z; pOut->_32 = yaxis.z; pOut->_33 = zaxis.z;
	pOut->_41 = -D3DXVec3Dot(&xaxis, pEye);
	pOut->_42 = -D3DXVec3Dot(&yaxis, pEye);
	pOut->_43 = -D3DXVec3Dot(&zaxis, pEye);
	return pOut;
}

//=======================================
// プロジェクション行列の作成(透視投影・左手系・zは0～1)
//=======================================
inline D3DXMATRIX* D3DXMatrixPerspectiveFovLH(D3DXMATRIX* pOut, FLOAT fovY, FLOAT Aspect, FLOAT zn, FLOAT zf)
{
	FLOAT yScale = 1.0f / tanf(fovY / 2.0f);
	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 4; j++)
			pOut->m[i][j] = 0.0f;
	pOut->_11 = yScale / Aspect;
	pOut->_22 = yScale;
	pOut->_33 = zf / (zf - zn);
	pOut->_34 = 1.0f;
	pOut->_43 = -zn * zf / (zf - zn);
	return pOut;
}

//=======================================
// 逆行列の作成(特異行列ならNULLを返す。pDeterminantはNULL可)
//=======================================
inline D3DXMATRIX* D3DXMatrixInverse(D3DXMATRIX* pOut, FLOAT* pDeterminant, const D3DXMATRIX* pM)
{
	double a[16], inv[16];
	for (int i = 0; i < 16; i++) a[i] = (&pM->_11)[i];

	inv[0]  =  a[5]*a[10]*a[15] - a[5]*a[11]*a[14] - a[9]*a[6]*a[15] + a[9]*a[7]*a[14] + a[13]*a[6]*a[11] - a[13]*a[7]*a[10];
	inv[4]  = -a[4]*a[10]*a[15] + a[4]*a[11]*a[14] + a[8]*a[6]*a[15] - a[8]*a[7]*a[14] - a[12]*a[6]*a[11] + a[12]*a[7]*a[10];
	inv[8]  =  a[4]*a[9]*a[15]  - a[4]*a[11]*a[13] - a[8]*a[5]*a[15] + a[8]*a[7]*a[13] + a[12]*a[5]*a[11] - a[12]*a[7]*a[9];
	inv[12] = -a[4]*a[9]*a[14]  + a[4]*a[10]*a[13] + a[8]*a[5]*a[14] - a[8]*a[6]*a[13] - a[12]*a[5]*a[10] + a[12]*a[6]*a[9];
	inv[1]  = -a[1]*a[10]*a[15] + a[1]*a[11]*a[14] + a[9]*a[2]*a[15] - a[9]*a[3]*a[14] - a[13]*a[2]*a[11] + a[13]*a[3]*a[10];
	inv[5]  =  a[0]*a[10]*a[15] - a[0]*a[11]*a[14] - a[8]*a[2]*a[15] + a[8]*a[3]*a[14] + a[12]*a[2]*a[11] - a[12]*a[3]*a[10];
	inv[9]  = -a[0]*a[9]*a[15]  + a[0]*a[11]*a[13] + a[8]*a[1]*a[15] - a[8]*a[3]*a[13] - a[12]*a[1]*a[11] + a[12]*a[3]*a[9];
	inv[13] =  a[0]*a[9]*a[14]  - a[0]*a[10]*a[13] - a[8]*a[1]*a[14] + a[8]*a[2]*a[13] + a[12]*a[1]*a[10] - a[12]*a[2]*a[9];
	inv[2]  =  a[1]*a[6]*a[15]  - a[1]*a[7]*a[14]  - a[5]*a[2]*a[15] + a[5]*a[3]*a[14] + a[13]*a[2]*a[7]  - a[13]*a[3]*a[6];
	inv[6]  = -a[0]*a[6]*a[15]  + a[0]*a[7]*a[14]  + a[4]*a[2]*a[15] - a[4]*a[3]*a[14] - a[12]*a[2]*a[7]  + a[12]*a[3]*a[6];
	inv[10] =  a[0]*a[5]*a[15]  - a[0]*a[7]*a[13]  - a[4]*a[1]*a[15] + a[4]*a[3]*a[13] + a[12]*a[1]*a[7]  - a[12]*a[3]*a[5];
	inv[14] = -a[0]*a[5]*a[14]  + a[0]*a[6]*a[13]  + a[4]*a[1]*a[14] - a[4]*a[2]*a[13] - a[12]*a[1]*a[6]  + a[12]*a[2]*a[5];
	inv[3]  = -a[1]*a[6]*a[11]  + a[1]*a[7]*a[10]  + a[5]*a[2]*a[11] - a[5]*a[3]*a[10] - a[9]*a[2]*a[7]   + a[9]*a[3]*a[6];
	inv[7]  =  a[0]*a[6]*a[11]  - a[0]*a[7]*a[10]  - a[4]*a[2]*a[11] + a[4]*a[3]*a[10] + a[8]*a[2]*a[7]   - a[8]*a[3]*a[6];
	inv[11] = -a[0]*a[5]*a[11]  + a[0]*a[7]*a[9]   + a[4]*a[1]*a[11] - a[4]*a[3]*a[9]  - a[8]*a[1]*a[7]   + a[8]*a[3]*a[5];
	inv[15] =  a[0]*a[5]*a[10]  - a[0]*a[6]*a[9]   - a[4]*a[1]*a[10] + a[4]*a[2]*a[9]  + a[8]*a[1]*a[6]   - a[8]*a[2]*a[5];

	double det = a[0]*inv[0] + a[1]*inv[4] + a[2]*inv[8] + a[3]*inv[12];
	if (det == 0.0) return NULL;
	if (pDeterminant) *pDeterminant = (FLOAT)det;
	for (int i = 0; i < 16; i++) (&pOut->_11)[i] = (FLOAT)(inv[i] / det);
	return pOut;
}

//=======================================
// 点と法線から平面を作成
//=======================================
inline D3DXPLANE* D3DXPlaneFromPointNormal(D3DXPLANE* pOut, const D3DXVECTOR3* pPoint, const D3DXVECTOR3* pNormal)
{
	*pOut = D3DXPLANE(pNormal->x, pNormal->y, pNormal->z, -D3DXVec3Dot(pPoint, pNormal));
	return pOut;
}

//=======================================
// 影行列の作成(平面に投影。Light.w = 0で平行光源)
//=======================================
inline D3DXMATRIX* D3DXMatrixShadow(D3DXMATRIX* pOut, const D3DXVECTOR4* pLight, const D3DXPLANE* pPlane)
{
	FLOAT len = sqrtf(pPlane->a * pPlane->a + pPlane->b * pPlane->b + pPlane->c * pPlane->c);
	FLOAT a = pPlane->a, b = pPlane->b, c = pPlane->c, d = pPlane->d;
	if (len > 0.0f) { a /= len; b /= len; c /= len; d /= len; }

	const FLOAT x = pLight->x, y = pLight->y, z = pLight->z, w = pLight->w;
	const FLOAT dot = a * x + b * y + c * z + d * w;
	pOut->_11 = -a * x + dot; pOut->_12 = -a * y;       pOut->_13 = -a * z;       pOut->_14 = -a * w;
	pOut->_21 = -b * x;       pOut->_22 = -b * y + dot; pOut->_23 = -b * z;       pOut->_24 = -b * w;
	pOut->_31 = -c * x;       pOut->_32 = -c * y;       pOut->_33 = -c * z + dot; pOut->_34 = -c * w;
	pOut->_41 = -d * x;       pOut->_42 = -d * y;       pOut->_43 = -d * z;       pOut->_44 = -d * w + dot;
	return pOut;
}

//=======================================
// 汎用バッファ(メッシュのマテリアル配列の入れ物。確保したメモリをそのまま返す)
//=======================================
struct ID3DXBuffer
{
	explicit ID3DXBuffer(size_t size) : m_data(size, 0) {}

	void* GetBufferPointer() { return m_data.empty() ? nullptr : &m_data[0]; }
	DWORD GetBufferSize() { return static_cast<DWORD>(m_data.size()); }
	unsigned long Release() { delete this; return 0; }

private:
	std::vector<unsigned char> m_data;
};
typedef ID3DXBuffer* LPD3DXBUFFER;

//=======================================
// メッシュ(頂点・インデックスのバッファと材質ごとの描画範囲を保持。DrawSubsetとReleaseのみ)
// deviceがnullptrまたは頂点が無ければ、DrawSubsetは何も描かない
//=======================================
struct ID3DXMesh
{
	ID3DXMesh() {}
	ID3DXMesh(LPDIRECT3DDEVICE9 pDevice, const XFileMesh& src)
		: m_pDevice(pDevice), m_numVertices(static_cast<UINT>(src.vertices.size() / 6)),
		  m_subsetStart(src.subsetStart), m_subsetTriangles(src.subsetTriangles)
	{
		if (pDevice == nullptr || src.vertices.empty() || src.indices.empty()) return;

		void* p = nullptr;
		const UINT vbBytes = static_cast<UINT>(src.vertices.size() * sizeof(float));
		pDevice->CreateVertexBuffer(vbBytes, D3DUSAGE_WRITEONLY, FVF, D3DPOOL_MANAGED, &m_pVB, nullptr);
		m_pVB->Lock(0, vbBytes, &p, 0);
		std::memcpy(p, &src.vertices[0], vbBytes);
		m_pVB->Unlock();

		const UINT ibBytes = static_cast<UINT>(src.indices.size() * sizeof(unsigned short));
		pDevice->CreateIndexBuffer(ibBytes, D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_MANAGED, &m_pIB, nullptr);
		m_pIB->Lock(0, ibBytes, &p, 0);
		std::memcpy(p, &src.indices[0], ibBytes);
		m_pIB->Unlock();
	}
	~ID3DXMesh()
	{
		if (m_pVB) m_pVB->Release();
		if (m_pIB) m_pIB->Release();
	}
	ID3DXMesh(const ID3DXMesh&) = delete;
	ID3DXMesh& operator = (const ID3DXMesh&) = delete;

	HRESULT DrawSubset(DWORD attrib)
	{
		if (m_pVB == nullptr || attrib >= m_subsetTriangles.size() || m_subsetTriangles[attrib] == 0) return S_OK;
		m_pDevice->SetStreamSource(0, m_pVB, 0, VERTEX_STRIDE);
		m_pDevice->SetIndices(m_pIB);
		m_pDevice->SetFVF(FVF);
		return m_pDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, m_numVertices, m_subsetStart[attrib], m_subsetTriangles[attrib]);
	}
	unsigned long Release() { delete this; return 0; }

private:
	static const DWORD FVF = D3DFVF_XYZ | D3DFVF_NORMAL;
	static const UINT VERTEX_STRIDE = 24;	// 位置+法線

	LPDIRECT3DDEVICE9 m_pDevice = nullptr;
	IDirect3DVertexBuffer9* m_pVB = nullptr;
	IDirect3DIndexBuffer9* m_pIB = nullptr;
	UINT m_numVertices = 0;
	std::vector<unsigned> m_subsetStart, m_subsetTriangles;
};
typedef ID3DXMesh* LPD3DXMESH;

//=======================================
// メッシュのマテリアル(pTextureFilenameは未使用)
//=======================================
struct D3DXMATERIAL
{
	D3DMATERIAL9 MatD3D;
	char* pTextureFilename;
};

//=======================================
// メッシュ生成オプション(システムメモリに作成)
//=======================================
#define D3DXMESH_SYSTEMMEM 0x0100

//=======================================
// Xファイルからメッシュを読込(パスの\\は/に直して開く)
// 失敗時はE_FAILと警告を返すが、呼び出し側がnullを直接使うため、材質0個の空メッシュと空バッファを返す
//=======================================
inline HRESULT D3DXLoadMeshFromX(const char* pPath, DWORD, LPDIRECT3DDEVICE9 pDevice, LPD3DXBUFFER* ppAdjacency, LPD3DXBUFFER* ppMaterials,
	void*, DWORD* pNumMaterials, LPD3DXMESH* ppMesh)
{
	XFileMesh src;
	bool bLoaded = false;
	if (pPath != nullptr)
	{
		std::string path(pPath);
		for (size_t i = 0; i < path.size(); i++)
		{
			if (path[i] == '\\') path[i] = '/';
		}
		bLoaded = XFileParser::Load(path.c_str(), src);
	}
	if (!bLoaded)
	{
		std::fprintf(stderr, "x file load failed: %s\n", pPath ? pPath : "(null)");
		src = XFileMesh();
	}

	const size_t numMat = src.materials.size();
	ID3DXBuffer* pMatBuffer = new ID3DXBuffer(numMat * sizeof(D3DXMATERIAL));
	D3DXMATERIAL* pMat = static_cast<D3DXMATERIAL*>(pMatBuffer->GetBufferPointer());
	for (size_t i = 0; i < numMat; i++)
	{
		const XFileMaterial& m = src.materials[i];
		D3DMATERIAL9& d = pMat[i].MatD3D;
		const D3DCOLORVALUE diffuse = { m.diffuse[0], m.diffuse[1], m.diffuse[2], m.diffuse[3] };
		const D3DCOLORVALUE specular = { m.specular[0], m.specular[1], m.specular[2], 1.0f };
		const D3DCOLORVALUE emissive = { m.emissive[0], m.emissive[1], m.emissive[2], 1.0f };
		d.Diffuse = d.Ambient = diffuse;	// D3DXはAmbientにDiffuseを入れる
		d.Specular = specular;
		d.Emissive = emissive;
		d.Power = m.power;
		pMat[i].pTextureFilename = nullptr;
	}

	if (ppAdjacency) *ppAdjacency = new ID3DXBuffer(0);
	if (ppMaterials) *ppMaterials = pMatBuffer;
	else pMatBuffer->Release();
	if (pNumMaterials) *pNumMaterials = static_cast<DWORD>(numMat);
	if (ppMesh) *ppMesh = new ID3DXMesh(pDevice, src);
	return bLoaded ? S_OK : E_FAIL;
}

// char以外の文字列は未対応(空メッシュで失敗)
template <class CHAR_T>
inline HRESULT D3DXLoadMeshFromX(const CHAR_T*, DWORD flags, LPDIRECT3DDEVICE9 pDevice, LPD3DXBUFFER* ppAdjacency, LPD3DXBUFFER* ppMaterials,
	void* pEffect, DWORD* pNumMaterials, LPD3DXMESH* ppMesh)
{
	return D3DXLoadMeshFromX(static_cast<const char*>(nullptr), flags, pDevice, ppAdjacency, ppMaterials, pEffect, pNumMaterials, ppMesh);
}

//=======================================
// 画像ファイルからテクスチャを生成(char版のみ。デコードはD3D9Hooks::DecodeImageに任せる)
// 同じパスの失敗は呼び出し側が毎フレーム再試行するため、警告は1回だけ出す
//=======================================
inline HRESULT D3DXCreateTextureFromFile(LPDIRECT3DDEVICE9, const char* pPath, LPDIRECT3DTEXTURE9* ppTexture)
{
	if (ppTexture) *ppTexture = nullptr;

	int w = 0, h = 0;
	std::vector<unsigned char> rgba;
	if (pPath == nullptr || !D3D9Hooks::Get().DecodeImage || !D3D9Hooks::Get().DecodeImage(pPath, w, h, rgba))
	{
		static std::set<std::string> s_warned;
		if (pPath != nullptr && s_warned.insert(pPath).second)
		{
			std::fprintf(stderr, "texture load failed: %s\n", pPath);
		}
		return E_FAIL;
	}

	if (ppTexture) *ppTexture = new IDirect3DTexture9(w, h, rgba);
	return S_OK;
}

// wchar_t版は未対応(常に失敗)
template <class CHAR_T>
inline HRESULT D3DXCreateTextureFromFile(LPDIRECT3DDEVICE9, const CHAR_T*, LPDIRECT3DTEXTURE9* ppTexture)
{
	if (ppTexture) *ppTexture = nullptr;
	return E_FAIL;
}

//=======================================
// フォント(文字描画と解放のみ。RECTはwin32.hのtagRECTを前方宣言で受ける)(仮実装:中身は空)
// TODO: 描画の方式が決まったら、フォントの文字描画を実装する
//=======================================
struct tagRECT;
struct ID3DXFont
{
	template <class CHAR_T>
	int DrawText(void*, const CHAR_T*, int, tagRECT*, DWORD, D3DCOLOR) { return 0; }
	unsigned long Release() { return 0; }
};
typedef ID3DXFont* LPD3DXFONT;

//=======================================
// フォントを生成(仮実装)
//=======================================
template <class CHAR_T>
inline HRESULT D3DXCreateFont(LPDIRECT3DDEVICE9, int, unsigned int, unsigned int, unsigned int, int, DWORD, DWORD, DWORD, DWORD,
	const CHAR_T*, LPD3DXFONT* ppFont)
{
	if (ppFont) *ppFont = nullptr;
	return E_FAIL;
}

#endif
