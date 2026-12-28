#include "../f4_native_source_02/worker.h"
#include "../f4_h264_encoder_67/encoder.h"
#include <vector>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdlib>
extern "C" int iq4_f4_worker_cleanup_67(Iq4F4Worker02*);
static unsigned width,height;
static std::vector<uint8_t> rgb, filebytes;
extern "C" int iq4_parallel_test_affinity_69(void*p,size_t n){assert(n==128);memset(p,0,n);((unsigned char*)p)[0]=15;return 0;}
static unsigned offered,owned,claimed,released,fail_write;
static uint64_t tid=123;
extern "C" uint64_t iq4_f4_native_tid_02(void){return tid;}
extern "C" int iq4_f4_source_worker_claim_02(void*,Iq4F4OwnedFrame02*f){
 if(!offered)return IQ4_F4_SRC_EMPTY;assert(!owned);owned=1;offered=0;++claimed;
 for(size_t i=0;i<rgb.size();++i)rgb[i]=(uint8_t)((i/3+claimed*17)^(i/333));
 *f={};f->bytes=rgb.data();f->metadata.width=width;f->metadata.height=height;
 f->metadata.stride=width*3;f->metadata.bytes=(uint32_t)rgb.size();f->metadata.software_id=claimed;
 f->metadata.observed_completion_ns=1000000000ull+claimed*39000000ull+(claimed%3)*1000000ull;return IQ4_F4_SRC_OK;
}
extern "C" int iq4_f4_source_worker_release_02(void*,const Iq4F4OwnedFrame02*){assert(owned);owned=0;++released;memset(rgb.data(),0,rgb.size());return IQ4_F4_SRC_OK;}
extern "C" int iq4_f4_source_fence_02(void*){return owned?IQ4_F4_SRC_PENDING:IQ4_F4_SRC_OK;}
struct Iq4MoviePart66;
extern "C" int iq4_f4_movie_frame66(struct Iq4Mkv*,const struct Iq4MoviePart66*,enum Iq4MkvStatus*){return 0;}
static int read_stub(void*,uintptr_t,void*,size_t){return 0;}
static F3Io append(void*,const uint8_t*p,uint32_t n){assert(!owned);if(fail_write)return{F3_IO_FAIL,0};filebytes.insert(filebytes.end(),p,p+n);return{F3_IO_DONE,n};}
static F3Io patch(void*,uint64_t off,const uint8_t*p,uint32_t n){assert(!owned&&off+n<=filebytes.size());memcpy(filebytes.data()+off,p,n);return{F3_IO_DONE,n};}
int main(int argc,char**argv){assert(argc==4||argc==5);width=(unsigned)strtoul(argv[2],0,10);height=(unsigned)strtoul(argv[3],0,10);rgb.resize((size_t)width*height*3);std::vector<uint8_t>packet(16*1024*1024);Iq4F4Worker02 w={};int source=0;
 const unsigned frames=argc==5?(unsigned)strtoul(argv[4],0,10):4;
 assert(frames&&frames<=1000);
 uint8_t badavcc[512];uint32_t badn=0;assert(iq4_h264_open_67(&w,1920,1080,badavcc,512,&badn)==IQ4_H264_ARGUMENT_67);
 for(unsigned round=0;round<2;++round){Iq4Mkv m={};filebytes.clear();Iq4MkvIo io={0,append,patch};
  assert(iq4_mkv_begin(&m,&io,width,height,100000000,packet.size(),1000)==0);
  assert(iq4_f4_worker_init_02(&w,&source,&m,packet.data(),packet.size(),100,read_stub,0)==0);
  assert(iq4_f4_worker_pump_one_02(&w)==IQ4_F4_WORKER_EMPTY);
  for(unsigned j=0;j<frames;++j){offered=1;assert(iq4_f4_worker_pump_one_02(&w)==0);assert(!owned&&claimed==released);}
  assert(w.encoded==frames);assert(iq4_f4_worker_cleanup_67(&w)==0);assert(iq4_f4_worker_cleanup_67(&w)==0);
  assert(!iq4_h264_live_67());assert(iq4_mkv_seal(&m)==0);
  char name[1024];snprintf(name,sizeof name,"%s/worker%u.mp4",argv[1],round);FILE*f=fopen(name,"wb");assert(f);assert(fwrite(filebytes.data(),1,filebytes.size(),f)==filebytes.size());assert(fclose(f)==0);
 }
 // Synchronous file error still returns the source frame before codec cleanup.
 Iq4Mkv m={};filebytes.clear();Iq4MkvIo io={0,append,patch};assert(iq4_mkv_begin(&m,&io,width,height,100000000,packet.size(),1000)==0);
 assert(iq4_f4_worker_init_02(&w,&source,&m,packet.data(),packet.size(),100,read_stub,0)==0);
 fail_write=1;offered=1;assert(iq4_f4_worker_pump_one_02(&w)==IQ4_F4_WORKER_FILE_ERROR);assert(!owned&&claimed==released);
 assert(iq4_f4_worker_cleanup_67(&w)==0);assert(!iq4_h264_live_67());fail_write=0;
 // Empty stop leaves no codec owner and no publishable media; next session works.
 m={};filebytes.clear();assert(iq4_mkv_begin(&m,&io,width,height,100000000,packet.size(),1000)==0);
 assert(iq4_f4_worker_init_02(&w,&source,&m,packet.data(),packet.size(),100,read_stub,0)==0);
 assert(iq4_f4_worker_pump_one_02(&w)==IQ4_F4_WORKER_EMPTY);
 assert(iq4_f4_worker_cleanup_67(&w)==0);assert(!iq4_h264_live_67());assert(iq4_mkv_seal(&m)==IQ4_MKV_STATE);
 // Resume after both failed file and empty stop using a fresh transaction.
 m={};filebytes.clear();assert(iq4_mkv_begin(&m,&io,width,height,100000000,packet.size(),1000)==0);
 assert(iq4_f4_worker_init_02(&w,&source,&m,packet.data(),packet.size(),100,read_stub,0)==0);
 offered=1;assert(iq4_f4_worker_pump_one_02(&w)==0);assert(!owned&&claimed==released);
 assert(iq4_f4_worker_cleanup_67(&w)==0);assert(iq4_mkv_seal(&m)==0);
 char single[1024];snprintf(single,sizeof single,"%s/single.mp4",argv[1]);FILE*sf=fopen(single,"wb");assert(sf);assert(fwrite(filebytes.data(),1,filebytes.size(),sf)==filebytes.size());assert(fclose(sf)==0);
 // Limit refusal precedes both the next fragment and the duration patch.
 // The complete prefix still belongs to the ordinary finalization path.
 for(bool bytes:{false,true}){
  m={};filebytes.clear();
  assert(iq4_mkv_begin(&m,&io,width,height,100000000,packet.size(),bytes?1000:2)==0);
  assert(iq4_f4_worker_init_02(&w,&source,&m,packet.data(),packet.size(),100,read_stub,0)==0);
  for(unsigned i=0;i<2;++i){offered=1;assert(iq4_f4_worker_pump_one_02(&w)==IQ4_F4_WORKER_PACKET);}
  if(bytes)m.max_file_bytes=m.file_bytes+168;
  const auto before=filebytes;offered=1;
  assert(iq4_f4_worker_pump_one_02(&w)==IQ4_F4_WORKER_LIMIT157&&m.state==IQ4_MKV_WRITING);
  assert(!owned&&claimed==released&&w.encoded==2&&m.frames==2&&filebytes==before);
  assert(!iq4_f4_worker_cleanup_67(&w)&&!iq4_mkv_seal(&m));
  char name[1024];snprintf(name,sizeof name,"%s/limit-%s.mp4",argv[1],bytes?"bytes":"frames");
  FILE*out=fopen(name,"wb");assert(out);assert(fwrite(filebytes.data(),1,filebytes.size(),out)==filebytes.size());assert(!fclose(out));
 }
 printf("{\"real_worker_mux_sessions\":2,\"frames_each\":%u,\"claimed\":%u,\"released\":%u,\"file_error_cleanup\":true,\"worker_bytes\":%zu,\"camera_accessed\":false}\n",frames,claimed,released,sizeof w);
}
