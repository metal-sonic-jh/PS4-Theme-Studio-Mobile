#include <jni.h>
#include "libatrac9.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
std::string jstr(JNIEnv* e, jstring v) {
    if (!v) throw std::runtime_error("Ruta de archivo vacía.");
    const char* p=e->GetStringUTFChars(v,nullptr); if(!p) throw std::runtime_error("No se pudo leer la ruta.");
    std::string s(p); e->ReleaseStringUTFChars(v,p); return s;
}
uint16_t u16(const std::vector<uint8_t>& b,size_t p){ if(p+2>b.size()) throw std::runtime_error("AT9 truncado."); return b[p]|(uint16_t(b[p+1])<<8); }
uint32_t u32(const std::vector<uint8_t>& b,size_t p){ if(p+4>b.size()) throw std::runtime_error("AT9 truncado."); return uint32_t(b[p])|(uint32_t(b[p+1])<<8)|(uint32_t(b[p+2])<<16)|(uint32_t(b[p+3])<<24); }
void put16(std::vector<uint8_t>& b,uint16_t v){ b.push_back(v&255); b.push_back(v>>8); }
void put32(std::vector<uint8_t>& b,uint32_t v){ put16(b,v&65535); put16(b,v>>16); }
void writeWav(const std::string& path,int rate,int channels,const std::vector<int16_t>& pcm){
    uint64_t data64=pcm.size()*2ull; if(data64>0xffffffffu-36) throw std::runtime_error("Vista previa demasiado grande.");
    std::vector<uint8_t> w; w.reserve(44+(size_t)data64); w.insert(w.end(),{'R','I','F','F'}); put32(w,36+(uint32_t)data64); w.insert(w.end(),{'W','A','V','E','f','m','t',' '}); put32(w,16); put16(w,1); put16(w,(uint16_t)channels); put32(w,(uint32_t)rate); put32(w,(uint32_t)(rate*channels*2)); put16(w,(uint16_t)(channels*2)); put16(w,16); w.insert(w.end(),{'d','a','t','a'}); put32(w,(uint32_t)data64); for(int16_t v:pcm) put16(w,(uint16_t)v);
    const std::string temporaryPath = path + ".partial";
    {
        std::ofstream output(temporaryPath, std::ios::binary | std::ios::trunc);
        if (!output) {
            throw std::runtime_error("No se pudo crear WAV temporal.");
        }
        output.write(reinterpret_cast<const char*>(w.data()),
                     static_cast<std::streamsize>(w.size()));
        output.flush();
        if (!output) {
            output.close();
            std::remove(temporaryPath.c_str());
            throw std::runtime_error("Error escribiendo WAV.");
        }
    }
    // POSIX rename atomically replaces an existing destination on Android/Linux.
    // Do not delete the previous preview first: preserve it if publication fails.
    if (std::rename(temporaryPath.c_str(), path.c_str()) != 0) {
        std::remove(temporaryPath.c_str());
        throw std::runtime_error("No se pudo guardar la vista previa WAV.");
    }
}
std::string decode(const std::string& in,const std::string& out,int maxSeconds){
    std::ifstream f(in,std::ios::binary|std::ios::ate); if(!f) throw std::runtime_error("No se pudo abrir el archivo AT9.");
    auto n=f.tellg(); if(n<64||n>128ll*1024*1024) throw std::runtime_error("Tamaño AT9 no válido (máximo 128 MiB).");
    std::vector<uint8_t>b((size_t)n); f.seekg(0); f.read((char*)b.data(),n); if(!f) throw std::runtime_error("No se pudo leer el archivo AT9 completo.");
    if(std::string((char*)b.data(),4)!="RIFF"||std::string((char*)b.data()+8,4)!="WAVE") throw std::runtime_error("El archivo no es RIFF/WAVE ATRAC9.");
    size_t pos=12,dataPos=0; uint32_t dataLen=0; uint8_t config[4]={}; bool haveFmt=false,haveData=false; int declaredRate=0,declaredChannels=0;
    while(pos+8<=b.size()) { std::string id((char*)b.data()+pos,4); uint32_t len=u32(b,pos+4); size_t q=pos+8; if((uint64_t)q+len>b.size()) throw std::runtime_error("Chunk RIFF excede el archivo.");
      if(id=="fmt "){ if(len<52) throw std::runtime_error("Cabecera ATRAC9 fmt incompleta."); if(u16(b,q)!=0xfffe) throw std::runtime_error("Formato WAVE no extensible."); declaredChannels=u16(b,q+2); declaredRate=(int)u32(b,q+4); static const uint8_t guid[16]={0xd2,0x42,0xe1,0x47,0xba,0x36,0x8d,0x4d,0x88,0xfc,0x61,0x65,0x4f,0x8c,0x83,0x6c}; if(!std::equal(guid,guid+16,b.begin()+q+24)) throw std::runtime_error("El subtipo WAVE no es ATRAC9."); std::copy(b.begin()+q+44,b.begin()+q+48,config); haveFmt=true; }
      else if(id=="data"){dataPos=q;dataLen=len;haveData=true;}
      pos=q+len+(len&1u);
    }
    if(!haveFmt||!haveData||declaredChannels<1||declaredChannels>8||declaredRate<8000||declaredRate>192000) throw std::runtime_error("Faltan datos/cabecera ATRAC9 válidos.");
    void* h=Atrac9GetHandle(); if(!h) throw std::runtime_error("No hay memoria para iniciar ATRAC9.");
    struct Guard{void*p;~Guard(){Atrac9ReleaseHandle(p);}} guard{h};
    int rc=Atrac9InitDecoder(h,config); if(rc!=0) throw std::runtime_error("LibAtrac9 rechazó la configuración del códec ("+std::to_string(rc)+").");
    Atrac9CodecInfo info{}; rc=Atrac9GetCodecInfo(h,&info); if(rc!=0||info.channels<1||info.channels>8||info.samplingRate<=0||info.superframeSize<=0||info.framesInSuperframe<=0||info.frameSamples<=0) throw std::runtime_error("No se pudo leer la configuración ATRAC9.");
    if(info.superframeSize<=0||info.framesInSuperframe<=0) throw std::runtime_error("Tamaño de superframe ATRAC9 inválido.");
    const uint64_t maxSamples=(uint64_t)info.samplingRate*(maxSeconds>0?maxSeconds:12); std::vector<int16_t> pcm; pcm.reserve((size_t)std::min<uint64_t>(maxSamples,info.samplingRate*12ull)*info.channels);
    size_t offset=dataPos, end=dataPos+dataLen; std::vector<int16_t> frame((size_t)info.frameSamples*info.channels); int framesDecoded=0;
    int superframeRemaining=info.superframeSize; int frameInSuperframe=0;
    while(offset<end && pcm.size()/info.channels<maxSamples){
        if(superframeRemaining<=0){ superframeRemaining=info.superframeSize; frameInSuperframe=0; }
        size_t available=std::min<size_t>((size_t)superframeRemaining,end-offset); if(available==0) break;
        int used=0; rc=Atrac9Decode(h,b.data()+offset,(int)available,frame.data(),&used,0);
        if(rc!=0) throw std::runtime_error("Error al decodificar frame ATRAC9 #"+std::to_string(framesDecoded)+" ("+std::to_string(rc)+").");
        if(used<=0||used>(int)available) throw std::runtime_error("El decodificador devolvió un tamaño de frame inválido.");
        size_t take=std::min<size_t>(frame.size(),(size_t)(maxSamples-pcm.size()/info.channels)*info.channels); pcm.insert(pcm.end(),frame.begin(),frame.begin()+take);
        offset+=(size_t)used; superframeRemaining-=used; frameInSuperframe++; framesDecoded++;
        if(frameInSuperframe==info.framesInSuperframe){
            // ATRAC9 frames are variable-length inside a fixed-size superframe.
            // The unused tail is padding, not the start of the next frame.
            offset+=(size_t)superframeRemaining; superframeRemaining=info.superframeSize; frameInSuperframe=0;
        }
        if(framesDecoded>1000000) break;
    }
    if(pcm.empty()) throw std::runtime_error("El archivo no contiene frames ATRAC9 decodificables.");
    writeWav(out,info.samplingRate,info.channels,pcm);
    return "OK|"+std::to_string(info.samplingRate)+" Hz|"+std::to_string(info.channels)+" canal(es)|"+std::to_string(pcm.size()/info.channels)+" muestras";
}
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ps4theme_studio_NativeAudioEngine_nativeDecodeAt9File(JNIEnv* e,jclass,jstring i,jstring o,jint seconds){
 try { return e->NewStringUTF(decode(jstr(e,i),jstr(e,o),seconds).c_str()); }
 catch(const std::exception& x){ std::string s="ERROR|"+std::string(x.what()); return e->NewStringUTF(s.c_str()); }
 catch(...){ return e->NewStringUTF("ERROR|Error nativo desconocido al decodificar ATRAC9."); }
}
