#include "Audio.h"
#include "Function.h"
#include <cassert>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>

// ライブラリリンク
#pragma comment(lib,"mfplat.lib")
#pragma comment(lib,"Mfreadwrite.lib")
#pragma comment(lib,"mfuuid.lib")

namespace Engine {

	/*-------------------- 初期化 --------------------*/
	void Audio::Initialize() {
		HRESULT result;

		// Windows Media Foundationの 初期化
		result = MFStartup(MF_VERSION, MFSTARTUP_NOSOCKET);
		assert(SUCCEEDED(result));

		// Media Foundationの初期化成功を記録
		mfInitialized_ = true;

		// XAudioのインスタンスを生成
		result = XAudio2Create(xAudio2_.GetAddressOf(), 0, XAUDIO2_DEFAULT_PROCESSOR);
		assert(SUCCEEDED(result));

		// マスターボイスを生成
		result = xAudio2_.Get()->CreateMasteringVoice(&masterVoice_);
		assert(SUCCEEDED(result));
	}

	/*-------------------- 音声データの読み込み --------------------*/
	SoundData Audio::AudioLoadFile(const std::string& filename) {
		// ワイド文字列に変換
		std::wstring filePathW = ConvertString(filename);
		HRESULT result;

		// SourceReader作成
		Microsoft::WRL::ComPtr<IMFSourceReader> pReader;
		result = MFCreateSourceReaderFromURL(filePathW.c_str(), nullptr, &pReader);
		assert(SUCCEEDED(result));

		// PCM形式にフォーマット指定する
		Microsoft::WRL::ComPtr<IMFMediaType> pPCMType;
		MFCreateMediaType(&pPCMType);
		pPCMType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
		pPCMType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
		result = pReader->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, nullptr, pPCMType.Get());
		assert(SUCCEEDED(result));

