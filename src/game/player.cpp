//=============================================================
//
// プレイヤーの処理
// Author:Teruto Sato
// Modified : Claude Code(攻撃終了時のモーション補間、攻撃判定の整理、攻撃の踏み込みと回避での打ち切り、ヒットストップ、命中時の画面揺れ)
//
//=============================================================

//-------------------------------
// インクルード
//-------------------------------
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include "player.h"
#include "object.h"
#include "application.h"
#include "renderer.h"
#include "input.h"
#include "input_keyboard.h"
#include "input_joypad.h"
#include "camera.h"
#include "debug_proc.h"
#include "model.h"
#include "game.h"
#include "line.h"
#include "enemy.h"
#include "hp.h"
#include "combo.h"
#include "damage.h"
#include "utility.h"
#include "sound.h"
#include "orbit.h"
#include "bullet.h"
#include "message.h"
#include "bg.h"

//-------------------------------
// 静的メンバ変数宣言
//-------------------------------
const float CPlayer::fDefaultAttack = 10.0f;	//基本の攻撃力
const float CPlayer::fDefaultSpeed = 9.0f;		//基本の速度

//-------------------------------
// 攻撃の調整値
//-------------------------------
namespace
{
	struct ATTACK_TUNE
	{
		float fStep;		//踏み込みの速度
		int nStepTime;		//踏み込むフレーム数
		int nCancelTime;	//回避で打ち切れるようになるフレーム
		int nHitStop;		//1ヒットごとの停止フレーム数
	};

	//MOTION_ATTACK_1から順
	const ATTACK_TUNE c_aAttackTune[] =
	{
		{ 4.0f, 8, 21, 8 },		//通常攻撃(1段目)
		{ 4.0f, 8, 26, 10 },	//通常攻撃(2段目)
		{ 10.0f, 14, 32, 4 },	//回転切り
	};

	const float c_fInertiaMax = 12.0f;		//走りの勢いの上限
	const float c_fInertiaDecay = 0.85f;	//走りの勢いの減衰率

	//剣の命中時の画面揺れ(敵のハンマー攻撃より弱くする)
	const int c_nHitShakeTime = 6;			//揺らすフレーム数
	const float c_fHitShakePower = 0.1f;	//揺れの量
	const float c_fHitShakeMax = 60.0f;		//揺れの大きさの最大値
}

//=============================
// コンストラクタ
//=============================
CPlayer::CPlayer() : CObject(0)
{
	m_pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);		//位置
	m_posOld = D3DXVECTOR3(0.0f, 0.0f, 0.0f);	//前の位置
	m_Offset = D3DXVECTOR3(0.0f, 0.0f, 0.0f);	//剣先へのオフセット座標
	m_move = D3DXVECTOR3(0.0f, 0.0f, 0.0f);		//移動量
	m_inertia = D3DXVECTOR3(0.0f, 0.0f, 0.0f);	//走りの勢い
	m_bInputAttack = false;		//通常攻撃の入力
	m_bInputSpin = false;		//回転切りの入力
	m_bInputAvoid = false;		//回避の入力
	m_rot = D3DXVECTOR3(0.0f, 0.0f, 0.0f);		//向き
	m_vtxMax = D3DXVECTOR3(0.0f, 0.0f, 0.0f);	//大きさの最大値
	m_vtxMin = D3DXVECTOR3(0.0f, 0.0f, 0.0f);	//大きさの最小値
	m_worldMin = D3DXVECTOR3(0.0f, 0.0f, 0.0f);	//ワールド上の最大値
	m_worldMax = D3DXVECTOR3(0.0f, 0.0f, 0.0f);	//ワールド上の最小値
	m_size = D3DXVECTOR3(0.0f, 0.0f, 0.0f);		//大きさ
	m_nNumCombo = 0;			//コンボ数
	m_nCntHit = 0;				//ヒット数を数える
	m_nHitTime = 0;				//ヒットまでの時間を数える
	m_nAvoidTime = 0;			//回避時間
	m_nAvoidStan = 0;			//回避硬直
	m_nWheelRotValue = 0;		//タイヤの回転量
	m_nBulletTime = 0;			//弾の発射時間
	m_nCntAttack = 0;			//連撃数を数える
	m_fSizeWidth = 0.0f;		//サイズ(幅)
	m_fSizeDepth = 0.0f;		//サイズ(奥行き)
	m_fGravity = 0.0f;			//重力の値
	m_bFinishAttack = false;	//ダメージを与えたか
	m_bHit = false;				//1ヒットした状態
	m_bNockBack = false;		//ノックバックしている状態
	m_bEnhance = false;			//技が強化される状態
	m_bCntAttack = false;		//連撃数を数える状態
	m_type = MOTION_IDOL;		//現在のモーション
	m_typeApplied = MOTION_IDOL;	//前回適用したモーション
	m_nCntBlend = nBlendFrame;	//補間なし
	m_pHP = nullptr;			//HP
	m_pCombo = nullptr;			//コンボ
	m_pDamage = nullptr;		//ダメージ
	m_pOrbit = nullptr;			//軌跡
	m_pBullet = nullptr;		//弾
	m_pMessage = nullptr;		//メッセージ
	m_pBg = nullptr;			//背景

	//ステータス
	m_status.nAttack = 0;			//攻撃力
	m_status.nAttackTime = 0;		//攻撃時間
	m_status.nComboValue = 0;		//コンボの加算値
	m_status.fSpeed = 0.0f;			//速度
	m_status.fLife = 0.0f;			//体力
	m_status.fRemLife = 0.0f;		//残り体力(%)
	m_status.fMaxLife = 0.0f;		//最大体力
	m_status.bAvoidance = false;	//回避状態

	//モデル
	for (int i = 0; i < MAX_PARTS; i++)
	{
		m_pModel[i] = nullptr;
	}

	/* ↓ モーション情報 ↓ */
	m_nCurrentKey = 0;
	m_nCntMotion = 0;

	//-----------------------------------
	// キーセット情報の初期化
	//-----------------------------------
	for (int nCnt = 0; nCnt < MOTION_MAX; nCnt++)
	{
		for (int i = 0; i < MOTION_MAX; i++)
		{
			for (int j = 0; j < MAX_PARTS; j++)
			{
				m_aMotionSet[nCnt].aKeySet[i].aKey[j].pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);	//位置
				m_aMotionSet[nCnt].aKeySet[i].aKey[j].rot = D3DXVECTOR3(0.0f, 0.0f, 0.0f);	//向き
			}

			m_aMotionSet[nCnt].nStartCollision = 0;		//当たり判定の開始時間
			m_aMotionSet[nCnt].nNextAtkTime = 0;		//次の攻撃の入力開始時間
			m_aMotionSet[nCnt].nNumPoint = 0;			//消費ポイント数
			m_aMotionSet[nCnt].nCritical = 0;			//クリティカル率
			m_aMotionSet[nCnt].nNumHit = 0;				//ヒット数
			m_aMotionSet[nCnt].nHitInterval = 0;		//ヒット間隔
			m_aMotionSet[nCnt].nBreakDamage = 0;		//ブレイクゲージに与えるダメージ
			m_aMotionSet[nCnt].fDamageMag = 0.0f;		//ダメージ倍率(magnification)

			m_aMotionSet[nCnt].aKeySet[i].nFrame = 0;	//フレーム数
		}

		m_aMotionSet[nCnt].nNumKey = 0;
		m_aMotionSet[nCnt].bLoop = false;
	}
}

//=============================
// デストラクタ
//=============================
CPlayer::~CPlayer()
{

}

