#include "../f4_h264_mp4_67/h264_mp4.h"
#include "../f4_frame_write_66/vector.h"
#include <string.h>
struct Bytes {uint8_t b[2048];uint32_t n;};
static void be(struct Bytes*b,uint64_t n,unsigned k){for(unsigned i=k;i;--i)b->b[b->n++]=(uint8_t)(n>>(8*(i-1)));}
static void le(struct Bytes*b,uint64_t n,unsigned k){for(unsigned i=0;i<k;++i)b->b[b->n++]=(uint8_t)(n>>(8*i));}
/* Same reflected IEEE CRC32 as release65; immutable table, no lazy state. */
static const uint32_t crc_table66[256]={
 0x00000000u,0x77073096u,0xee0e612cu,0x990951bau,0x076dc419u,0x706af48fu,0xe963a535u,0x9e6495a3u,
 0x0edb8832u,0x79dcb8a4u,0xe0d5e91eu,0x97d2d988u,0x09b64c2bu,0x7eb17cbdu,0xe7b82d07u,0x90bf1d91u,
 0x1db71064u,0x6ab020f2u,0xf3b97148u,0x84be41deu,0x1adad47du,0x6ddde4ebu,0xf4d4b551u,0x83d385c7u,
 0x136c9856u,0x646ba8c0u,0xfd62f97au,0x8a65c9ecu,0x14015c4fu,0x63066cd9u,0xfa0f3d63u,0x8d080df5u,
 0x3b6e20c8u,0x4c69105eu,0xd56041e4u,0xa2677172u,0x3c03e4d1u,0x4b04d447u,0xd20d85fdu,0xa50ab56bu,
 0x35b5a8fau,0x42b2986cu,0xdbbbc9d6u,0xacbcf940u,0x32d86ce3u,0x45df5c75u,0xdcd60dcfu,0xabd13d59u,
 0x26d930acu,0x51de003au,0xc8d75180u,0xbfd06116u,0x21b4f4b5u,0x56b3c423u,0xcfba9599u,0xb8bda50fu,
 0x2802b89eu,0x5f058808u,0xc60cd9b2u,0xb10be924u,0x2f6f7c87u,0x58684c11u,0xc1611dabu,0xb6662d3du,
 0x76dc4190u,0x01db7106u,0x98d220bcu,0xefd5102au,0x71b18589u,0x06b6b51fu,0x9fbfe4a5u,0xe8b8d433u,
 0x7807c9a2u,0x0f00f934u,0x9609a88eu,0xe10e9818u,0x7f6a0dbbu,0x086d3d2du,0x91646c97u,0xe6635c01u,
 0x6b6b51f4u,0x1c6c6162u,0x856530d8u,0xf262004eu,0x6c0695edu,0x1b01a57bu,0x8208f4c1u,0xf50fc457u,
 0x65b0d9c6u,0x12b7e950u,0x8bbeb8eau,0xfcb9887cu,0x62dd1ddfu,0x15da2d49u,0x8cd37cf3u,0xfbd44c65u,
 0x4db26158u,0x3ab551ceu,0xa3bc0074u,0xd4bb30e2u,0x4adfa541u,0x3dd895d7u,0xa4d1c46du,0xd3d6f4fbu,
 0x4369e96au,0x346ed9fcu,0xad678846u,0xda60b8d0u,0x44042d73u,0x33031de5u,0xaa0a4c5fu,0xdd0d7cc9u,
 0x5005713cu,0x270241aau,0xbe0b1010u,0xc90c2086u,0x5768b525u,0x206f85b3u,0xb966d409u,0xce61e49fu,
 0x5edef90eu,0x29d9c998u,0xb0d09822u,0xc7d7a8b4u,0x59b33d17u,0x2eb40d81u,0xb7bd5c3bu,0xc0ba6cadu,
 0xedb88320u,0x9abfb3b6u,0x03b6e20cu,0x74b1d29au,0xead54739u,0x9dd277afu,0x04db2615u,0x73dc1683u,
 0xe3630b12u,0x94643b84u,0x0d6d6a3eu,0x7a6a5aa8u,0xe40ecf0bu,0x9309ff9du,0x0a00ae27u,0x7d079eb1u,
 0xf00f9344u,0x8708a3d2u,0x1e01f268u,0x6906c2feu,0xf762575du,0x806567cbu,0x196c3671u,0x6e6b06e7u,
 0xfed41b76u,0x89d32be0u,0x10da7a5au,0x67dd4accu,0xf9b9df6fu,0x8ebeeff9u,0x17b7be43u,0x60b08ed5u,
 0xd6d6a3e8u,0xa1d1937eu,0x38d8c2c4u,0x4fdff252u,0xd1bb67f1u,0xa6bc5767u,0x3fb506ddu,0x48b2364bu,
 0xd80d2bdau,0xaf0a1b4cu,0x36034af6u,0x41047a60u,0xdf60efc3u,0xa867df55u,0x316e8eefu,0x4669be79u,
 0xcb61b38cu,0xbc66831au,0x256fd2a0u,0x5268e236u,0xcc0c7795u,0xbb0b4703u,0x220216b9u,0x5505262fu,
 0xc5ba3bbeu,0xb2bd0b28u,0x2bb45a92u,0x5cb36a04u,0xc2d7ffa7u,0xb5d0cf31u,0x2cd99e8bu,0x5bdeae1du,
 0x9b64c2b0u,0xec63f226u,0x756aa39cu,0x026d930au,0x9c0906a9u,0xeb0e363fu,0x72076785u,0x05005713u,
 0x95bf4a82u,0xe2b87a14u,0x7bb12baeu,0x0cb61b38u,0x92d28e9bu,0xe5d5be0du,0x7cdcefb7u,0x0bdbdf21u,
 0x86d3d2d4u,0xf1d4e242u,0x68ddb3f8u,0x1fda836eu,0x81be16cdu,0xf6b9265bu,0x6fb077e1u,0x18b74777u,
 0x88085ae6u,0xff0f6a70u,0x66063bcau,0x11010b5cu,0x8f659effu,0xf862ae69u,0x616bffd3u,0x166ccf45u,
 0xa00ae278u,0xd70dd2eeu,0x4e048354u,0x3903b3c2u,0xa7672661u,0xd06016f7u,0x4969474du,0x3e6e77dbu,
 0xaed16a4au,0xd9d65adcu,0x40df0b66u,0x37d83bf0u,0xa9bcae53u,0xdebb9ec5u,0x47b2cf7fu,0x30b5ffe9u,
 0xbdbdf21cu,0xcabac28au,0x53b39330u,0x24b4a3a6u,0xbad03605u,0xcdd70693u,0x54de5729u,0x23d967bfu,
 0xb3667a2eu,0xc4614ab8u,0x5d681b02u,0x2a6f2b94u,0xb40bbe37u,0xc30c8ea1u,0x5a05df1bu,0x2d02ef8du,
};
static uint32_t crc(uint32_t c,const uint8_t *p,size_t n){while(n--)c=(c>>8)^crc_table66[(c^*p++)&255u];return c;}
static enum Iq4MkvStatus fail(struct Iq4Mkv *m,enum Iq4MkvStatus why){m->state=IQ4_MKV_FAILED;return why;}
static enum Iq4MkvStatus append(struct Iq4Mkv *m,const uint8_t *p,uint32_t n){
 uint32_t off=0;
 while(off<n){struct F3Io r=m->io.append(m->io.context,p+off,n-off);
  if(r.state!=F3_IO_DONE){m->state=r.state==F3_IO_FAIL?IQ4_MKV_FAILED:IQ4_MKV_UNKNOWN;return r.state==F3_IO_FAIL?IQ4_MKV_IO:IQ4_MKV_HOLD;}
  if(!r.value||r.value>n-off)return fail(m,IQ4_MKV_IO);
  off+=(uint32_t)r.value;m->file_bytes+=r.value;
 }
 return IQ4_MKV_OK;
}
struct Bits67 {uint8_t bytes[IQ4_H264_AVCC_LIMIT67];uint32_t count,bit;int bad;};
static uint32_t bits(struct Bits67*b,unsigned n){uint32_t v=0;if(n>32||b->bit>b->count*8||n>b->count*8-b->bit){b->bad=1;return 0;}while(n--){v=(v<<1)|((b->bytes[b->bit/8]>>(7-b->bit%8))&1);++b->bit;}return v;}
static uint32_t ue(struct Bits67*b){unsigned zeros=0;while(!bits(b,1)&&!b->bad){if(++zeros>30){b->bad=1;return 0;}}return b->bad?0:((UINT32_C(1)<<zeros)-1+bits(b,zeros));}
static int sps_geometry(const uint8_t*p,uint32_t n,uint32_t width,uint32_t height){
 struct Bits67 b={{0},0,0,0};unsigned zeros=0;
 if(!p||n<5||n>IQ4_H264_AVCC_LIMIT67||(p[0]&0x9f)!=7||p[1]!=66)return 0;
 for(uint32_t i=1;i<n;++i){if(zeros>=2&&p[i]==3){if(i+1>=n||p[i+1]>3)return 0;zeros=0;continue;}b.bytes[b.count++]=p[i];zeros=p[i]==0?zeros+1:0;}
 (void)bits(&b,8);(void)bits(&b,8);(void)bits(&b,8);(void)ue(&b); /* profile/constraints/level/SPS id */
 if(ue(&b)>12)return 0;uint32_t poc=ue(&b);if(poc==0){if(ue(&b)>12)return 0;}else if(poc!=2)return 0;
 if(ue(&b)>16)return 0;(void)bits(&b,1);uint32_t mw=ue(&b),mh=ue(&b);
 if(mw>4095||mh>4095||bits(&b,1)!=1)return 0; /* progressive baseline only */
 (void)bits(&b,1);uint32_t l=0,r=0,t=0,z=0;if(bits(&b,1)){l=ue(&b);r=ue(&b);t=ue(&b);z=ue(&b);}
 if(b.bad||l>65535||r>65535||t>65535||z>65535)return 0;
 uint64_t w=(uint64_t)(mw+1)*16,h=(uint64_t)(mh+1)*16,cw=(uint64_t)(l+r)*2,ch=(uint64_t)(t+z)*2;
 return cw<w&&ch<h&&w-cw==width&&h-ch==height;
}
static int avcc_config(const uint8_t*p,uint32_t n,uint32_t w,uint32_t h){
 if(!p||n<11||n>IQ4_H264_AVCC_LIMIT67||p[0]!=1||p[1]!=66||p[4]!=0xff||p[5]!=0xe1)return 0;
 uint32_t sn=((uint32_t)p[6]<<8)|p[7];if(sn<5||sn>n-8)return 0;
 if(p[1]!=p[9]||p[2]!=p[10]||p[3]!=p[11]||!sps_geometry(p+8,sn,w,h))return 0;
 uint32_t off=8+sn;if(n-off<3||p[off++]!=1)return 0;uint32_t pn=((uint32_t)p[off]<<8)|p[off+1];off+=2;
 return pn>=2&&pn==n-off&&(p[off]&0x9f)==8;
}
static int slice_without_reordering(const uint8_t*p,uint32_t n,int idr){
 struct Bits67 b={{0},0,0,0};unsigned zeros=0;
 /* Slice type is at the beginning of RBSP; bounded prefix, no payload walk. */
 for(uint32_t i=1;i<n&&b.count<64;++i){if(zeros>=2&&p[i]==3){if(i+1>=n||p[i+1]>3)return 0;zeros=0;continue;}b.bytes[b.count++]=p[i];zeros=p[i]==0?zeros+1:0;}
 (void)ue(&b);uint32_t type=ue(&b);return !b.bad&&type<=9&&(type%5==2||(!idr&&type%5==0));
}
static int avcc_packet(const uint8_t*p,uint32_t n,int*key,uint32_t width,uint32_t height){
 if(!p||!key||n<6)return 0;uint32_t off=0,vcl=0,nals=0;int idr=-1;
 while(off<n){if(n-off<5||++nals>4096)return 0;uint32_t size=((uint32_t)p[off]<<24)|((uint32_t)p[off+1]<<16)|((uint32_t)p[off+2]<<8)|p[off+3];off+=4;
  if(!size||size>n-off||(p[off]&0x80))return 0;uint8_t type=p[off]&31;
  if(type==1||type==5){int k=type==5;if((idr>=0&&idr!=k)||!slice_without_reordering(p+off,size,k))return 0;idr=k;++vcl;}
  else if(type==7){if(!sps_geometry(p+off,size,width,height))return 0;}
  else if(type!=6&&type!=7&&type!=8&&type!=9&&type!=12)return 0;
  off+=size;
 }
 if(!vcl)return 0;*key=idr;return 1;
}
static uint64_t rbe(const uint8_t*p,unsigned n){uint64_t v=0;while(n--)v=(v<<8)|*p++;return v;}
static uint64_t rle(const uint8_t*p,unsigned n){uint64_t v=0;for(unsigned i=0;i<n;++i)v|=(uint64_t)p[i]<<(8*i);return v;}
static uint32_t open_box(struct Bytes*b,const char name[4]){uint32_t at=b->n;be(b,0,4);memcpy(b->b+b->n,name,4);b->n+=4;return at;}
static void close_box(struct Bytes*b,uint32_t at){uint32_t n=b->n-at;for(unsigned i=0;i<4;++i)b->b[at+i]=(uint8_t)(n>>(24-8*i));}
static void zero(struct Bytes*b,unsigned n){memset(b->b+b->n,0,n);b->n+=n;}
static void matrix(struct Bytes*b){be(b,0x10000,4);zero(b,12);be(b,0x10000,4);zero(b,12);be(b,0x40000000,4);}
struct Header67 {uint32_t duration[4],avcc_offset,avcc_length_offset;};
static struct Bytes header(uint32_t w,uint32_t h,const uint8_t*avcc,uint32_t n,struct Header67*o){
 struct Bytes b={{0},0};memset(o,0,sizeof*o);uint32_t ftyp=open_box(&b,"ftyp");be(&b,0x69736f6d,4);be(&b,0x200,4);be(&b,0x69736f6d,4);be(&b,0x69736f36,4);be(&b,0x61766331,4);be(&b,0x6d703431,4);close_box(&b,ftyp);
 uint32_t moov=open_box(&b,"moov"),mvhd=open_box(&b,"mvhd");be(&b,0x01000000,4);zero(&b,16);be(&b,IQ4_MP4_TIMESCALE67,4);o->duration[0]=b.n;zero(&b,8);be(&b,0x10000,4);be(&b,0x100,2);zero(&b,10);matrix(&b);zero(&b,24);be(&b,2,4);close_box(&b,mvhd);
 uint32_t trak=open_box(&b,"trak"),tkhd=open_box(&b,"tkhd");be(&b,0x01000007,4);zero(&b,16);be(&b,1,4);zero(&b,4);o->duration[1]=b.n;zero(&b,8);zero(&b,16);matrix(&b);be(&b,(uint64_t)w<<16,4);be(&b,(uint64_t)h<<16,4);close_box(&b,tkhd);
 uint32_t mdia=open_box(&b,"mdia"),mdhd=open_box(&b,"mdhd");be(&b,0x01000000,4);zero(&b,16);be(&b,IQ4_MP4_TIMESCALE67,4);o->duration[2]=b.n;zero(&b,8);be(&b,0x55c4,2);zero(&b,2);close_box(&b,mdhd);
 uint32_t hdlr=open_box(&b,"hdlr");zero(&b,8);be(&b,0x76696465,4);zero(&b,12);memcpy(b.b+b.n,"VideoHandler",13);b.n+=13;close_box(&b,hdlr);
 uint32_t minf=open_box(&b,"minf"),vmhd=open_box(&b,"vmhd");be(&b,1,4);zero(&b,8);close_box(&b,vmhd);
 uint32_t dinf=open_box(&b,"dinf"),dref=open_box(&b,"dref");zero(&b,4);be(&b,1,4);uint32_t url=open_box(&b,"url ");be(&b,1,4);close_box(&b,url);close_box(&b,dref);close_box(&b,dinf);
 uint32_t stbl=open_box(&b,"stbl"),stsd=open_box(&b,"stsd");zero(&b,4);be(&b,1,4);uint32_t avc1=open_box(&b,"avc1");zero(&b,6);be(&b,1,2);zero(&b,16);be(&b,w,2);be(&b,h,2);be(&b,0x480000,4);be(&b,0x480000,4);zero(&b,4);be(&b,1,2);zero(&b,32);be(&b,24,2);be(&b,0xffff,2);
 uint32_t cfg=open_box(&b,"avcC");o->avcc_length_offset=cfg;o->avcc_offset=b.n;if(n){memcpy(b.b+b.n,avcc,n);b.n+=n;}close_box(&b,cfg);close_box(&b,avc1);close_box(&b,stsd);
 uint32_t stts=open_box(&b,"stts");zero(&b,8);close_box(&b,stts);uint32_t stsc=open_box(&b,"stsc");zero(&b,8);close_box(&b,stsc);uint32_t stsz=open_box(&b,"stsz");zero(&b,12);close_box(&b,stsz);uint32_t stco=open_box(&b,"stco");zero(&b,8);close_box(&b,stco);close_box(&b,stbl);close_box(&b,minf);close_box(&b,mdia);close_box(&b,trak);
 uint32_t mvex=open_box(&b,"mvex"),mehd=open_box(&b,"mehd");be(&b,0x01000000,4);o->duration[3]=b.n;zero(&b,8);close_box(&b,mehd);uint32_t trex=open_box(&b,"trex");zero(&b,4);be(&b,1,4);be(&b,1,4);zero(&b,12);close_box(&b,trex);close_box(&b,mvex);close_box(&b,moov);return b;
}
static enum Iq4MkvStatus patch_bytes(struct Iq4Mkv*m,uint64_t at,uint64_t value,unsigned n){
 struct Bytes b={{0},0};be(&b,value,n);unsigned off=0;
 while(off<n){struct F3Io r=m->io.patch(m->io.context,at+off,b.b+off,n-off);if(r.state!=F3_IO_DONE){m->state=r.state==F3_IO_FAIL?IQ4_MKV_FAILED:IQ4_MKV_UNKNOWN;return r.state==F3_IO_FAIL?IQ4_MKV_IO:IQ4_MKV_HOLD;}if(!r.value||r.value>n-off)return fail(m,IQ4_MKV_IO);off+=(unsigned)r.value;}
 return IQ4_MKV_OK;
}
/* The four duration fields are before/after avcC. Header length lets seal
 * reconstruct offsets without storing any external owner or changing ABI. */
