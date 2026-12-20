#pragma once
// The Windows build of Allegro installed with this project lacks an MP3
// decoder. Decode the local soundtrack once and let Allegro mix it with SFX.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <wrl/client.h>
#include <filesystem>
#include <vector>
#include <iostream>

namespace wo {
class Mp3Reader {
    HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    bool started=(SUCCEEDED(com)||com==RPC_E_CHANGED_MODE)&&SUCCEEDED(MFStartup(MF_VERSION,MFSTARTUP_LITE));
public:
    Mp3Reader()=default;
    Mp3Reader(const Mp3Reader&)=delete;
    Mp3Reader& operator=(const Mp3Reader&)=delete;
    ~Mp3Reader(){
        if(started)MFShutdown();
        if(SUCCEEDED(com))CoUninitialize();
    }
    bool read(const char* filename,std::vector<short>& pcm,unsigned& hz,unsigned& channels)const{
        using Microsoft::WRL::ComPtr;
        pcm.clear();hz=channels=0;
        if(!started)return false;
        const auto path=std::filesystem::absolute(filename);
        ComPtr<IMFSourceReader> reader;
        ComPtr<IMFMediaType> request,actual;
        constexpr DWORD track=MF_SOURCE_READER_FIRST_AUDIO_STREAM;
        if(FAILED(MFCreateSourceReaderFromURL(path.c_str(),nullptr,&reader))||
           FAILED(MFCreateMediaType(&request))||
           FAILED(request->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Audio))||
           FAILED(request->SetGUID(MF_MT_SUBTYPE,MFAudioFormat_PCM))||
           FAILED(reader->SetCurrentMediaType(track,nullptr,request.Get()))||
           FAILED(reader->GetCurrentMediaType(track,&actual)))return false;
        UINT32 bits=0;
        if(FAILED(actual->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,&hz))||
           FAILED(actual->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS,&channels))||
           FAILED(actual->GetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,&bits))||
           !hz||bits!=16||(channels!=1&&channels!=2))return false;
        for(;;){
            ComPtr<IMFSample> sample;
            DWORD flags=0;
            if(FAILED(reader->ReadSample(track,0,nullptr,&flags,nullptr,&sample))||
               (flags&(MF_SOURCE_READERF_ERROR|MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED)))return false;
            if(sample){
                ComPtr<IMFMediaBuffer> data;
                if(FAILED(sample->ConvertToContiguousBuffer(&data)))return false;
                BYTE* p=nullptr;DWORD bytes=0;
                if(FAILED(data->Lock(&p,nullptr,&bytes)))return false;
                const auto* first=reinterpret_cast<const short*>(p);
                pcm.insert(pcm.end(),first,first+bytes/sizeof(short));
                data->Unlock();
            }
            if(flags&MF_SOURCE_READERF_ENDOFSTREAM)break;
        }
        return !pcm.empty()&&pcm.size()%channels==0;
    }
};
} // namespace wo