//=============================
// 初期化
//=============================
HRESULT CPlayer::Init(D3DXVECTOR3 pos)
{
	//---------------------------
	// 初期値の設定
	//---------------------------
	m_pos = pos;									//位置
	m_Offset = D3DXVECTOR3(0.0f, -20.0f, -100.0f);	//剣先へのオフセット座標
	m_rot.y = D3DX_PI;								//向き
	m_fSizeWidth = 30.0f;							//モデルの幅
	m_fSizeDepth = 30.0f;							//モデルの奥行き
	m_nWheelRotValue = 10;							//タイヤの回転量
	m_status.fLife = 800.0f;						//体力
	m_status.fRemLife = 100.0f;						//残り体力(%)
	m_status.fMaxLife = m_status.fLife;				//最大体力
	m_status.nAttack = 20;							//攻撃力
	m_nNumCombo = 0;								//コンボ数
	m_status.nComboValue = 1;						//コンボの加算値
	m_status.fSpeed = 7.0f;							//速度

	//時刻をもとにしたランダムな値を生成
	srand((unsigned int)time(NULL));

	//ワールドマトリックスの初期化
	D3DXMatrixIdentity(&m_mtxWorld);

	//回転マトリックスの初期化
	D3DXMatrixIdentity(&m_mtxRot);

	//---------------------------
	// HPの生成
	//---------------------------
	{
		D3DXVECTOR3 hpPos(300.0f, 650.0f, 0.0f);
		m_pHP = CHP::Create(hpPos, 500.0f, 60.0f, CHP::GAUGETYPE_HP_PLAYER);
		m_pHP->SetLife(m_status.fLife, m_status.fRemLife);	//HPの設定
	}

	//---------------------------
	// モデルの生成
	//---------------------------
	SetModel();

	//------------------------------
	// モデルの大きさを設定
	//------------------------------
	m_vtxMin = D3DXVECTOR3(-m_fSizeWidth, 10.0f, -m_fSizeDepth);
	m_vtxMax = D3DXVECTOR3(m_fSizeWidth, 150.0f, m_fSizeDepth);

	m_size.x = m_vtxMax.x - m_vtxMin.x;
	m_size.y = m_vtxMax.y - m_vtxMin.y;
	m_size.z = m_vtxMax.z - m_vtxMin.z;

	//------------------------------
	// モーションの読み込み
	//------------------------------
	GetFileMotion();

	//------------------------------
	// コンボ数表示
	//------------------------------
	m_pCombo = CCombo::Create(D3DXVECTOR3(1110.0f, 365.0f, 0.0f), m_nNumCombo);

	//--------------------------------
	// 剣の軌跡の表示
	//--------------------------------
	m_pOrbit = COrbit::Create(m_Offset, m_pModel[4]->GetmtxWorld());

	return S_OK;
}

//=============================
// 終了
//=============================
void CPlayer::Uninit()
{
	//--------------------------------
	// モデルの終了
	//--------------------------------
	for (int i = 0; i < MAX_PARTS; i++)
	{//モデルパーツ数分回す
		if (m_pModel[i])
		{//モデルがnullじゃないなら
			m_pModel[i]->Uninit();
			delete m_pModel[i];
			m_pModel[i] = nullptr;
		}
	}

	CObject::Release();
}

//=============================
// 更新
//=============================
void CPlayer::Update()
{
	// ジョイパッドでの操作
	CInputJoypad* joypad = CApplication::GetInput()->GetJoypad();

	//--------------------------------
	// 入力の保持
	//--------------------------------
	//トリガーは1フレームで消えるため、ヒットストップ中の分を再開まで持ち越す
	m_bInputAttack |= CInputKeyboard::Trigger(DIK_U) || joypad->Trigger(CInputJoypad::JOYKEY_B);
	m_bInputSpin |= CInputKeyboard::Trigger(DIK_I) || joypad->Trigger(CInputJoypad::JOYKEY_Y);
	m_bInputAvoid |= CInputKeyboard::Trigger(DIK_P) || joypad->Trigger(CInputJoypad::JOYKEY_A);

	//--------------------------------
	// 攻撃強化状態の解除
	//--------------------------------
	//離した瞬間を取りこぼさないように、ヒットストップ中も確認する
	if (CInputKeyboard::Release(DIK_LSHIFT)						//キーが離された
		|| joypad->Release(CInputJoypad::JOYKEY_RIGHT_SHOULDER)	//ボタンが押された
		|| m_nNumCombo < nNeedEnhanceCombo)						//コンボ数が足りていない
	{
		//非強化状態
		m_bEnhance = false;
	}

	if (CGame::GetHitStop())
	{//ヒットストップ中なら
		return;
	}

	//1つ前の位置を保存
	m_posOld = m_pos;

	//--------------------------------
	// モーションのリセット
	//--------------------------------
	if (!IsAttacking())
	{//攻撃モーションじゃないなら
		//待機モーションにする
		ChangeMotion(MOTION_IDOL);
	}

	//--------------------------------
	// モデルの更新
	//--------------------------------
	for (int i = 0; i < MAX_PARTS; i++)
	{//モデルパーツ数分回す
		if (m_pModel[i])
		{//モデルがnullじゃないなら
			m_pModel[i]->Update();
		}
	}

	if (!CGame::GetFinish() && CGame::GetStart() && !m_bNockBack)
	{//終了フラグが立っていない or 開始フラグが立っている or ノックバック状態じゃないなら
		//--------------------------------
		// 回避での打ち切り
		//--------------------------------
		bool bCancel = false;	//このフレームで攻撃を打ち切ったか

		if (IsAttacking() && m_bInputAvoid && !m_status.bAvoidance && m_nAvoidStan <= 0
			&& m_status.nAttackTime >= c_aAttackTune[m_type - MOTION_ATTACK_1].nCancelTime)
		{//攻撃の後半で回避が入力されたなら
			bCancel = true;
			m_nCntAttack = 0;			//連撃数をリセット
			ChangeMotion(MOTION_MOVE);	//回避は続く移動処理で始める
		}

		//--------------------------------
		// 移動
		//--------------------------------
		if (!IsAttacking())
		{//攻撃中じゃないなら
			if (!joypad->IsJoyPadUse(0))
			{//ジョイパッドが使われていないなら
				MoveKeyboard(DIK_W, DIK_S, DIK_A, DIK_D);	//キーボード
			}
			else
			{
				MoveJoypad();	//ジョイパッド
			}
		}
		else
		{//攻撃中なら
			TurnAttack();
			MoveAttack();
		}

		//移動限界の確認
		m_pos = CUtility::LimitMove(m_pos);

		//タイヤの回転
		m_pModel[0]->SetRotX(m_rotWheel);

		//向きを目的の角度に合わせる
		SetRot();

		//--------------------------------
		// 攻撃処理
		//--------------------------------
		if (!bCancel)
		{//打ち切ったフレームは、次の攻撃と当たり判定を行わない
			AttackManager();
		}

		//--------------------------------
		// 弾の発射
		//--------------------------------
		m_nBulletTime++;
		int nShotTime = 10;	//弾を発射するまでの時間

		if (m_type == MOTION_IDOL || m_type == MOTION_MOVE)
		{//攻撃以外の時なら
			if (CInputKeyboard::Press(DIK_O) && m_nBulletTime >= nShotTime)
			{
				m_pBullet = CBullet::Create(D3DXVECTOR3(m_pos.x, m_pos.y + 100.0f, m_pos.z));
				m_nBulletTime = 0;
			}
			else if (joypad->Press(CInputJoypad::JOYKEY_LEFT_SHOULDER) && m_nBulletTime >= nShotTime)
			{
				m_pBullet = CBullet::Create(D3DXVECTOR3(m_pos.x, m_pos.y + 100.0f, m_pos.z));
				m_nBulletTime = 0;
			}
		}
	}
	else
	{//終了フラグが立ったら
		//待機モーションにする
		ChangeMotion(MOTION_IDOL);
	}

	//--------------------------------------
	// 回避状態の解除
	//--------------------------------------
	if (m_status.bAvoidance)
	{//回避状態なら
		m_nAvoidTime++;				//回避時間の加算
		ChangeMotion(MOTION_MOVE);	//移動モーション

		if (m_nAvoidTime >= 14)
		{//一定時間経過したら
			m_status.fSpeed = fDefaultSpeed;	//減速
			m_status.bAvoidance = false;		//回避していない状態
			m_nAvoidTime = 0;					//回避時間のリセット
			m_nAvoidStan = 15;					//回避硬直の設定
		}
	}
	else if (m_nAvoidStan > 0)
	{//回避硬直が0より上なら
		m_nAvoidStan--;		//硬直時間の減少
	}

	//--------------------------------
	// 重力の加算
	//--------------------------------
	if (m_pos.y > 0.0f)
	{//飛んでいるなら
		m_pos.y -= m_fGravity;
		m_fGravity += 0.1f;
	}
	else
	{//地面に着いたら
		m_pos.y = 0.0f;			//高さを地面に合わせる
		m_fGravity = 0.0f;		//重力の値をリセット
		m_bNockBack = false;	//ノックバックしていない状態
	}

	//--------------------------------
	// 剣の軌跡の更新
	//--------------------------------
	m_pOrbit->SetMtxParent(m_pModel[4]->GetmtxWorld());

	//--------------------------------
	// モーションの設定
	//--------------------------------
	SetMotion(m_type, m_aMotionSet[m_type].bLoop, m_aMotionSet[m_type].nNumKey);

	//--------------------------------
	// 敵との当たり判定
	//--------------------------------
	m_pos = CUtility::GetCollisionPos(m_pos, m_posOld, m_size, m_mtxWorld
		, CObject::OBJTYPE_ENEMY);

	CDebugProc::Print("プレイヤーの位置 %f %f %f", m_pos.x, m_pos.y, m_pos.z);

#ifdef _DEBUG
	if (CInputKeyboard::Trigger(DIK_3))
	{
		//体力の減少
		m_status.fLife = 10.0f;
		m_status.fRemLife = m_status.fLife * 100 / m_status.fMaxLife;
		m_pHP->SetLife(m_status.fLife, m_status.fRemLife);
	}
#endif // _DEBUG

	//保持した入力は、更新した1フレームで使い切る
	m_bInputAttack = false;
	m_bInputSpin = false;
	m_bInputAvoid = false;
}

