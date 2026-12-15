//===================================================
//
// XAudio2互換ヘッダー(SDK非依存・ボイスの状態を持ち、XAudio2Mixで音声データへミックスする)
// Author : Claude Code
//
//===================================================
#ifndef _DX9_COMPAT_XAUDIO2_H_
#define _DX9_COMPAT_XAUDIO2_H_

#include <algorithm>
#include <mutex>
#include <vector>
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
// ボイスの登録簿(ミキサーとゲームスレッドが同じ状態を触るため、ボイスの操作はすべてこのmutexで守る)
//=======================================
struct IXAudio2SourceVoice;
struct XAudio2Registry
{
	std::mutex mutex;
	std::vector<IXAudio2SourceVoice*> voices;

	static XAudio2Registry& Get()
	{
		static XAudio2Registry s_Registry;
		return s_Registry;
	}
};

//=======================================
// ボイス(Stop=一時停止で位置保持、Flush=キューと位置を破棄。実際のミックスはXAudio2Mixが行う)
//=======================================
#define XAUDIO2_LOOP_INFINITE 255

struct IXAudio2MasteringVoice
{
	void DestroyVoice() { delete this; }
};

struct IXAudio2SourceVoice
{
	struct Queued
	{
		XAUDIO2_BUFFER buffer;
		UINT nLoopsLeft;	// 残りのループ回数。XAUDIO2_LOOP_INFINITEは減らさない
	};

	WAVEFORMATEX format;
	std::vector<Queued> queue;
	double fPos;	// 先頭バッファ内の再生位置(フレーム単位)
	bool bRunning;

	void DestroyVoice()
	{
		{
			std::lock_guard<std::mutex> lock(XAudio2Registry::Get().mutex);
			std::vector<IXAudio2SourceVoice*>& voices = XAudio2Registry::Get().voices;
			voices.erase(std::remove(voices.begin(), voices.end(), this), voices.end());
		}
		delete this;
	}
	HRESULT Start(UINT = 0, UINT = 0)
	{
		std::lock_guard<std::mutex> lock(XAudio2Registry::Get().mutex);
		bRunning = true;
		return S_OK;
	}
	HRESULT Stop(UINT = 0, UINT = 0)
	{
		std::lock_guard<std::mutex> lock(XAudio2Registry::Get().mutex);
		bRunning = false;
		return S_OK;
	}
	HRESULT SubmitSourceBuffer(const XAUDIO2_BUFFER* pBuffer)
	{
		std::lock_guard<std::mutex> lock(XAudio2Registry::Get().mutex);
		Queued queued = { *pBuffer, pBuffer->LoopCount >= XAUDIO2_LOOP_INFINITE ? XAUDIO2_LOOP_INFINITE : pBuffer->LoopCount };
		queue.push_back(queued);
		return S_OK;
	}
	HRESULT FlushSourceBuffers()
	{
		std::lock_guard<std::mutex> lock(XAudio2Registry::Get().mutex);
		queue.clear();
		fPos = 0.0;
		return S_OK;
	}
	void GetState(XAUDIO2_VOICE_STATE* pState, UINT = 0)
	{
		std::lock_guard<std::mutex> lock(XAudio2Registry::Get().mutex);
		memset(pState, 0, sizeof(XAUDIO2_VOICE_STATE));
		pState->BuffersQueued = (UINT)queue.size();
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
	HRESULT CreateSourceVoice(IXAudio2SourceVoice** ppVoice, const WAVEFORMATEX* pFormat)
	{
		IXAudio2SourceVoice* pVoice = new IXAudio2SourceVoice;
		pVoice->format = *pFormat;
		pVoice->fPos = 0.0;
		pVoice->bRunning = false;
		{
			std::lock_guard<std::mutex> lock(XAudio2Registry::Get().mutex);
			XAudio2Registry::Get().voices.push_back(pVoice);
		}
		*ppVoice = pVoice;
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

//=======================================
// ミキサー(16bit PCMの1ch/2chのみ対応。再生中の全ボイスを線形補間でoutRateへ変換して加算し、S16ステレオで返す)
// デバイスのコールバックから呼ぶ。ボイスの状態はXAudio2Registryのmutexで守られている
//=======================================
inline void XAudio2Mix(int16_t* pOut, int nFrames, int nOutRate)
{
	std::vector<float> acc((size_t)nFrames * 2, 0.0f);
	std::lock_guard<std::mutex> lock(XAudio2Registry::Get().mutex);
	for (IXAudio2SourceVoice* pVoice : XAudio2Registry::Get().voices)
	{
		const int nCh = pVoice->format.nChannels;
		if (!pVoice->bRunning || pVoice->format.wFormatTag != 1 || pVoice->format.wBitsPerSample != 16 || nCh < 1 || nCh > 2)
		{
			continue;
		}
		const double fStep = (double)pVoice->format.nSamplesPerSec / nOutRate;
		for (int i = 0; i < nFrames && !pVoice->queue.empty(); i++)
		{
			IXAudio2SourceVoice::Queued& head = pVoice->queue.front();
			const size_t nLen = head.buffer.AudioBytes / (2 * nCh);
			if (nLen == 0)
			{
				pVoice->queue.erase(pVoice->queue.begin());
				pVoice->fPos = 0.0;
				i--;
				continue;
			}

			// 次のフレームは、ループが残っていれば先頭へ戻る。なければ同じフレームを使う(補間しない)
			const int16_t* pData = (const int16_t*)head.buffer.pAudioData;
			const size_t nIdx = (size_t)pVoice->fPos;
			const float fFrac = (float)(pVoice->fPos - (double)nIdx);
			const size_t nNext = nIdx + 1 < nLen ? nIdx + 1 : (head.nLoopsLeft > 0 ? 0 : nIdx);
			for (int c = 0; c < 2; c++)
			{
				const int nSrcCh = c < nCh ? c : 0;
				const float fA = pData[nIdx * nCh + nSrcCh];
				const float fB = pData[nNext * nCh + nSrcCh];
				acc[(size_t)i * 2 + c] += (fA + (fB - fA) * fFrac) / 32768.0f;
			}

			pVoice->fPos += fStep;
			if (pVoice->fPos >= (double)nLen)
			{
				pVoice->fPos -= (double)nLen;
				if (head.nLoopsLeft > 0)
				{
					if (head.nLoopsLeft != XAUDIO2_LOOP_INFINITE)
					{
						head.nLoopsLeft--;
					}
				}
				else
				{
					pVoice->queue.erase(pVoice->queue.begin());
					pVoice->fPos = 0.0;
				}
			}
		}
	}

	for (size_t i = 0; i < acc.size(); i++)
	{
		const float fV = acc[i] * 32768.0f;
		pOut[i] = (int16_t)(fV > 32767.0f ? 32767.0f : (fV < -32768.0f ? -32768.0f : fV));
	}
}

#endif // !_DX9_COMPAT_XAUDIO2_H_
