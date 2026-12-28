#include "../f4_frame_write_66/vector.h"
#include "../f4_h264_mp4_67/h264_mp4.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>
static unsigned char disk[500000],hashbuf[65536],packet[500000];
static size_t used,closes,moves,reviewed; static int mode;
static struct F3SysResult ok(int64_t v){return (struct F3SysResult){v,0};}
static struct F3SysResult op(int root,const char*leaf,int write){
 assert(root==10); (void)leaf;
 if(write)used=0;
 else if(mode==1)disk[580]^=64; /* one-bit readback fault in PPS */
 else if(mode==2)disk[820]^=64; /* independent mdat readback fault */
 else if(mode==9)disk[used-1]^=1; /* corrupt the last timing CRC */
 return ok(write?11:12);
}
static struct F3SysResult statfd(int fd,struct F3FdStat*s){assert(fd==11||fd==12);*s=(struct F3FdStat){1,2,used,1,0100600,1,0};return ok(0);}
static struct F3SysResult statleaf(int root,const char*leaf,struct F3FdStat*s){assert(root==10);(void)leaf;return statfd(11,s);}
static struct F3SysResult wr(int fd,const void*b,uint32_t n){assert(fd==11 && used+n<=sizeof disk);memcpy(disk+used,b,n);used+=n;return ok(n);}
static struct F3SysResult pw(int fd,const void*b,uint32_t n,uint64_t off){
 assert(fd==11&&off+n<=used);
 if((mode==5&&off==554)||(mode==6&&off==562))return ok(0);
 memcpy(disk+off,b,n);return ok(n);
}
static struct F3SysResult rd(int fd,void*b,uint32_t n,uint64_t off){
 assert(fd==12&&off+n<=used&&off==reviewed);
 if(mode==8&&off==65536)--n;
 memcpy(b,disk+off,n);reviewed+=n;return ok(n);
}
static struct F3SysResult syncfd(int fd){assert(fd==11||fd==10);return ok(0);}
static struct F3SysResult closefd(int fd){assert(fd==11||fd==12);++closes;return ok(0);}
static struct F3SysResult mv(int root,const char*a,const char*b){assert(root==10&&a&&b);++moves;return ok(0);}
void f3_card_hold_05(struct F3Card05*c){c->hold=1;}
int f3_card_valid_05(struct F3Card05*c){return c&&!c->hold;}
struct F3SysResult iq4_f4_movie_writev66(int fd,const struct Iq4MoviePart66 p[3]){
 size_t start=used;
 for(int i=0;i<3;++i){
  if(mode==3&&i==1)break;
  wr(fd,p[i].bytes,p[i].count);
 }
 return ok(used-start);
}
/* Configuration from a synthetic 640x480 recording generated with the
 * project's encoder. Minimal slice prefixes exercise the mux and file
 * transaction, not the decoder. */
static const uint8_t config[]={0x01,0x42,0xc0,0x20,0xff,0xe1,0x00,0x11,0x67,0x42,0xc0,0x20,0x8c,0x68,0x0a,0x03,
 0xda,0x6a,0x02,0x1a,0x02,0x0f,0x08,0x84,0x6a,0x01,0x00,0x04,0x68,0xce,0x3c,0x80};
int main(void){
 struct F4MovieApi01 api={.fs={.open_leaf=op,.stat_fd=statfd,.stat_leaf=statleaf,.read_at=rd,.write=wr,.sync=syncfd,.close=closefd,.move_noreplace=mv},.write_at=pw};
 struct F3Card05 c={.jpeg_dir=10};
 struct F4Movie01 m={0};
 const int cases[]={0,1,2,3,4,5,6,7,8,9,0};
 for(unsigned i=0;i<sizeof cases/sizeof *cases;++i){
  mode=cases[i];moves=0;closes=0;reviewed=0;
  if(m.state){assert(m.files_closed&&m.state!=F4_MOVIE_HOLD);memset(&m,0,sizeof m);}
  assert(f4_movie_begin_01(&m,&c,&api,i+1,555,640,480,sizeof disk,sizeof packet,1200));
  assert(!iq4_mkv_h264_config_67(&m.mux,config,sizeof config));
  m.mux.active_level157=32;
  /* A fully occupied buffer followed by an additional sample
   * exceeds 3.2 and 4.0, but stays inside the 4.1 envelope. */
  if(mode>=4){m.mux.cpb_bits157[0]=20000000;m.mux.cpb_bits157[1]=25000000;}
  assert(!memcmp(disk+547,"avcC",4)&&disk[580]==0xce);
  const uint8_t idr[]={0,0,0,3,0x65,0xb8,0x80};
  for(unsigned j=0;j<(mode>=7?1200u:4u);++j){
   int status=iq4_mkv_h264_packet_67(&m.mux,idr,sizeof idr,1000000+j*UINT64_C(40000000),j+1,1);
   if(mode==3){assert(status==IQ4_MKV_IO);break;}
   assert(!status);
  }
  if(mode==3){assert(f4_movie_abort_01(&m)==F3_IO_DONE);assert(!moves&&closes==1);}
  else{
   if(mode==7){
    assert(f4_movie_finish_01(&m,packet+1,sizeof hashbuf,packet,sizeof packet)==F3_IO_FAIL);
    assert(m.state==F4_MOVIE_WRITING&&!reviewed&&!moves);
   }
   int result=f4_movie_finish_01(&m,hashbuf,sizeof hashbuf,packet,sizeof packet);
   if(mode==5||mode==6){
    assert(result==F3_IO_FAIL&&!m.published&&!m.structure_checked);
    assert(f4_movie_abort_01(&m)==F3_IO_DONE&&!moves&&closes==1);
    assert(m.files_closed&&!c.hold);continue;
   }
   if(mode==4)assert(disk[554]==41&&disk[562]==41&&m.mux.avcc[3]==41&&m.mux.avcc[11]==41);
   if(mode==0)assert(disk[554]==32&&disk[562]==32);
   if(mode==8)assert(reviewed>65536&&reviewed<used);
   else assert(reviewed==used);
   if(mode==1||mode==2||mode==8||mode==9){
    assert(result==F3_IO_FAIL&&!m.published&&!m.structure_checked);
    assert(f4_movie_abort_01(&m)==F3_IO_DONE&&!moves);
   }else assert(result==F3_IO_DONE&&moves==1&&m.published&&m.structure_checked);
   assert(closes==2);
  }
  assert(m.files_closed&&!c.hold);
  printf("mode=%d frames=%u checked=%u published=%u closed=%zu moves=%zu hold=%u\n",mode,m.mux.frames,m.structure_checked,m.published,closes,moves,c.hold);
 }
}