//=============================
// 描画
//=============================
void CPlayer::Draw()
{
	LPDIRECT3DDEVICE9 pDevice = CApplication::GetRenderer()->GetDevice();	//デバイスの取得

	D3DXMATRIX mtxRot, mtxTrans;	//計算用マトリックス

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

	//--------------------------------
	// モデルの描画
	//--------------------------------
	for (int i = 0; i < MAX_PARTS; i++)
	{//モデルパーツ数分回す
		if (!m_pModel[i])
		{//モデルがnullなら
			return;
		}

		m_pModel[i]->Draw(&m_mtxWorld);
	}
}

//=============================
// 生成
//=============================
CPlayer* CPlayer::Create()
{
	CPlayer *pPlayer = nullptr;

	//-----------------------------------------
	// 生成と初期化
	//-----------------------------------------
	pPlayer = new CPlayer;	//生成

	if (pPlayer != nullptr)
	{//NULLチェック
		//初期化
		pPlayer->Init(D3DXVECTOR3(0.0f, 0.0f, -300.0f));
		pPlayer->SetObjType(OBJTYPE_PLAYER);
	}

	return pPlayer;
}

//==========================================
// 移動
// 引数：上キー,下キー,左キー,右キー
//==========================================
void CPlayer::MoveKeyboard(int nUpKey, int nDownKey, int nLeftKey, int nRightKey)
{
	//カメラの情報取得
	D3DXVECTOR3 cameraRot = CGame::GetCamera()->GetRot();

	//--------------------------------------
	// 回避する処理
	//--------------------------------------
	if (m_bInputAvoid
		&& !m_status.bAvoidance && m_nAvoidStan <= 0)
	{//キーが押された & 回避状態じゃない & 回避硬直が0以下なら
		m_status.fSpeed *= 4.0f;		//加速
		m_status.bAvoidance = true;		//回避状態
	}

	//--------------------------------------
	// プレイヤーの操作
	//--------------------------------------
	if (CInputKeyboard::Press(nLeftKey))
	{//Aキーが押された
		if (CInputKeyboard::Press(nUpKey))
		{//Wキーが押された
			m_pos.x += sinf(cameraRot.y - D3DX_PI * 0.25f) * m_status.fSpeed;	//左奥移動
			m_pos.z += cosf(cameraRot.y - D3DX_PI * 0.25f) * m_status.fSpeed;
			m_rotDest.y = cameraRot.y + D3DX_PI * 0.75f;	//向きの切り替え
		}
		else if (CInputKeyboard::Press(nDownKey))
		{//Sキーが押された
			m_pos.x += sinf(cameraRot.y - D3DX_PI * 0.75f) * m_status.fSpeed;	//左前移動
			m_pos.z += cosf(cameraRot.y - D3DX_PI * 0.75f) * m_status.fSpeed;
			m_rotDest.y = cameraRot.y + D3DX_PI * 0.25f;
		}
		else
		{
			m_pos.x -= sinf(cameraRot.y + D3DX_PI * 0.5f) * m_status.fSpeed;	//左移動
			m_pos.z -= cosf(cameraRot.y + D3DX_PI * 0.5f) * m_status.fSpeed;
			m_rotDest.y = cameraRot.y + D3DX_PI * 0.5f;
		}
	}
	else if (CInputKeyboard::Press(nRightKey))
	{//Dキーが押された
		if (CInputKeyboard::Press(nUpKey))
		{//Wキーが押された
			m_pos.x += sinf(cameraRot.y + D3DX_PI * 0.25f) * m_status.fSpeed;	//右奥移動
			m_pos.z += cosf(cameraRot.y + D3DX_PI * 0.25f) * m_status.fSpeed;
			m_rotDest.y = cameraRot.y - D3DX_PI * 0.75f;
		}
		else if (CInputKeyboard::Press(nDownKey))
		{//Sキーが押された
			m_pos.x += sinf(cameraRot.y + D3DX_PI * 0.75f) * m_status.fSpeed;	//右前移動
			m_pos.z += cosf(cameraRot.y + D3DX_PI * 0.75f) * m_status.fSpeed;
			m_rotDest.y = cameraRot.y - D3DX_PI * 0.25f;
		}
		else
		{
			m_pos.x += sinf(cameraRot.y + D3DX_PI * 0.5f) * m_status.fSpeed;	//右移動
			m_pos.z += cosf(cameraRot.y + D3DX_PI * 0.5f) * m_status.fSpeed;
			m_rotDest.y = cameraRot.y - D3DX_PI * 0.5f;
		}
	}
	else if (CInputKeyboard::Press(nUpKey))
	{//Wキーが押された
		m_pos.x -= sinf(cameraRot.y + D3DX_PI * 1.0f) * m_status.fSpeed;	//奥移動
		m_pos.z -= cosf(cameraRot.y + D3DX_PI * 1.0f) * m_status.fSpeed;
		m_rotDest.y = cameraRot.y + D3DX_PI * 1.0f;
	}
	else if (CInputKeyboard::Press(nDownKey))
	{//Sキーが押された
		m_pos.x -= sinf(cameraRot.y + D3DX_PI * 0.0f) * m_status.fSpeed;	//前移動
		m_pos.z -= cosf(cameraRot.y + D3DX_PI * 0.0f) * m_status.fSpeed;
		m_rotDest.y = cameraRot.y + D3DX_PI * 0.0f;
	}
	else if (m_status.bAvoidance)
	{//何も押されていない & 回避状態なら
		m_pos.x -= sinf(cameraRot.y + D3DX_PI * 1.0f) * m_status.fSpeed;
		m_pos.z -= cosf(cameraRot.y + D3DX_PI * 1.0f) * m_status.fSpeed;
		m_rotDest.y = cameraRot.y + D3DX_PI * 1.0f;
	}
	
	//タイヤの回転量の加算
	m_rotWheel += D3DXToRadian(-m_nWheelRotValue);

	//--------------------------------------
	// キー押下状態の処理
	//--------------------------------------
	if (!CInputKeyboard::Press(nUpKey) && !CInputKeyboard::Press(nDownKey)
		&& !CInputKeyboard::Press(nRightKey) && !CInputKeyboard::Press(nLeftKey))
	{//移動キーが押されていないなら
		//タイヤの回転量を0にする
		m_rotWheel = 0;
	}
	else
	{//どれかが押されているなら
		//移動モーションにする
		ChangeMotion(MOTION_MOVE);
	}
}