static struct Header67 header_offsets(uint32_t w,uint32_t h,uint32_t config_n){struct Header67 o;uint8_t dummy[IQ4_H264_AVCC_LIMIT67]={0};(void)header(w,h,dummy,config_n,&o);return o;}
enum Iq4MkvStatus iq4_mkv_begin(struct Iq4Mkv*m,const struct Iq4MkvIo*io,uint32_t w,uint32_t h,uint64_t max_file,uint32_t max_packet,uint32_t max_frames){
 if(!m||!io||!io->append||!io->patch||!w||!h||w>65500||h>65500||!max_frames||max_frames>1000000||max_packet<16||max_packet>32u*1024u*1024u||max_file<4096||max_file>UINT64_C(4294967295))return IQ4_MKV_ARGUMENT;
 if(m->state!=IQ4_MKV_IDLE)return IQ4_MKV_STATE;*m=(struct Iq4Mkv){0};m->io=*io;m->width=w;m->height=h;m->max_file_bytes=max_file;m->max_packet_bytes=max_packet;m->max_frames=max_frames;m->state=IQ4_MKV_WRITING;return IQ4_MKV_OK;
}
enum Iq4MkvStatus iq4_mkv_h264_config_67(struct Iq4Mkv*m,const uint8_t*avcc,uint32_t n){
 if(!m)return IQ4_MKV_ARGUMENT;if(m->state==IQ4_MKV_UNKNOWN)return IQ4_MKV_HOLD;if(m->state!=IQ4_MKV_WRITING||m->file_bytes||m->frames)return IQ4_MKV_STATE;if(!avcc_config(avcc,n,m->width,m->height))return fail(m,IQ4_MKV_PACKET);
 struct Header67 o;struct Bytes b=header(m->width,m->height,avcc,n,&o);
 /* Low 32 bits: avcC length; high 32 bits: final observed duration in ticks.
  * segment_size_offset is repurposed as preceding trun duration offset. */
 _Static_assert(sizeof m->avcc==IQ4_H264_AVCC_LIMIT67,"decoder configuration bound");
 memcpy(m->avcc,avcc,n);
 m->segment_start=n;return append(m,b.b,b.n);
}
static const uint8_t timing_uuid[16]={0xdd,0x95,0x1e,0x8d,0x7d,0xe5,0x4d,0x47,0xa8,0x83,0x63,0xd9,0x47,0x5a,0xa6,0x1b};
static struct Bytes fragment(uint32_t bytes,uint32_t seq,uint64_t dts,int key){
 struct Bytes b={{0},0};uint32_t moof=open_box(&b,"moof"),mfhd=open_box(&b,"mfhd");zero(&b,4);be(&b,seq,4);close_box(&b,mfhd);uint32_t traf=open_box(&b,"traf"),tfhd=open_box(&b,"tfhd");be(&b,0x020000,4);be(&b,1,4);close_box(&b,tfhd);uint32_t tfdt=open_box(&b,"tfdt");be(&b,0x01000000,4);be(&b,dts,8);close_box(&b,tfdt);uint32_t trun=open_box(&b,"trun");be(&b,0x000701,4);be(&b,1,4);be(&b,108,4);zero(&b,4);be(&b,bytes,4);be(&b,key?0x02000000:0x01010000,4);close_box(&b,trun);close_box(&b,traf);close_box(&b,moof);be(&b,(uint64_t)bytes+8,4);be(&b,0x6d646174,4);return b;
}
/* H.264 A.3.1 and Table A-1, Baseline. Each sample consumes bits from a
 * full CPB replenished at the indicated bits/us. Count even AVCC length
 * fields against the smaller VCL allowance. The resulting rate/buffer
 * floor does not change encoded samples or assert a complete HRD test. */
