//===================================================
//
// XAudio2互換ヘッダー(SDK非依存・音を出さず全メソッド成功を返すスタブ)
// Author : Claude Code
//
//===================================================
#ifndef _DX9_COMPAT_XAUDIO2_H_
#define _DX9_COMPAT_XAUDIO2_H_

#include "win32.h"

//=======================================
// 波形フォーマット(fmtチャンクのバイト列をそのまま読み込むため1バイト詰め)
//=======================================
#pragma pack(push, 1)
struct WAVEFORMATEX
{
	WORD wFormatTag;
	WORD nChannels;
	DWORD nSamplesPerSec;
	DWORD nAvgBytesPerSec;
	WORD nBlockAlign;
	WORD wBitsPerSample;
	WORD cbSize;
};
struct WAVEFORMATEXTENSIBLE
{
	WAVEFORMATEX Format;
	union
	{
		WORD wValidBitsPerSample;
		WORD wSamplesPerBlock;
		WORD wReserved;
	} Samples;
	DWORD dwChannelMask;
	GUID SubFormat;
};
#pragma pack(pop)
static_assert(sizeof(WAVEFORMATEX) == 18, "WAVEFORMATEX size");
static_assert(sizeof(WAVEFORMATEXTENSIBLE) == 40, "WAVEFORMATEXTENSIBLE size");

//=======================================
// バッファと再生状態
//=======================================
#define XAUDIO2_END_OF_STREAM 0x0040

struct XAUDIO2_BUFFER
{
	UINT Flags;
	UINT AudioBytes;
	const BYTE* pAudioData;
	UINT PlayBegin;
	UINT PlayLength;
	UINT LoopBegin;
	UINT LoopLength;
	UINT LoopCount;
	void* pContext;
};

struct XAUDIO2_VOICE_STATE
{
	void* pCurrentBufferContext;
	UINT BuffersQueued;
	unsigned long long SamplesPlayed;
};

//=======================================
// ボイス(全メソッド成功・再生状態は常に再生中なし)
// TODO: 音声の方式(Web Audio等)が決まったら、実際の音声再生と再生状態の取得を実装する
//=======================================
struct IXAudio2MasteringVoice
{
	void DestroyVoice() { delete this; }
};

struct IXAudio2SourceVoice
{
	void DestroyVoice() { delete this; }
	HRESULT Start(UINT = 0, UINT = 0) { return S_OK; }
	HRESULT Stop(UINT = 0, UINT = 0) { return S_OK; }
	HRESULT SubmitSourceBuffer(const XAUDIO2_BUFFER*) { return S_OK; }
	HRESULT FlushSourceBuffers() { return S_OK; }
	void GetState(XAUDIO2_VOICE_STATE* pState, UINT = 0)
	{
		memset(pState, 0, sizeof(XAUDIO2_VOICE_STATE));
	}
};

//=======================================
// XAudio2エンジン(ボイスはnewで生成し、DestroyVoiceで破棄される)
//=======================================
struct IXAudio2
{
	HRESULT CreateMasteringVoice(IXAudio2MasteringVoice** ppVoice, UINT = 0, UINT = 0, UINT = 0, const void* = nullptr, const void* = nullptr, int = 0)
	{
		*ppVoice = new IXAudio2MasteringVoice;
		return S_OK;
	}
	HRESULT CreateSourceVoice(IXAudio2SourceVoice** ppVoice, const WAVEFORMATEX*)
	{
		*ppVoice = new IXAudio2SourceVoice;
		return S_OK;
	}
	DWORD Release()
	{
		delete this;
		return 0;
	}
};

inline HRESULT XAudio2Create(IXAudio2** ppXAudio2, UINT = 0)
{
	*ppXAudio2 = new IXAudio2;
	return S_OK;
}

#endif // !_DX9_COMPAT_XAUDIO2_H_