//================================
// ジョイパッドを使った移動
//================================
void CPlayer::MoveJoypad()
{
	// ジョイパッドでの操作
	CInputJoypad* joypad = CApplication::GetInput()->GetJoypad();
	D3DXVECTOR3 stick = joypad->Stick(CInputJoypad::JOYKEY_LEFT_STICK, 0);

	if (joypad->IsJoyPadUse(0) == false)
	{//ジョイパッドが使われていないなら
		return;
	}

	//スティックを動かす値の設定
	float fMoveValue = 0.5f;

	//カメラの情報取得
	D3DXVECTOR3 cameraRot = CGame::GetCamera()->GetRot();

	//--------------------------------------
	// 回避する処理
	//--------------------------------------
	if (m_bInputAvoid
		&& !m_status.bAvoidance && m_nAvoidStan <= 0)
	{//キーが押された & 回避状態じゃない & 回避硬直が0以下なら
		m_status.fSpeed *= 4.0f;		//加速
		m_status.bAvoidance = true;		//回避状態
	}

	//------------------------------------------
	// 右移動
	//------------------------------------------
	if (stick.x >= fMoveValue)
	{
		// スティックを倒した方向へ移動する
		if (stick.y <= -fMoveValue)
		{//右奥移動
			m_pos.x += sinf(cameraRot.y + D3DX_PI * 0.25f) * m_status.fSpeed;
			m_pos.z += cosf(cameraRot.y + D3DX_PI * 0.25f) * m_status.fSpeed;
			m_rotDest.y = cameraRot.y - D3DX_PI * 0.75f;	//向きの切り替え
		}
		else if (stick.y >= fMoveValue)
		{//右前移動
			m_pos.x += sinf(cameraRot.y + D3DX_PI * 0.75f) * m_status.fSpeed;
			m_pos.z += cosf(cameraRot.y + D3DX_PI * 0.75f) * m_status.fSpeed;
			m_rotDest.y = cameraRot.y - D3DX_PI * 0.25f;
		}
		else
		{
			m_pos.x += sinf(cameraRot.y + D3DX_PI * fMoveValue) * m_status.fSpeed;
			m_pos.z += cosf(cameraRot.y + D3DX_PI * fMoveValue) * m_status.fSpeed;
			m_rotDest.y = cameraRot.y - D3DX_PI * fMoveValue;
		}
	}
	//------------------------------------------
	// 左移動
	//------------------------------------------
	else if (stick.x <= -fMoveValue)
	{
		if (stick.y <= -fMoveValue)
		{//左奥移動
			m_pos.x += sinf(cameraRot.y - D3DX_PI * 0.25f) * m_status.fSpeed;
			m_pos.z += cosf(cameraRot.y - D3DX_PI * 0.25f) * m_status.fSpeed;
			m_rotDest.y = cameraRot.y + D3DX_PI * 0.75f;
		}
		else if (stick.y >= fMoveValue)
		{//左前移動
			m_pos.x += sinf(cameraRot.y - D3DX_PI * 0.75f) * m_status.fSpeed;
			m_pos.z += cosf(cameraRot.y - D3DX_PI * 0.75f) * m_status.fSpeed;
			m_rotDest.y = cameraRot.y + D3DX_PI * 0.25f;
		}
		else
		{
			m_pos.x -= sinf(cameraRot.y + D3DX_PI * fMoveValue) * m_status.fSpeed;
			m_pos.z -= cosf(cameraRot.y + D3DX_PI * fMoveValue) * m_status.fSpeed;
			m_rotDest.y = cameraRot.y + D3DX_PI * fMoveValue;
		}
	}
	//------------------------------------------
	// 奥移動
	//------------------------------------------
	else if (stick.y <= -fMoveValue)
	{
		m_pos.x -= sinf(cameraRot.y + D3DX_PI * 1.0f) * m_status.fSpeed;
		m_pos.z -= cosf(cameraRot.y + D3DX_PI * 1.0f) * m_status.fSpeed;
		m_rotDest.y = cameraRot.y + D3DX_PI * 1.0f;
	}
	//------------------------------------------
	// 前移動
	//------------------------------------------
	else if (stick.y >= fMoveValue)
	{
		m_pos.x -= sinf(cameraRot.y + D3DX_PI * 0.0f) * m_status.fSpeed;
		m_pos.z -= cosf(cameraRot.y + D3DX_PI * 0.0f) * m_status.fSpeed;
		m_rotDest.y = cameraRot.y + D3DX_PI * 0.0f;
	}
	else if (m_status.bAvoidance)
	{//何も押されていない & 回避状態なら
		m_pos.x -= sinf(cameraRot.y + D3DX_PI * 1.0f) * m_status.fSpeed;
		m_pos.z -= cosf(cameraRot.y + D3DX_PI * 1.0f) * m_status.fSpeed;
		m_rotDest.y = cameraRot.y + D3DX_PI * 1.0f;
	}

	//タイヤの回転量の加算
	m_rotWheel += D3DXToRadian(-m_nWheelRotValue);

	if (stick.x < fMoveValue && stick.x > -fMoveValue
		&& stick.y < fMoveValue && stick.y > -fMoveValue)
	{//スティックが動かされていないなら
		//タイヤの回転量を0にする
		m_rotWheel = 0;
	}
	else
	{//どれかが押されているなら
	 //移動モーションにする
		ChangeMotion(MOTION_MOVE);
	}
}

//================================
// 攻撃中の向きの操作(位置は動かさない)
//================================
void CPlayer::TurnAttack()
{
	CInputJoypad* joypad = CApplication::GetInput()->GetJoypad();

	int nX = 0;	//右が正
	int nY = 0;	//奥が正

	if (!joypad->IsJoyPadUse(0))
	{//キーボード
		nX = CInputKeyboard::Press(DIK_D) - CInputKeyboard::Press(DIK_A);
		nY = CInputKeyboard::Press(DIK_W) - CInputKeyboard::Press(DIK_S);
	}
	else
	{//ジョイパッド
		D3DXVECTOR3 stick = joypad->Stick(CInputJoypad::JOYKEY_LEFT_STICK, 0);
		nX = (stick.x >= 0.5f) - (stick.x <= -0.5f);
		nY = (stick.y <= -0.5f) - (stick.y >= 0.5f);
	}

	if (nX != 0 || nY != 0)
	{//入力があるなら
		m_rotDest.y = CGame::GetCamera()->GetRot().y + atan2f((float)-nX, (float)-nY);
	}
}

//================================
// 攻撃中の移動(踏み込みと走りの勢い)
//================================
void CPlayer::MoveAttack()
{
	const ATTACK_TUNE& tune = c_aAttackTune[m_type - MOTION_ATTACK_1];

	if (m_status.nAttackTime <= tune.nStepTime)
	{//踏み込み中なら前方向へ進む
		m_pos.x -= sinf(m_rot.y) * tune.fStep;
		m_pos.z -= cosf(m_rot.y) * tune.fStep;
	}

	m_pos += m_inertia;
	m_inertia *= c_fInertiaDecay;
}

//================================
// 角度の設定
//================================
void CPlayer::SetRot()
{
	//--------------------------------------
	// 常に敵の方向を見る
	//--------------------------------------
	if (CGame::GetCamera()->GetLockOn())
	{//ロックオン状態なら
		//プレイヤーの位置を取得
		D3DXVECTOR3 playerPos(CGame::GetEnemy()->GetPosition());

		//2点間の距離を求める
		float X = m_pos.x - playerPos.x;
		float Z = m_pos.z - playerPos.z;

		//角度の設定
		float angle = atan2f(X, Z);

		//向きの設定
		m_rotDest = D3DXVECTOR3(0.0f, angle, 0.0f);
	}

	//--------------------------------------
	// 目的の角度の正規化
	//--------------------------------------
	if (m_rotDest.y - m_rot.y > D3DX_PI)
	{//回転したい角度が180以上なら
		m_rotDest.y -= D3DX_PI * 2;
	}
	else if (m_rotDest.y - m_rot.y < -D3DX_PI)
	{//回転したい角度が-180以下なら
		m_rotDest.y += D3DX_PI * 2;
	}

	//--------------------------------------
	// 目的の角度まで回転する
	//--------------------------------------
	m_rot.y += (m_rotDest.y - m_rot.y) * 0.08f;	//減衰処理

	//--------------------------------------
	// 角度の正規化
	//--------------------------------------
	m_rot.y = CUtility::GetNorRot(m_rot.y);
}