static void rate_floor157(struct Iq4Mkv*m,uint32_t bytes,uint64_t delta_us){
 static const struct {unsigned level,bits_us,capacity;} limits[]={
  {32,20,20000000},{40,20,25000000},{41,50,62500000},{50,135,135000000},
  {51,240,240000000},{61,480,480000000},{62,800,800000000}
 };
 _Static_assert(sizeof limits/sizeof *limits==sizeof m->cpb_bits157/sizeof(uint64_t),"CPB entries");
 if(!m->active_level157)return;
 for(unsigned i=0;i<sizeof limits/sizeof *limits;++i){
  if(limits[i].level<m->active_level157)continue;
  const uint64_t paid=delta_us*limits[i].bits_us;
  const uint64_t prior=m->cpb_bits157[i];
  const uint64_t used=(prior>paid?prior-paid:0)+(uint64_t)bytes*8;
  m->cpb_bits157[i]=used;
  if(used>limits[i].capacity&&i+1<sizeof limits/sizeof *limits)
   m->active_level157=limits[i+1].level;
 }
}
enum Iq4MkvStatus iq4_mkv_h264_packet_67(struct Iq4Mkv*m,const uint8_t*packet,uint32_t n,uint64_t ns,uint64_t local,int is_idr){
 if(!m)return IQ4_MKV_ARGUMENT;if(m->state==IQ4_MKV_UNKNOWN)return IQ4_MKV_HOLD;if(m->state!=IQ4_MKV_WRITING)return IQ4_MKV_STATE;
 if(!m->file_bytes||!packet||n<6||n>m->max_packet_bytes||!ns)return fail(m,IQ4_MKV_PACKET);
 if(m->frames&&(ns<=m->last_observed_ns||local<=m->last_local_sequence))return fail(m,IQ4_MKV_ORDER);
 if(m->file_bytes>m->max_file_bytes||m->frames>m->max_frames)return fail(m,IQ4_MKV_LIMIT);
 /* No part of this fragment, including the preceding duration patch, has
  * been written yet. A complete prefix can still be sealed and verified. */
 if(m->frames==m->max_frames||(uint64_t)n+168>m->max_file_bytes-m->file_bytes)
  return m->frames?IQ4_MKV_LIMIT:fail(m,IQ4_MKV_LIMIT);
 int key=0;if(!avcc_packet(packet,n,&key,m->width,m->height)||key!=is_idr||(!m->frames&&!key))return fail(m,IQ4_MKV_PACKET);
 uint64_t first=m->frames?m->first_observed_ns:ns,dts=(ns-first)/1000,delta=0;enum Iq4MkvStatus rc;
 if(m->frames){uint64_t previous=(m->last_observed_ns-first)/1000;delta=dts-previous;if(!delta||delta>UINT32_MAX)return fail(m,IQ4_MKV_ORDER);rc=patch_bytes(m,m->segment_size_offset,delta,4);if(rc!=IQ4_MKV_OK)return rc;}
 struct Bytes prefix=fragment(n,m->frames+1,dts,key),timing={{0},0},journal={{0},0};
 memcpy(timing.b,"IQ4T",4);timing.n=4;le(&timing,2,4);le(&timing,ns,8);le(&timing,local,8);le(&timing,2,4);le(&timing,n,4);le(&timing,~crc(crc(0xffffffffu,packet,n),timing.b,32),4);
 uint32_t box=open_box(&journal,"uuid");memcpy(journal.b+journal.n,timing_uuid,16);journal.n+=16;memcpy(journal.b+journal.n,timing.b,timing.n);journal.n+=timing.n;close_box(&journal,box);
 uint64_t duration_at=m->file_bytes+88;const struct Iq4MoviePart66 parts[3]={{prefix.b,prefix.n},{packet,n},{journal.b,journal.n}};
 if(iq4_f4_movie_frame66(m,parts,&rc)){if(rc!=IQ4_MKV_OK)return rc;}else{rc=append(m,prefix.b,prefix.n);if(rc!=IQ4_MKV_OK)return rc;rc=append(m,packet,n);if(rc!=IQ4_MKV_OK)return rc;rc=append(m,journal.b,journal.n);if(rc!=IQ4_MKV_OK)return rc;}
 rate_floor157(m,n,delta);
 m->first_observed_ns=first;m->last_observed_ns=ns;m->last_local_sequence=local;m->segment_size_offset=duration_at;m->segment_start=(m->segment_start&UINT32_MAX)|(delta<<32);++m->frames;return IQ4_MKV_OK;
}
enum Iq4MkvStatus iq4_mkv_packet(struct Iq4Mkv*m,const uint8_t*packet,uint32_t n,uint64_t ns,uint64_t local){
 if(!m)return IQ4_MKV_ARGUMENT;if(m->state==IQ4_MKV_UNKNOWN)return IQ4_MKV_HOLD;if(m->state!=IQ4_MKV_WRITING)return IQ4_MKV_STATE;int key=0;if(!avcc_packet(packet,n,&key,m->width,m->height))return fail(m,IQ4_MKV_PACKET);return iq4_mkv_h264_packet_67(m,packet,n,ns,local,key);
}
enum Iq4MkvStatus iq4_mkv_seal(struct Iq4Mkv*m){
 if(!m)return IQ4_MKV_ARGUMENT;if(m->state==IQ4_MKV_UNKNOWN)return IQ4_MKV_HOLD;if(m->state!=IQ4_MKV_WRITING||!m->frames)return IQ4_MKV_STATE;
 uint32_t config_n=(uint32_t)m->segment_start,last_delta=(uint32_t)(m->segment_start>>32);if(config_n>IQ4_H264_AVCC_LIMIT67||config_n<11)return fail(m,IQ4_MKV_PACKET);if(!last_delta)last_delta=1;
 enum Iq4MkvStatus rc=patch_bytes(m,m->segment_size_offset,last_delta,4);if(rc!=IQ4_MKV_OK)return rc;
 uint64_t last=(m->last_observed_ns-m->first_observed_ns)/1000;if(last>UINT64_MAX-last_delta)return fail(m,IQ4_MKV_LIMIT);struct Header67 o=header_offsets(m->width,m->height,config_n);
 /* The initial moov has empty sample tables. Its mvhd/tkhd/mdhd duration
  * describes zero initial samples, not the later moof samples. AVFoundation
  * adds nonzero initial track/media duration to the fragments (release67
  * doubled playback). Only mehd carries the complete fragmented duration. */
 if(m->active_level157>m->avcc[3]){
  if(config_n<12||m->avcc[3]!=m->avcc[11]||m->active_level157>62)return fail(m,IQ4_MKV_PACKET);
  rc=patch_bytes(m,o.avcc_offset+3,m->active_level157,1);if(rc!=IQ4_MKV_OK)return rc;
  rc=patch_bytes(m,o.avcc_offset+11,m->active_level157,1);if(rc!=IQ4_MKV_OK)return rc;
  m->avcc[3]=m->avcc[11]=(uint8_t)m->active_level157;
 }
 rc=patch_bytes(m,o.duration[3],last+last_delta,8);if(rc!=IQ4_MKV_OK)return rc;m->state=IQ4_MKV_SEALED;return IQ4_MKV_OK;
}
static enum Iq4MkvScanStatus read_exact(struct Iq4MkvScan*s,uint64_t at,uint8_t*p,uint32_t n){
 if(s->hold)return IQ4_MKV_SCAN_HOLD;if(at>s->file_bytes||n>s->file_bytes-at)return IQ4_MKV_SCAN_FORMAT;uint32_t off=0;while(off<n){struct F3Io r=s->reader.read_at(s->reader.context,at+off,p+off,n-off);if(r.state!=F3_IO_DONE){if(r.state!=F3_IO_FAIL){s->hold=1;return IQ4_MKV_SCAN_HOLD;}return IQ4_MKV_SCAN_IO;}if(!r.value||r.value>n-off)return IQ4_MKV_SCAN_IO;off+=(uint32_t)r.value;}return IQ4_MKV_SCAN_PACKET;
}
static enum Iq4MkvScanStatus scan_header(struct Iq4MkvScan*s,uint64_t*duration,const struct Iq4Mkv*writer){
 struct Header67 o;struct Bytes empty=header(s->width,s->height,0,0,&o);uint8_t actual[2048];
 enum Iq4MkvScanStatus rc=read_exact(s,0,actual,o.avcc_offset);if(rc!=IQ4_MKV_SCAN_PACKET)return rc;uint32_t length=(uint32_t)rbe(actual+o.avcc_length_offset,4);if(length<19||length-8>IQ4_H264_AVCC_LIMIT67)return IQ4_MKV_SCAN_FORMAT;uint32_t n=length-8,total=empty.n+n;
 rc=read_exact(s,o.avcc_offset,actual+o.avcc_offset,total-o.avcc_offset);if(rc!=IQ4_MKV_SCAN_PACKET)return rc;
 /* Structural validation alone could accept a different, still parseable
  * PPS. A sealed file must contain exactly the configuration we wrote. */
 if(writer&&(n!=(uint32_t)writer->segment_start||memcmp(actual+o.avcc_offset,writer->avcc,n)))
  return IQ4_MKV_SCAN_FORMAT;
 if(!avcc_config(actual+o.avcc_offset,n,s->width,s->height))return IQ4_MKV_SCAN_FORMAT;struct Bytes expected=header(s->width,s->height,actual+o.avcc_offset,n,&o);
 *duration=rbe(actual+o.duration[3],8);for(unsigned i=0;i<4;++i){if(rbe(actual+o.duration[i],8)!=(i==3?*duration:0))return IQ4_MKV_SCAN_FORMAT;memset(actual+o.duration[i],0,8);}
 if(expected.n!=total||memcmp(actual,expected.b,total))return IQ4_MKV_SCAN_FORMAT;s->offset=total;return IQ4_MKV_SCAN_PACKET;
}
enum Iq4MkvScanStatus iq4_mkv_scan_begin(struct Iq4MkvScan*s,const struct Iq4MkvReader*r,uint64_t bytes,uint32_t w,uint32_t h,uint32_t limit){
 if(!s||!r||!r->read_at||!w||!h||w>65500||h>65500||bytes>UINT64_C(4294967295)||limit<16||limit>32u*1024u*1024u||s->offset||s->hold)return IQ4_MKV_SCAN_ARGUMENT;*s=(struct Iq4MkvScan){0};s->reader=*r;s->file_bytes=bytes;s->width=w;s->height=h;s->packet_limit=limit;uint64_t duration=0;return scan_header(s,&duration,NULL);
}
enum Iq4MkvScanStatus iq4_mp4_validate_seal_67(const struct Iq4Mkv*m,const struct Iq4MkvReader*r,uint64_t bytes){
 if(!m||!r||!r->read_at||m->state!=IQ4_MKV_SEALED||!m->frames||bytes!=m->file_bytes)return IQ4_MKV_SCAN_ARGUMENT;struct Iq4MkvScan s={0};s.reader=*r;s.file_bytes=bytes;s.width=m->width;s.height=m->height;uint64_t duration=0;enum Iq4MkvScanStatus rc=scan_header(&s,&duration,m);if(rc!=IQ4_MKV_SCAN_PACKET)return rc;uint32_t last=(uint32_t)(m->segment_start>>32);if(!last)last=1;return duration==(m->last_observed_ns-m->first_observed_ns)/1000+last?IQ4_MKV_SCAN_PACKET:IQ4_MKV_SCAN_FORMAT;
}
enum Iq4MkvScanStatus iq4_mkv_scan_next(struct Iq4MkvScan*s,uint8_t*packet,uint32_t cap,uint32_t*bytes,uint64_t*ns,uint64_t*local){
 if(!s||!packet||!bytes||!ns||!local||!s->offset)return IQ4_MKV_SCAN_ARGUMENT;*bytes=0;*ns=0;*local=0;if(s->hold)return IQ4_MKV_SCAN_HOLD;if(s->ended)return IQ4_MKV_SCAN_END;
 if(s->offset>s->file_bytes||s->file_bytes-s->offset<108){s->ended=1;return IQ4_MKV_SCAN_END;}uint8_t p[108],t[60];enum Iq4MkvScanStatus rc=read_exact(s,s->offset,p,108);if(rc!=IQ4_MKV_SCAN_PACKET)return rc;
 uint32_t n=(uint32_t)rbe(p+92,4),duration=(uint32_t)rbe(p+88,4),flags=(uint32_t)rbe(p+96,4);uint64_t dts=rbe(p+60,8);int key=flags==0x02000000;
 struct Bytes expected=fragment(n,s->frames+1,dts,key);memset(p+88,0,4);
 if(n<6||n>s->packet_limit||!duration||(flags!=0x02000000&&flags!=0x01010000)||memcmp(p,expected.b,108)){s->ended=1;return IQ4_MKV_SCAN_END;}
 if(cap<n)return IQ4_MKV_SCAN_ARGUMENT;if((uint64_t)n+168>s->file_bytes-s->offset){s->ended=1;return IQ4_MKV_SCAN_END;}
 rc=read_exact(s,s->offset+108,packet,n);if(rc!=IQ4_MKV_SCAN_PACKET)return rc;rc=read_exact(s,s->offset+108+n,t,60);if(rc!=IQ4_MKV_SCAN_PACKET)return rc;
 uint64_t stamp=rle(t+32,8),id=rle(t+40,8),first=s->frames?s->first_ns:stamp;int packet_key=0;
 if(rbe(t,4)!=60||memcmp(t+4,"uuid",4)||memcmp(t+8,timing_uuid,16)||memcmp(t+24,"IQ4T",4)||rle(t+28,4)!=2||rle(t+48,4)!=2||rle(t+52,4)!=n||rle(t+56,4)!=(uint64_t)~crc(crc(0xffffffffu,packet,n),t+24,32)||!stamp||stamp<first||(s->frames&&(stamp<=s->last_ns||id<=s->last_local_sequence))||dts!=(stamp-first)/1000||!avcc_packet(packet,n,&packet_key,s->width,s->height)||key!=packet_key||(!s->frames&&!key)){s->ended=1;return IQ4_MKV_SCAN_END;}
 uint64_t next=s->offset+n+168;
 if(next==s->file_bytes){uint64_t gap=s->frames?dts-(s->last_ns-first)/1000:1;if(duration!=gap){s->ended=1;return IQ4_MKV_SCAN_END;}}
 else if(s->file_bytes-next>=108){uint8_t peek[108];rc=read_exact(s,next,peek,108);if(rc!=IQ4_MKV_SCAN_PACKET)return rc;uint64_t next_dts=rbe(peek+60,8);if(rbe(peek,4)!=100||memcmp(peek+4,"moof",4)||next_dts<=dts||next_dts-dts!=duration){s->ended=1;return IQ4_MKV_SCAN_END;}}
 s->offset=next;s->first_ns=first;s->last_ns=stamp;s->last_local_sequence=id;++s->frames;*bytes=n;*ns=stamp;*local=id;return IQ4_MKV_SCAN_PACKET;
}