		// 実際にセットされたメディアタイプを取得する
		Microsoft::WRL::ComPtr<IMFMediaType>pOutType;
		pReader->GetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, &pOutType);

		// WAVフォーマットを取得する
		WAVEFORMATEX* waveFormat = nullptr;
		UINT32 formatSize = 0;
		result = MFCreateWaveFormatExFromMFMediaType(pOutType.Get(), &waveFormat, &formatSize);
		assert(SUCCEEDED(result));

		// 失敗時はポインタを参照しない
		if (FAILED(result) || waveFormat == nullptr) {
			CoTaskMemFree(waveFormat);
			return {};
		}

		// コンテナに格納する音声データ
		SoundData soundData = {};

		// 元のWAVEFORMATEXだけで安全に保持できるPCMに限定する
		if (formatSize < sizeof(WAVEFORMATEX) ||
			waveFormat->wFormatTag != WAVE_FORMAT_PCM ||
			waveFormat->nChannels == 0 ||
			waveFormat->nChannels > 2 ||
			waveFormat->nSamplesPerSec == 0 ||
			waveFormat->nBlockAlign == 0) {

			CoTaskMemFree(waveFormat);
			return {};
		}

		// 基本情報をコピー
		soundData.wfex = *waveFormat;

		// 通常PCMでは追加情報を使用しない
		soundData.wfex.cbSize = 0;

		// 生成したWaveフォーマットを解放
		CoTaskMemFree(waveFormat);

		// PCMデータのバッファを構築
		while (true) {
			Microsoft::WRL::ComPtr<IMFSample> pSample;
			DWORD streamIndex = 0, flags = 0;
			LONGLONG llTimeStamp = 0;
			// サンプルを読み込む
			result = pReader->ReadSample(MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, &streamIndex, &flags, &llTimeStamp, &pSample);
			assert(SUCCEEDED(result));

			// ストリームの末尾に達したら抜ける
			if (flags & MF_SOURCE_READERF_ENDOFSTREAM)break;

			if (pSample) {
				Microsoft::WRL::ComPtr<IMFMediaBuffer>pBuffer;
				// サンプルに含まれるサウンドデータのバッファを人繋ぎにして取得
				pSample->ConvertToContiguousBuffer(&pBuffer);

				BYTE* pData = nullptr;	// データ読み取り用ポインタ
				DWORD maxLength = 0, currentLength = 0;
				// バッファ読み込み様にロック
				pBuffer->Lock(&pData, &maxLength, &currentLength);
				// バッファの末尾にデータを追加
				soundData.buffer.insert(soundData.buffer.end(), pData, pData + currentLength);
				pBuffer->Unlock();
			}
		}
		return soundData;
	}

	/*-------------------- サウンドの再生 --------------------*/
	void Audio::AudioPlayWave(const SoundData& soundData) {
		// 音声が無ければ停止
		assert(xAudio2_ != nullptr);
		assert(!soundData.buffer.empty());

		// 重なりを許可しない場合、現在鳴っている音をすべて停止する
		if (!allowOverlap_) {
			StopAllSounds();
		}

		// sourceVoice
		IXAudio2SourceVoice* sourceVoice = nullptr;

		// 波形フォーマットを元にSourceVoiceの生成
		HRESULT result = xAudio2_->CreateSourceVoice(&sourceVoice, &soundData.wfex);
		// SourceVoiceの生成ができていなければ止める
		if (FAILED(result)) {
			assert(false);
			return;
		}

		// 音声ごとの波形フォーマットでSourceVoiceを作成
		XAUDIO2_BUFFER buffer{};
		buffer.pAudioData = soundData.buffer.data();
		buffer.AudioBytes = static_cast<UINT32>(soundData.buffer.size());
		buffer.Flags = XAUDIO2_END_OF_STREAM;

		// 波形データの再生
		result = sourceVoice->SubmitSourceBuffer(&buffer);
		// SourceVoiceを破棄
		if (FAILED(result)) {
			sourceVoice->DestroyVoice();
			assert(false);
			return;
		}

		// SourceVoiceの再生を開始
		result = sourceVoice->Start();
		// SourceVoiceを破棄
		if (FAILED(result)) {
			sourceVoice->DestroyVoice();
			assert(false);
			return;
		}

		// 再生中Voiceとして保存
		sourceVoices_.push_back(sourceVoice);
	}

	/*-------------------- 再生終了したSourceVoiceを破棄 --------------------*/
	void Audio::Update() {
		for (auto iterator = sourceVoices_.begin();
			iterator != sourceVoices_.end();) {
			// sourceVoiceを
			IXAudio2SourceVoice* sourceVoice = *iterator;

			// Voiceのstate
			XAUDIO2_VOICE_STATE state{};
			sourceVoice->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);

			// 再生するバッファが残っていなければ終了
			if (state.BuffersQueued == 0) {
				// 再生終了
				sourceVoice->DestroyVoice();
				// イテレーターを戻す
				iterator = sourceVoices_.erase(iterator);

			} else {
				// イテレーターを増やす
				++iterator;
			}
		}
	}

	/*-------------------- すべての音声を停止 --------------------*/
	void Audio::StopAllSounds() {
		for (IXAudio2SourceVoice* sourceVoice : sourceVoices_) {
			if (sourceVoice == nullptr) {
				continue;
			}
			// SourceVoiceを停止、破棄する
			sourceVoice->Stop();
			sourceVoice->FlushSourceBuffers();
			sourceVoice->DestroyVoice();
		}

		// SourceVoiceをクリアする
		sourceVoices_.clear();
	}

	/*-------------------- 音声の重なりを設定 --------------------*/
	void Audio::SetAllowOverlap(bool allowOverlap) {
		// 音声を変更していないならスキップ
		if (allowOverlap_ == allowOverlap) {
			return;
		}

		allowOverlap_ = allowOverlap;

		// 重なり禁止へ切り替えた時点で、現在鳴っている音をすべて停止する
		if (!allowOverlap_) {
			StopAllSounds();
		}
	}

	/*-------------------- 終了処理 --------------------*/
	void Audio::Finalize() {
		// 再生中の音声をすべて停止
		StopAllSounds();
		// マスターボイスを破棄
		if (masterVoice_ != nullptr) {
			masterVoice_->DestroyVoice();
			masterVoice_ = nullptr;
		}
		// リセットする
		xAudio2_.Reset();

		if (mfInitialized_) {
			MFShutdown();
			mfInitialized_ = false;
		}
	}
}