//================================
// 攻撃の管理
//================================
void CPlayer::AttackManager()
{
	switch (m_type)
	{
	//------------------------------------------
	// 待機中なら
	//------------------------------------------
	case MOTION_IDOL:
		if (m_bInputAttack)
		{
			ChangeMotion(MOTION_ATTACK_1);
		}
		else if (m_bInputSpin)
		{
			ChangeMotion(MOTION_ATTACK_SPIN);
		}

		//------------------------------------------
		// 攻撃の強化
		//------------------------------------------
		EnhanceAttack();
		break;

	//------------------------------------------
	// 移動中なら
	//------------------------------------------
	case MOTION_MOVE:
		if (m_bInputAttack)
		{
			ChangeMotion(MOTION_ATTACK_1);
		}
		else if (m_bInputSpin)
		{
			ChangeMotion(MOTION_ATTACK_SPIN);
		}

		//------------------------------------------
		// 攻撃の強化
		//------------------------------------------
		EnhanceAttack();
		break;

	//------------------------------------------
	// 通常攻撃(1)なら
	//------------------------------------------
	case MOTION_ATTACK_1:
		if (m_bInputAttack)
		{
			ChangeMotion(MOTION_ATTACK_2);
		}
		else if (m_bInputSpin)
		{
			ChangeMotion(MOTION_ATTACK_SPIN);
		}
		break;

	//------------------------------------------
	// 通常攻撃(2)なら
	//------------------------------------------
	case MOTION_ATTACK_2:
		if (m_bInputSpin)
		{
			ChangeMotion(MOTION_ATTACK_SPIN);
		}

		if (m_typeOld == MOTION_ATTACK_1)
		{//攻撃1からの連携なら
			//------------------------------
			// 連撃数の加算
			//------------------------------
			if (!m_bCntAttack)
			{//連撃数を加算できる状態なら
				m_nCntAttack++;			//連撃数を加算
				m_bCntAttack = true;	//出来ない状態にする
			}

			//------------------------------
			// 攻撃の強化
			//------------------------------
			EnhanceAttack();
		}
		break;

	//------------------------------------------
	// 回転切りなら
	//------------------------------------------
	case MOTION_ATTACK_SPIN:
		if (m_typeOld == MOTION_ATTACK_1
			|| m_typeOld == MOTION_ATTACK_2)
		{//攻撃1 か 攻撃2 からの連携なら
			//------------------------------
			// 連撃数の加算
			//------------------------------
			if (!m_bCntAttack)
			{//連撃数を加算できる状態なら
				m_nCntAttack++;			//連撃数を加算
				m_bCntAttack = true;	//出来ない状態にする
			}

			//------------------------------
			// 攻撃の強化
			//------------------------------
			EnhanceAttack();
		}
		break;

	default:
		break;
	}

	//攻撃処理
	Attack();
}

//================================
// 攻撃を強化する処理
//================================
void CPlayer::EnhanceAttack()
{
	// ジョイパッドでの操作
	CInputJoypad* joypad = CApplication::GetInput()->GetJoypad();

	if (CInputKeyboard::Press(DIK_LSHIFT)						//キーが押された
		|| joypad->Press(CInputJoypad::JOYKEY_RIGHT_SHOULDER))	//ボタンが押された
	{
		if (m_nNumCombo >= nNeedEnhanceCombo)
		{//コンボ数が足りているなら
			//強化状態
			m_bEnhance = true;
		}
	}
}

//================================
// 攻撃処理
//================================
void CPlayer::Attack()
{
	//------------------------------------------
	// 攻撃が強化されている時の処理
	//------------------------------------------
	if (m_bEnhance)
	{//攻撃が強化される状態なら
		//軌跡の色の変更
		m_pOrbit->SetColor(D3DXCOLOR(1.0f, 1.0f, 0.0f, 0.5f));

		//軌跡の長さを設定
		m_pOrbit->SetOffset(D3DXVECTOR3(0.0f, -20.0f, -300.0f));
	}

	if (!IsAttacking())
	{//攻撃モーション中じゃないなら
		return;
	}

	//------------------------------------------
	// モーションと攻撃時間を合わせる
	//------------------------------------------
	int nAttackFream = 0;
	int nOutRigor = 0;
	for (int i = 0; i < m_aMotionSet[m_type].nNumKey; i++)
	{//キー数-1回分回す
		//攻撃モーションのフレーム数を合計する
		nAttackFream += m_aMotionSet[m_type].aKeySet[i].nFrame;

		if (i != m_aMotionSet[m_type].nNumKey - 1)
		{//硬直キーじゃないなら
			//フレーム数を加算
			nOutRigor += m_aMotionSet[m_type].aKeySet[i].nFrame;
		}
	}

	//------------------------------------------
	// フレーム数の加算
	//------------------------------------------
	if (nAttackFream <= m_status.nAttackTime)
	{//攻撃時間が攻撃モーションのフレーム数の合計を超えたら
		//連撃数をリセット
		m_nCntAttack = 0;

		//待機モーションにする
		ChangeMotion(MOTION_IDOL);
		return;
	}
	else
	{
		//攻撃時間を加算
		m_status.nAttackTime++;
	}

	//------------------------------------------
	// 剣との当たり判定
	//------------------------------------------
	HitSword();
}

