//===================================================
//
// オブジェクトXの処理
// Author:Teruto Sato
//
//===================================================

//------------------------
// インクルード
//------------------------
#include "objectX.h"
#include "object.h"
#include "application.h"
#include "renderer.h"

//========================
// コンストラクタ
//========================
CObjectX::CObjectX() : CObjectX(0)
{
}

CObjectX::CObjectX(int nPriority) : CObject(nPriority)
{
	//モデル
	m_pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);	//位置の設定
	m_rot = D3DXVECTOR3(0.0f, 0.0f, 0.0f);	//向きの設定
}

//========================
// デストラクタ
//========================
CObjectX::~CObjectX()
{

}

//========================
// 初期化
//========================
HRESULT CObjectX::Init(D3DXVECTOR3 pos)
{
	return S_OK;
}

//========================
// 終了
//========================
void CObjectX::Uninit()
{
	//-----------------------
	// メッシュの破棄
	//-----------------------
	if (m_pMesh != nullptr)
	{
		m_pMesh->Release();
		m_pMesh = nullptr;
	}

	//-----------------------
	// マテリアルの破壊
	//-----------------------
	if (m_pBuffMat != nullptr)
	{
		m_pBuffMat->Release();
		m_pBuffMat = nullptr;
	}
}

//========================
// 更新
//========================
void CObjectX::Update()
{

}

//========================
// 描画
//========================
void CObjectX::Draw()
{
	LPDIRECT3DDEVICE9 pDevice = CApplication::GetRenderer()->GetDevice();	//デバイスの取得

	D3DXMATRIX mtxRot, mtxTrans;	//計算用マトリックス

	D3DMATERIAL9 matDef;	//現在のマテリアル保存用

	D3DXMATERIAL *pMat;		//マテリアルデータへのポインタ

	//モデルのワールドマトリックスの初期化
	D3DXMatrixIdentity(&m_mtxWorld);

	//モデルの向きを反映
	D3DXMatrixRotationYawPitchRoll(&mtxRot, m_rot.y, m_rot.x, m_rot.z);
	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxRot);

	//モデルの位置を反映
	D3DXMatrixTranslation(&mtxTrans, m_pos.x, m_pos.y, m_pos.z);
	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxTrans);

	//ワールドマトリックスの設定
	pDevice->SetTransform(D3DTS_WORLD, &m_mtxWorld);

	//現在のマテリアルを保持
	pDevice->GetMaterial(&matDef);

	//マテリアルデータへのポインタを取得
	pMat = (D3DXMATERIAL*)m_pBuffMat->GetBufferPointer();

	for (int nCntMat = 0; nCntMat < (int)m_nNumMat; nCntMat++)
	{
		//マテリアルの設定
		pDevice->SetMaterial(&pMat[nCntMat].MatD3D);

		//プレイヤーパーツの描画
		m_pMesh->DrawSubset(nCntMat);
	}

	//保持しているマテリアルを戻す
	pDevice->SetMaterial(&matDef);
}

//===========================
// 位置の設定
//===========================
void CObjectX::SetPos(D3DXVECTOR3 pos)
{
	m_pos = pos;
}

//===========================
// 向きの設定
//===========================
void CObjectX::SetRot(D3DXVECTOR3 rot)
{
	m_rot = rot;
}

//===========================
// Xファイルの名前を設定
//===========================
void CObjectX::SetFireName(LPCTSTR text)
{
	m_name = text;

	//-----------------------
	// デバイスの取得
	//-----------------------
	LPDIRECT3DDEVICE9 pDevice = CApplication::GetRenderer()->GetDevice();

	//-----------------------
	// Xファイルの読み込み
	//-----------------------
	D3DXLoadMeshFromX(m_name,
		D3DXMESH_SYSTEMMEM,
		pDevice,
		NULL,
		&m_pBuffMat,
		NULL,
		&m_nNumMat,
		&m_pMesh);
}

//===========================
// 位置の取得
//===========================
D3DXVECTOR3 CObjectX::GetPosition()
{
	return m_pos;
}

//===========================
// 幅の取得
//===========================
float CObjectX::GetWidth()
{
	return 0.0f;
}

//===========================
// 高さの取得
//===========================
float CObjectX::GetHeight()
{
	return 0.0f;
}