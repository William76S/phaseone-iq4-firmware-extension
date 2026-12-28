#define IQ4_STOCK_JPEG_PUBLISH_HOST 1
#include "publish.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

enum {NORMAL,FULL,INTERRUPT,FILE_SYNC,DIR_SYNC,GUARD_LOST,MOVE_BEFORE,MOVE_AFTER,
      MOVE_ROOT,CLOSE_FAILED,SWAP_MOUNT};
static unsigned scenario,syncs,writes,guards;
static const char target[]="DCIM/100PHASE/IMG0001.JPG";
static const unsigned char jpeg[]={0xff,0xd8,0xff,0xd9};
static void move_folder(void){
 assert(!rename("DCIM/100PHASE","DCIM/retained"));
 assert(!mkdir("DCIM/100PHASE",0700));
}
int iq4_stock_publish_host_fault(unsigned op){
 if(op==P_WRITE){
  ++writes;
  if(scenario==FULL)return ENOSPC;
  if(scenario==INTERRUPT&&writes==1)return EINTR;
 }
 if(op==P_SYNC){
  ++syncs;
  if((scenario==FILE_SYNC&&syncs==1)||(scenario==DIR_SYNC&&syncs==2))return EIO;
  if(scenario==MOVE_AFTER&&syncs==2)move_folder();
 }
 if(scenario==CLOSE_FAILED&&op==P_CLOSE&&syncs==2)return EIO;
 return 0;
}
int iq4_stock_publish_host_mount(int fd,uint64_t*out){
 struct stat a,b;assert(!stat("/",&a)&&!fstat(fd,&b));
 *out=same(&a,&b)?1:(scenario==SWAP_MOUNT&&syncs?3:2);
 return 1;
}
static int guard(void){
 ++guards;
 if(guards==4){
  if(scenario==MOVE_BEFORE)move_folder();
  if(scenario==MOVE_ROOT){
   assert(!rename("DCIM","old"));
   assert(!mkdir("DCIM",0700)&&!mkdir("DCIM/100PHASE",0700));
  }
 }
 return scenario!=GUARD_LOST||guards!=3;
}
static void original(const char*p){
 int fd=open(p,O_WRONLY|O_CREAT|O_EXCL,0600);
 assert(fd>=0&&write(fd,"old",3)==3&&!close(fd));
}
static void preserved(const char*p){
 char buf[4];int fd=open(p,O_RDONLY);
 assert(fd>=0&&read(fd,buf,4)==3&&!memcmp(buf,"old",3)&&!close(fd));
}
static void temp_name(char out[128],const char*dir,unsigned seq){
 assert(snprintf(out,128,"%s/.iq4-stock-jpeg-%u-%u.tmp",dir,(unsigned)getpid(),seq)<128);
}
static int publish(unsigned mode,Iq4JpegFileId157*out){
 scenario=mode;syncs=writes=guards=0;
 return iq4_stock_jpeg_publish_identified_157(".",target,jpeg,sizeof jpeg,guard,out);
}
int main(void){
 char root[]="/tmp/iq4-publish-XXXXXX",tmp[128];
 assert(mkdtemp(root)&&!chdir(root));
 assert(!mkdir("DCIM",0700)&&!mkdir("DCIM/100PHASE",0700));
 temp_name(tmp,"DCIM/100PHASE",1);original(tmp);
 Iq4JpegFileId157 id={0};
 assert(publish(NORMAL,&id)==1&&syncs==2&&serial==2);
 preserved(tmp);assert(!unlink(tmp));
 int fd=open(target,O_RDONLY);assert(fd>=0);
 assert(iq4_stock_jpeg_matches_157("./",target,&id,fd));
 assert(iq4_stock_jpeg_matches_157(".",target,&id,-1));
 Iq4JpegFileId157 observed={0};
 assert(iq4_stock_jpeg_identify_157(target,&observed)&&!memcmp(&id,&observed,sizeof id));
 assert(!rename(target,"saved"));
 assert(!iq4_stock_jpeg_identify_157(target,&observed)&&!observed.mount);
 assert(publish(NORMAL,NULL)==1);
 assert(iq4_stock_jpeg_identify_157(target,&observed)&&observed.inode!=id.inode);
 assert(!iq4_stock_jpeg_matches_157(".",target,&id,fd));
 assert(!unlink(target)&&!rename("saved",target));
 assert(iq4_stock_jpeg_matches_157(".",target,&id,fd));
 scenario=SWAP_MOUNT;assert(!iq4_stock_jpeg_matches_157(".",target,&id,fd));
 assert(!close(fd)&&!unlink(target));
 original(target);assert(publish(NORMAL,&id)==0&&!id.inode);
 preserved(target);assert(!unlink(target));
 assert(publish(FULL,&id)==0&&!id.inode&&access(target,F_OK)<0);
 assert(publish(INTERRUPT,&id)==1&&writes==2&&id.inode);assert(!unlink(target));
 assert(publish(FILE_SYNC,&id)==0&&!id.inode&&access(target,F_OK)<0);
 assert(publish(DIR_SYNC,&id)==-1&&!id.inode&&!unlink(target));
 assert(publish(CLOSE_FAILED,&id)==-1&&!id.inode&&!unlink(target));
 for(unsigned mode=GUARD_LOST;mode<=SWAP_MOUNT;++mode){
  if(mode==CLOSE_FAILED)continue;
  assert(publish(mode,&id)==-1&&!id.inode&&access(target,F_OK)<0);
  if(mode==MOVE_AFTER)assert(!unlink("DCIM/retained/IMG0001.JPG"));
  else{
   temp_name(tmp,mode==MOVE_BEFORE?"DCIM/retained":mode==MOVE_ROOT?"old/100PHASE":"DCIM/100PHASE",serial);
   assert(!unlink(tmp));
  }
  if(mode==MOVE_BEFORE||mode==MOVE_AFTER)assert(!rmdir("DCIM/retained"));
  if(mode==MOVE_ROOT)assert(!rmdir("old/100PHASE")&&!rmdir("old"));
 }
 for(unsigned i=1;i<=32;++i){temp_name(tmp,"DCIM/100PHASE",i);original(tmp);}
 serial=0;assert(publish(NORMAL,&id)==0&&serial==32&&!id.inode&&access(target,F_OK)<0);
 for(unsigned i=1;i<=32;++i){temp_name(tmp,"DCIM/100PHASE",i);preserved(tmp);assert(!unlink(tmp));}
 assert(!rmdir("DCIM/100PHASE")&&!rmdir("DCIM")&&!chdir("/")&&!rmdir(root));
 puts("PASS staged and final collisions, IO, missing guard, moved DCIM/folder before and after rename, mount and open-file identity");
}