//================================
// 剣との当たり判定
//================================
void CPlayer::HitSword()
{
	//-------------------------------
	// 当たり判定の大きさを設定
	//-------------------------------
	float fSphereSize;	//球の直径

	if (m_bEnhance)
	{//強化状態なら
		fSphereSize = 500.0f;
	}
	else
	{//強化状態じゃないなら
		fSphereSize = 250.0f;
	}

	if (CUtility::ColliaionWeapon(m_Offset, fSphereSize, m_pModel[4]->GetmtxWorld(), CObject::OBJTYPE_ENEMY)
		&& !m_bFinishAttack
		&& m_status.nAttackTime >= m_aMotionSet[m_type].nStartCollision)
	{//剣と当たっている & 攻撃が終わっていない & 当たり判定の有効時間なら
		//---------------------------------
		// 指定回数ヒットさせる処理
		//---------------------------------
		if (!m_bHit)
		{//攻撃が当たっていないなら
			//-----------------------------------
			// 技ごとのダメージ量を計算
			//-----------------------------------
			float fDamage = m_status.nAttack * m_aMotionSet[m_type].fDamageMag;
			float fBreakDamage = (float)m_aMotionSet[m_type].nBreakDamage;
			float fComboDamage = (float)m_nNumCombo / 30;

			//コンボ数に応じてダメージアップ
			fDamage += fDamage * fComboDamage;

			//連撃数に応じてダメージアップ
			fDamage += (10 * m_nCntAttack);

			//-----------------------------------
			// コンボを消費して強攻撃
			//-----------------------------------
			if (m_bEnhance)
			{//強攻撃なら
				//ダメージアップ
				fDamage *= 3.0f;

				//ブレイクダメージアップ
				fBreakDamage *= 3.0f;
			}

			//-----------------------------
			// クリティカルかどうか
			//-----------------------------
			int nRand = rand() % 101;	//0%～100%の値
			bool bCritical = false;
			if (nRand <= m_aMotionSet[m_type].nCritical)
			{//ランダムな値がクリティカル率以内なら
				bCritical = true;	//クリティカル状態にする
			}

			//-----------------------------
			// ブレイク状態かどうか
			//-----------------------------
			if (CGame::GetEnemy()->GetState() == CEnemy::ENEMYSTATE_BREAK)
			{//敵がブレイク状態なら
				bCritical = true;	//クリティカル状態にする
			}

			//-----------------------------
			// ダメージアップ処理
			//-----------------------------
			//ダメージの表示位置をランダムに設定
			int nWidth = 50;
			int nRandX = rand() % nWidth - (nWidth / 2);
			int nRandY = rand() % nWidth - (nWidth / 2);
			D3DXVECTOR3 damagePos(m_pos.x + (float)nRandX
								  , m_pos.y + 150.0f + (float)nRandY
								  , m_pos.z);

			if (bCritical)
			{//クリティカルなら
				fDamage *= 1.5f;	//ダメージ1.5倍

				//ダメージ数の表示
				m_pDamage = CDamage::Create(damagePos, (int)fDamage, CDamage::DAMAGE_TYPE_CRITICAL);

				//SEの再生
				CSound::PlaySound(CSound::SOUND_LABEL_SE_CRITICAL);
			}
			else
			{
				//ダメージ数の表示
				m_pDamage = CDamage::Create(damagePos, (int)fDamage, CDamage::DAMAGE_TYPE_NONE);

				//SEの再生
				CSound::PlaySound(CSound::SOUND_LABEL_SE_HIT);
			}

			//-----------------------------
			// ダメージを与える処理
			//-----------------------------
			if (CGame::GetEnemy()->GetState() != CEnemy::ENEMYSTATE_BREAK)
			{//敵がブレイク状態じゃないなら
				//体力を減少
				CGame::GetEnemy()->SubGauge(fDamage, CEnemy::GAUGE_HP);

				//ブレイクゲージの減少
				CGame::GetEnemy()->SubGauge(fBreakDamage, CEnemy::GAUGE_BREAK);
			}
			else
			{//ブレイク状態なら
				//敵の体力を減少
				CGame::GetEnemy()->SubGauge(fDamage, CEnemy::GAUGE_HP);
			}

			//-----------------------------
			// コンボ数の加算
			//-----------------------------
			CGame::GetPlayer()->AddCombo(m_status.nComboValue);

			//ヒットストップ
			CGame::SetHitStop(c_aAttackTune[m_type - MOTION_ATTACK_1].nHitStop);

			//画面揺れ(被弾などの揺れが続いている間は上書きしない)
			if (!CGame::GetCamera()->IsShaking())
			{//揺れていないなら
				CGame::GetCamera()->ShakeCamera(c_nHitShakeTime, c_fHitShakePower
					, D3DXVECTOR3(c_fHitShakeMax, c_fHitShakeMax, c_fHitShakeMax));
			}

			//------------------------------
			// 攻撃の終了処理
			//------------------------------
			m_nCntHit++;	//ヒット数を加算
			m_bHit = true;	//攻撃が当たった状態

			if (m_nCntHit >= m_aMotionSet[m_type].nNumHit)
			{//現在のヒット数が攻撃のヒット数以上なら
				m_bFinishAttack = true;	//攻撃が終わった状態にする
				m_nCntHit = 0;			//ヒット数をリセット

				if (m_bEnhance)
				{//強攻撃をしたなら
					//コンボ数の消費
					m_nNumCombo = m_pCombo->AddNumber(-nNeedEnhanceCombo);

					//軌跡の長さを設定
					m_pOrbit->SetOffset(m_Offset);
				}
			}
		}
		else if (m_bHit && m_nHitTime >= m_aMotionSet[m_type].nHitInterval)
		{//攻撃が当たった & ヒットまでの時間がヒット間隔より大きいなら
			m_bHit = false;		//攻撃が当たっていない状態
			m_nHitTime = 0;		//ヒットまでの時間をリセット
		}
		else
		{
			m_nHitTime++;	//ヒットまでの時間を数える
		}
	}
}

//================================
// 攻撃中かどうかを返す
//================================
bool CPlayer::IsAttacking() const
{
	return m_type == MOTION_ATTACK_1
		|| m_type == MOTION_ATTACK_2
		|| m_type == MOTION_ATTACK_SPIN;
}

//================================
// コンボ数の加算
//================================
void CPlayer::AddCombo(int nNumber)
{
	m_nNumCombo = m_pCombo->AddNumber(nNumber);
}

//=============================
// HP減少時の処理
//=============================
void CPlayer::AddLife(float fDamage)
{
	if (m_status.fLife + fDamage <= m_status.fMaxLife)
	{//体力の最大値を超えないなら
		m_status.fLife += fDamage;	//体力の減少
	}
	else
	{//超えるなら
		//体力を最大にする
		m_status.fLife = m_status.fMaxLife;
	}

	//----------------------------
	// 死亡時処理
	//----------------------------
	if (m_status.fLife <= 0)
	{//体力が尽きたら
		CGame::SetDeathPlayer();	//プレイヤーが死んだ状態
		
		//メッセージの表示
		{
			D3DXVECTOR3 pos(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, 0.0f);
			m_pMessage = CMessage::Create(pos, 800.0f, 200.0f, CMessage::MESSAGE_GAMEOVER);
		}

		//黒い板を表示する
		{
			D3DXVECTOR3 pos(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, 0.0f);
			m_pBg = CBg::Create(pos, CBg::BGTYPE_BLACK);
		}
	}

	//残り体力を計算
	m_status.fRemLife = m_status.fLife * 100 / m_status.fMaxLife;

	//HPの設定
	m_pHP->SetLife(m_status.fLife, m_status.fRemLife);
}

//==========================================
// ノックバックする処理
//==========================================
void CPlayer::NockBack(float fHeight)
{
	//プレイヤーの位置を取得
	D3DXVECTOR3 enemyPos = CGame::GetEnemy()->GetPosition();

	//敵とプレイヤー間のベクトルを計算
	D3DXVECTOR3 vec = enemyPos - m_pos;

	D3DXVec3Normalize(&vec, &vec);	//ベクトルの正規化

	//ノックバック
	m_pos += -vec * 2.0f;	//逆ベクトル方向に移動
	m_pos.y += fHeight;		//上昇
	m_bNockBack = true;
}

//=============================
// モデルの生成
//=============================
void CPlayer::SetModel()
{
	//モデル0：タイヤ
	m_pModel[0] = CModel::Create("data\\MODEL\\Player\\wheel.x", nullptr,
		D3DXVECTOR3(0.0f, 30.0f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));

	//モデル1：体
	m_pModel[1] = CModel::Create("data\\MODEL\\Player\\body.x", nullptr,
		D3DXVECTOR3(0.0f, 30.0f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));

	//モデル2：頭
	m_pModel[2] = CModel::Create("data\\MODEL\\Player\\head.x", m_pModel[1],
		D3DXVECTOR3(0.0f, 105.0f, 12.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));

	//モデル3：右腕
	m_pModel[3] = CModel::Create("data\\MODEL\\Player\\armR.x", m_pModel[1],
		D3DXVECTOR3(-25.0f, 85.0f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));

	//モデル4：右手
	m_pModel[4] = CModel::Create("data\\MODEL\\Player\\handR.x", m_pModel[3],
		D3DXVECTOR3(-4.0f, -40.0f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));

	//モデル5：左腕
	m_pModel[5] = CModel::Create("data\\MODEL\\Player\\armL.x", m_pModel[1],
		D3DXVECTOR3(25.0f, 85.0f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));

	//モデル6：左手
	m_pModel[6] = CModel::Create("data\\MODEL\\Player\\handL.x", m_pModel[5],
		D3DXVECTOR3(4.0f, -40.0f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));
}

//==========================================
// ファイルからモーション情報を取得
//==========================================
void CPlayer::GetFileMotion()
{
	const int nMaxText = 256;	//文字の最大数

	FILE *pFile;				//ファイルポインタを宣言する
	char cText[nMaxText];		//1行分の文字読み取り用変数
	char cTextHead[nMaxText];	//頭文字を取るようの変数
	int nNumMotion = 0;			//読み込み中のモーション番号
	int nNumKey = 0;			//読み込み中のキー番号
	int nNumParts = 0;			//読み込み中のパーツ番号

	//--------------------------------
	// ファイルの読み込み
	//--------------------------------
	//ファイルを開く
	pFile = fopen("data/MOTION/player.txt", "r");

	if (pFile == nullptr)
	{//開けなかったら
		assert(false);
	}

	//文字の読み取り処理
	while (fgets(cText, nMaxText, pFile) != nullptr)
	{
		//文字列の分析
		sscanf(cText, "%s", &cTextHead);

		//========================================
		// モーション情報
		//========================================
		if (strcmp(&cTextHead[0], "MOTIONSET") == 0)
		{//頭文字がMOTIONSETなら
			//文字の読み取り処理
			while (fgets(cText, nMaxText, pFile) != nullptr)
			{
				//文字列の分析
				sscanf(cText, "%s", &cTextHead);

				//-------------------------------
				// ループするかどうか
				//-------------------------------
				if (strcmp(&cTextHead[0], "LOOP") == 0)
				{//頭文字がLOOPなら
					int nLoop = 0;

					//文字列からループの値を読み取る
					sscanf(cText, "%s = %d", &cTextHead, &nLoop);

					if (nLoop == 0)
					{//読み取った値が0なら
						m_aMotionSet[nNumMotion].bLoop = false;
					}
					else if (nLoop == 1)
					{//読み取った値が1なら
						m_aMotionSet[nNumMotion].bLoop = true;
					}
				}
				//-------------------------------
				// 当たり判定の開始時間
				//-------------------------------
				else if (strcmp(&cTextHead[0], "COLLISION") == 0)
				{//頭文字がCOLLISIONなら
					//文字列からキーの最大数を読み取る
					sscanf(cText, "%s = %d", &cTextHead, &m_aMotionSet[nNumMotion].nStartCollision);
				}
				//-------------------------------
				// 次の攻撃入力開始時間
				//-------------------------------
				else if (strcmp(&cTextHead[0], "NEXT_ATTACK") == 0)
				{//頭文字がNEXT_ATTACKなら
					//文字列からキーの最大数を読み取る
					sscanf(cText, "%s = %d", &cTextHead, &m_aMotionSet[nNumMotion].nNextAtkTime);
				}
				//-------------------------------
				// 攻撃に必要なポイント数
				//-------------------------------
				else if (strcmp(&cTextHead[0], "NUM_POINT") == 0)
				{//頭文字がNUM_POINTなら
					//文字列からキーの最大数を読み取る
					sscanf(cText, "%s = %d", &cTextHead, &m_aMotionSet[nNumMotion].nNumPoint);
				}
				//-------------------------------
				// クリティカル率
				//-------------------------------
				else if (strcmp(&cTextHead[0], "CRITICAL") == 0)
				{//頭文字がCRITICALなら
					//文字列からキーの最大数を読み取る
					sscanf(cText, "%s = %d", &cTextHead, &m_aMotionSet[nNumMotion].nCritical);
				}
				//-------------------------------
				// ヒット数
				//-------------------------------
				else if (strcmp(&cTextHead[0], "NUM_HIT") == 0)
				{//頭文字がNUM_HITなら
					//文字列からキーの最大数を読み取る
					sscanf(cText, "%s = %d", &cTextHead, &m_aMotionSet[nNumMotion].nNumHit);
				}
				//-------------------------------
				// ヒット間隔
				//-------------------------------
				else if (strcmp(&cTextHead[0], "HIT_INTERVAL") == 0)
				{//頭文字がHIT_INTERVALなら
					//文字列からキーの最大数を読み取る
					sscanf(cText, "%s = %d", &cTextHead, &m_aMotionSet[nNumMotion].nHitInterval);
				}
				//-------------------------------
				// ブレイクゲージへのダメージ
				//-------------------------------
				else if (strcmp(&cTextHead[0], "BREAK_DAMAGE") == 0)
				{//頭文字がBREAK_DAMAGEなら
					//文字列からキーの最大数を読み取る
					sscanf(cText, "%s = %d", &cTextHead, &m_aMotionSet[nNumMotion].nBreakDamage);
				}
				//-------------------------------
				// ダメージ倍率
				//-------------------------------
				else if (strcmp(&cTextHead[0], "DAMAGE_MAG") == 0)
				{//頭文字がDAMAGE_MAGなら
					//文字列からキーの最大数を読み取る
					sscanf(cText, "%s = %f", &cTextHead, &m_aMotionSet[nNumMotion].fDamageMag);
				}
				//-------------------------------
				// キーの最大数
				//-------------------------------
				else if (strcmp(&cTextHead[0], "NUM_KEY") == 0)
				{//頭文字がNUM_KEYなら
					//文字列からキーの最大数を読み取る
					sscanf(cText, "%s = %d", &cTextHead, &m_aMotionSet[nNumMotion].nNumKey);
				}
				//========================================
				// キーセット情報
				//========================================
				else if (strcmp(&cTextHead[0], "KEYSET") == 0)
				{//頭文字がKEYSETなら
					//文字の読み取り処理
					while (fgets(cText, nMaxText, pFile) != nullptr)
					{
						//文字列の分析
						sscanf(cText, "%s", &cTextHead);

						//-------------------------------
						// フレーム数
						//-------------------------------
						if (strcmp(&cTextHead[0], "FRAME") == 0)
						{//頭文字がFRAMEなら
							//文字列からキーの最大数を読み取る
							sscanf(cText, "%s = %d", &cTextHead, &m_aMotionSet[nNumMotion].aKeySet[nNumKey].nFrame);
						}
						//========================================
						// キー情報
						//========================================
						else if (strcmp(&cTextHead[0], "KEY") == 0)
						{//頭文字がKEYなら
							//文字の読み取り処理
							while (fgets(cText, nMaxText, pFile) != nullptr)
							{
								//文字列の分析
								sscanf(cText, "%s", &cTextHead);

								//-------------------------------
								// 位置
								//-------------------------------
								if (strcmp(&cTextHead[0], "POS") == 0)
								{//頭文字がPOSなら
									//文字列から位置を読み取る
									sscanf(cText, "%s = %f %f %f", &cTextHead,
										&m_aMotionSet[nNumMotion].aKeySet[nNumKey].aKey[nNumParts].pos.x,
										&m_aMotionSet[nNumMotion].aKeySet[nNumKey].aKey[nNumParts].pos.y,
										&m_aMotionSet[nNumMotion].aKeySet[nNumKey].aKey[nNumParts].pos.z);
								}
								//-------------------------------
								// 向き
								//-------------------------------
								else if (strcmp(&cTextHead[0], "ROT") == 0)
								{//頭文字がROTなら
									//文字列から向きを読み取る
									sscanf(cText, "%s = %f %f %f", &cTextHead,
										&m_aMotionSet[nNumMotion].aKeySet[nNumKey].aKey[nNumParts].rot.x,
										&m_aMotionSet[nNumMotion].aKeySet[nNumKey].aKey[nNumParts].rot.y,
										&m_aMotionSet[nNumMotion].aKeySet[nNumKey].aKey[nNumParts].rot.z);
								}
								else if (strcmp(&cTextHead[0], "END_KEY") == 0)
								{//キーの読み取りが終了したら
									if (nNumParts + 1 < MAX_PARTS)
									{//パーツ数を超えないなら
										//パーツ番号の加算
										nNumParts++;
									}
									else
									{//パーツ数分読み込んだら
										//パーツ番号をリセット
										nNumParts = 0;
									}
									break;
								}
							}
						}
						else if (strcmp(&cTextHead[0], "END_KEYSET") == 0)
						{//キーセットの読み取りが終了したら
							if (nNumKey < m_aMotionSet[nNumMotion].nNumKey)
							{//キー数が最大じゃないなら
								//キー番号の加算
								nNumKey++;
							}
							break;
						}
					}
				}
				else if (strcmp(&cTextHead[0], "END_MOTIONSET") == 0)
				{//モーションの読み取りが終了したら
					//キー番号をリセット
					nNumKey = 0;
					//モーション番号の加算
					nNumMotion++;
					break;
				}
			}
		}

		//----------------------------------
		// 保存中の文字列の初期化
		//----------------------------------
		ZeroMemory(&cText, sizeof(cText));
		ZeroMemory(&cTextHead, sizeof(cTextHead));
	}

	//ファイルを閉じる
	fclose(pFile);
}

//==========================================
// モーションの設定
// 引数：種類、ループ状態、キー数
//==========================================
void CPlayer::SetMotion(MOTION_TYPE type, bool bLoop, int nNumKey)
{
	if (type >= MOTION_ATTACK_1)
	{//攻撃中は補間しない
		m_nCntBlend = nBlendFrame;
	}
	else if (m_typeApplied >= MOTION_ATTACK_1)
	{//攻撃から抜けた直後は、攻撃最終姿勢から補間する
		for (int i = 1; i < MAX_PARTS; i++)
		{
			if (m_pModel[i])
			{
				m_aBlendPos[i] = m_pModel[i]->GetPos();
				m_aBlendRot[i] = m_pModel[i]->GetRot();
			}
		}
		m_nCntBlend = 0;
	}
	m_typeApplied = type;

	if (m_nCurrentKey + 1 >= nNumKey)
	{//キーが最大数に達したら
		if (bLoop)
		{//ループするなら
			m_nCurrentKey = 0;	//キー番号の初期化
		}
		else
		{
			return;
		}
	}

	for (int i = 1; i < MAX_PARTS; i++)
	{//モデルパーツ数分回す
		//-------------------------------------------------------
		// NULLチェック
		//-------------------------------------------------------
		if (!m_pModel[i])
		{//モデルパーツがnullなら
			return;
		}

		//キー情報を持った変数
		KEY key = m_aMotionSet[type].aKeySet[m_nCurrentKey].aKey[i];
		KEY keyNext = m_aMotionSet[type].aKeySet[m_nCurrentKey + 1].aKey[i];

		//-------------------------------------------------------
		// 現在値を取得
		//-------------------------------------------------------
		//位置を取得
		float fPosX = m_pModel[i]->GetPos().x;
		float fPosY = m_pModel[i]->GetPos().y;
		float fPosZ = m_pModel[i]->GetPos().z;

		//向きを取得
		float fRotX = m_pModel[i]->GetRot().x;
		float fRotY = m_pModel[i]->GetRot().y;
		float fRotZ = m_pModel[i]->GetRot().z;

		//-------------------------------------------------------
		// 差分の計算
		// (終了値 - 開始値)
		//-------------------------------------------------------
		//位置
		float fDifPosX = keyNext.pos.x - key.pos.x;
		float fDifPosY = keyNext.pos.y - key.pos.y;
		float fDifPosZ = keyNext.pos.z - key.pos.z;

		//向き
		float fDifRotX = keyNext.rot.x - key.rot.x;
		float fDifRotY = keyNext.rot.y - key.rot.y;
		float fDifRotZ = keyNext.rot.z - key.rot.z;

		//-------------------------------------------------------
		// 差分の角度の正規化
		//-------------------------------------------------------
		fDifRotX = CUtility::GetNorRot(fDifRotX);	//Xの値
		fDifRotY = CUtility::GetNorRot(fDifRotY);	//Yの値
		fDifRotZ = CUtility::GetNorRot(fDifRotZ);	//Zの値

		//-------------------------------------------------------
		// 相対値の計算
		// (モーションカウンター / フレーム数)
		//-------------------------------------------------------
		float fNumRelative = m_nCntMotion / (float)m_aMotionSet[type].aKeySet[m_nCurrentKey].nFrame;

		//-------------------------------------------------------
		// 現在値の計算
		// (開始値 + (差分 * 相対値))
		//-------------------------------------------------------
		//初期値の取得
		D3DXVECTOR3 initPos = m_pModel[i]->GetInitPos();
		D3DXVECTOR3 initRot = m_pModel[i]->GetInitRot();

		//位置
		fPosX = initPos.x + key.pos.x + (fDifPosX * fNumRelative);
		fPosY = initPos.y + key.pos.y + (fDifPosY * fNumRelative);
		fPosZ = initPos.z + key.pos.z + (fDifPosZ * fNumRelative);

		//向き
		fRotX = initRot.x + key.rot.x + (fDifRotX * fNumRelative);
		fRotY = initRot.y + key.rot.y + (fDifRotY * fNumRelative);
		fRotZ = initRot.z + key.rot.z + (fDifRotZ * fNumRelative);

		//-------------------------------------------------------
		// モデル情報の設定
		//-------------------------------------------------------
		if (m_nCntBlend < nBlendFrame)
		{//補間中なら保存した姿勢から目標姿勢へ寄せる(回転切りの複数回転分はfmodfで落とす)
			float fBlend = (m_nCntBlend + 1) / (float)nBlendFrame;

			fPosX = m_aBlendPos[i].x + (fPosX - m_aBlendPos[i].x) * fBlend;
			fPosY = m_aBlendPos[i].y + (fPosY - m_aBlendPos[i].y) * fBlend;
			fPosZ = m_aBlendPos[i].z + (fPosZ - m_aBlendPos[i].z) * fBlend;
			fRotX = m_aBlendRot[i].x + CUtility::GetNorRot(fmodf(fRotX - m_aBlendRot[i].x, D3DX_PI * 2)) * fBlend;
			fRotY = m_aBlendRot[i].y + CUtility::GetNorRot(fmodf(fRotY - m_aBlendRot[i].y, D3DX_PI * 2)) * fBlend;
			fRotZ = m_aBlendRot[i].z + CUtility::GetNorRot(fmodf(fRotZ - m_aBlendRot[i].z, D3DX_PI * 2)) * fBlend;
		}

		//位置の設定
		m_pModel[i]->SetPos(D3DXVECTOR3(fPosX, fPosY, fPosZ));

		//向きの設定
		m_pModel[i]->SetRot(D3DXVECTOR3(fRotX, fRotY, fRotZ));
	}

	//補間カウンターを進める
	if (m_nCntBlend < nBlendFrame)
	{
		m_nCntBlend++;
	}

	//モーションカウンターを進める
	m_nCntMotion++;

	//--------------------------------
	// 初期化
	//--------------------------------
	if (m_nCntMotion >= m_aMotionSet[type].aKeySet[m_nCurrentKey].nFrame)
	{//モーションカウンターが再生フレームに達したら
		m_nCurrentKey++;	//キー番号を加算
		m_nCntMotion = 0;	//モーションカウンターを初期化
	}
}

//==========================================
// モーションの変更
// 引数：変更したいモーションの列挙
//==========================================
void CPlayer::ChangeMotion(MOTION_TYPE type)
{
	m_typeOld = m_type;		//前のモーションを保存

	m_type = type;			//モーションの変更

	//軌跡の長さを設定
	m_pOrbit->SetOffset(m_Offset);

	//モーション情報の初期化
	if (IsAttacking())
	{//どれか攻撃モーションなら
		//SEの再生
		CSound::PlaySound(CSound::SOUND_LABEL_SE_SLASH);

		m_nCurrentKey = 0;
		m_nCntMotion = 0;
		m_status.nAttackTime = 0;	//攻撃時間のリセット
		m_bFinishAttack = false;	//ダメージを与えていない状態にする
		m_bCntAttack = false;		//連撃数を数えられる状態にする

		//打ち切った多段技のヒット状況を持ち越さない
		m_bHit = false;
		m_nCntHit = 0;
		m_nHitTime = 0;

		//走りから出した時だけ、直前の移動量を勢いとして残す
		m_inertia = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
		if (m_typeOld == MOTION_MOVE)
		{
			m_inertia = D3DXVECTOR3(m_pos.x - m_posOld.x, 0.0f, m_pos.z - m_posOld.z);

			float fLength = sqrtf(D3DXVec3Dot(&m_inertia, &m_inertia));
			if (fLength > c_fInertiaMax)
			{
				m_inertia *= c_fInertiaMax / fLength;
			}
		}

		if (m_nNumCombo < nNeedEnhanceCombo)
		{//コンボ数が足りないなら
			m_bEnhance = false;		//非強化状態
		}
	}
}