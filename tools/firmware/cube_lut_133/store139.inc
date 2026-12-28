/* Included by import.cpp. The card library is read-only. Only named private
 * UBIFS records are written; three cache slots keep both committed
 * records intact while a replacement is written. Invalid private records are
 * quarantined once, without overwriting unknown bytes. */
struct Cache139 {unsigned slot=0,bytes=0,mode=3,strength=100,card=11,folder=0;uint64_t hash=0;char name[128]={};};
static constexpr size_t CacheMax139=116+65u*65u*65u*12u,ConfigBytes139=172;
static const char*const cache_names139[]={"iq4-lut139-0.bin","iq4-lut139-1.bin","iq4-lut139-2.bin"};
static const char config_name139[]="iq4-lut139.cfg",backup_name139[]="iq4-lut139.cfg.bak";
static unsigned file_sequence139;
enum {FsOpen139=1,FsRead139,FsWrite139,FsSync139,FsClose139,FsRename139,FsStat139,FsType139};
#ifdef IQ4_LUT_HOST133
extern "C" const char*iq4_lut_test_cache_root_139(void);
extern "C" int iq4_lut_test_fault_139(unsigned);
static int fault139(unsigned op){int e=iq4_lut_test_fault_139(op);if(e)errno=e;return e;}
#else
static int fault139(unsigned){return 0;}
#endif
static uint32_t le32_139(const uint8_t*p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void le32_139(uint8_t*p,uint32_t n){for(unsigned i=0;i<4;++i)p[i]=(uint8_t)(n>>(8*i));}
static uint64_t hash139(const void*data,size_t n){auto*p=(const uint8_t*)data;uint64_t h=UINT64_C(14695981039346656037);while(n--)h=(h^*p++)*UINT64_C(1099511628211);return h;}
static bool utf8_139(const char*s,size_t length){
 for(size_t i=0;i<length;){unsigned c=(uint8_t)s[i++],n=c<128?1:c>=194&&c<=223?2:c>=224&&c<=239?3:c>=240&&c<=244?4:0;
  if(!n||c<32||c==127||i+n-1>length)return false;unsigned v=c&((1u<<(7-n))-1u);
  for(unsigned j=1;j<n;++j){unsigned q=(uint8_t)s[i++];if((q&192)!=128)return false;v=(v<<6)|(q&63);}
  if((n==3&&(v<2048||(v>=0xd800&&v<=0xdfff)))||(n==4&&(v<65536||v>0x10ffff)))return false;
 }return true;
}
static bool leaf139(const char*s){
 const size_t n=strnlen(s,128);if(n<6||n>=128||s[0]=='.'||strchr(s,'/')||strchr(s,'\\')||!utf8_139(s,n))return false;
 const char*p=s+n-5;return p[0]=='.'&&(p[1]=='c'||p[1]=='C')&&(p[2]=='u'||p[2]=='U')&&(p[3]=='b'||p[3]=='B')&&(p[4]=='e'||p[4]=='E');
}
static int leaf_stat139(int d,const char*name,struct stat*s){
 if(fault139(FsStat139))return -1;
#ifdef IQ4_LUT_HOST133
 return fstatat(d,name,s,AT_SYMLINK_NOFOLLOW);
#else
 return (int)iq4_f3_original_syscall_03(SYS_newfstatat,d,name,s,AT_SYMLINK_NOFOLLOW);
#endif
}
static int sync139(int fd){
 if(fault139(FsSync139))return -1;
#ifdef IQ4_LUT_HOST133
 return fsync(fd);
#else
 return (int)iq4_f3_original_syscall_03(SYS_fsync,fd);
#endif
}
static long write139(int fd,const void*p,size_t n){
 if(fault139(FsWrite139))return -1;
#ifdef IQ4_LUT_HOST133
 return write(fd,p,n);
#else
 return iq4_f3_original_syscall_03(SYS_write,fd,p,n);
#endif
}
static int rename139(int d,const char*src,const char*dst,bool absent){
 if(fault139(FsRename139))return -1;
#ifdef IQ4_LUT_HOST133
 if(absent){struct stat s;if(!fstatat(d,dst,&s,AT_SYMLINK_NOFOLLOW)){errno=EEXIST;return -1;}}
 return renameat(d,src,d,dst);
#else
 return (int)iq4_f3_original_syscall_03(SYS_renameat2,d,src,d,dst,absent?1u:0u);
#endif
}
static void unlink139(int d,const char*name){
#ifdef IQ4_LUT_HOST133
 (void)unlinkat(d,name,0);
#else
 (void)iq4_f3_original_syscall_03(SYS_unlinkat,d,name,0);
#endif
}
static int cache_root139(){
#ifdef IQ4_LUT_HOST133
 if(fault139(FsType139))return -1;
 return open_file(AT_FDCWD,iq4_lut_test_cache_root_139(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
#else
 int a=open_file(AT_FDCWD,"/",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);if(a<0)return -1;
 int b=open_file(a,"mnt",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);int closed=close_file(a);
 if(b<0)return -1;if(closed){close_file(b);return -1;}
 int d=open_file(b,"qspi",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);closed=close_file(b);
 if(d<0)return -1;struct statfs fs{};
 if(closed||iq4_f3_original_syscall_03(SYS_fstatfs,d,&fs)||fs.f_type!=0x24051905){close_file(d);return -1;}return d;
#endif
}
static bool unchanged139(int d,const char*name,const struct stat&s,bool absent){struct stat now{};int rc=leaf_stat139(d,name,&now);return absent?rc<0&&error_code()==ENOENT:rc==0&&same(s,now);}
/* 1 valid regular file, 0 absent, -1 uncertain/invalid. Never follows links. */
static int read_record139(int d,const char*name,size_t max,uint8_t**out,size_t*n,struct stat*id){
 *out=nullptr;*n=0;struct stat before{},held{},after{};
 if(leaf_stat139(d,name,&before))return error_code()==ENOENT?0:-1;
 if(!S_ISREG(before.st_mode)||before.st_nlink!=1||before.st_size<=0||(uint64_t)before.st_size>max)return -1;
 int fd=open_file(d,name,O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);if(fd<0)return -1;
 uint8_t*bytes=nullptr;bool ok=!stat_file(fd,&held)&&same(before,held);
 const size_t size=(size_t)before.st_size;if(ok){bytes=(uint8_t*)malloc(size);ok=bytes;}
 size_t at=0;unsigned retries=0;
 while(ok&&at<size){size_t want=size-at;if(want>65536)want=65536;long got=read_file(fd,(char*)bytes+at,want);
  if(got<0&&error_code()==EINTR&&retries++<16)continue;if(got<=0||(size_t)got>want){ok=false;break;}at+=(size_t)got;}
 ok=ok&&iq4_settings_eof_157(fd,read_file,error_code,16)&&!stat_file(fd,&after)&&same(held,after)&&unchanged139(d,name,after,false);
 if(close_file(fd))ok=false;if(!ok){free(bytes);return -1;}*out=bytes;*n=size;if(id)*id=before;return 1;
}
static void encode_config139(const Cache139&c,uint8_t out[ConfigBytes139]){
 memset(out,0,ConfigBytes139);memcpy(out,"IQ4LUTC1",8);le32_139(out+8,1);le32_139(out+12,c.slot);le32_139(out+16,c.bytes);
 le32_139(out+20,c.mode);le32_139(out+24,c.strength);le32_139(out+28,c.card*2+c.folder);le32_139(out+32,(uint32_t)c.hash);le32_139(out+36,(uint32_t)(c.hash>>32));
 memcpy(out+40,c.name,strnlen(c.name,127));le32_139(out+168,(uint32_t)hash139(out,168));
}
static bool decode_config139(const uint8_t*p,size_t n,Cache139*c){
 if(n!=ConfigBytes139||memcmp(p,"IQ4LUTC1",8)||le32_139(p+8)!=1||le32_139(p+28)<20||le32_139(p+28)>23||le32_139(p+168)!=(uint32_t)hash139(p,168)||
    le32_139(p+12)>2||le32_139(p+16)<212||le32_139(p+16)>CacheMax139||le32_139(p+20)>3||le32_139(p+24)>100)return false;
 const char*name=(const char*)p+40;const size_t length=strnlen(name,128);
 if(!length||length>=128||!utf8_139(name,length))return false;
 for(size_t i=length+1;i<128;++i)if(name[i])return false;
 *c={};c->slot=le32_139(p+12);c->bytes=le32_139(p+16);c->mode=le32_139(p+20);c->strength=le32_139(p+24);
 c->card=le32_139(p+28)/2;c->folder=le32_139(p+28)%2;
 c->hash=(uint64_t)le32_139(p+32)|((uint64_t)le32_139(p+36)<<32);memcpy(c->name,name,length+1);return true;
}
static void hex139(char*p,unsigned n){static const char h[]="0123456789abcdef";for(unsigned i=0;i<8;++i)p[i]=h[(n>>(28-4*i))&15];}
static bool publish139(int d,const char*name,const uint8_t*p,size_t n,const struct stat&prior,bool absent){
 char temp[]=".iq4-lut139-00000000-00000000.tmp";
#ifdef IQ4_LUT_HOST133
 unsigned pid=(unsigned)getpid();
#else
 long native_pid=iq4_f3_original_syscall_03(SYS_getpid);if(native_pid<=0)return false;unsigned pid=(unsigned)native_pid;
#endif
 hex139(temp+12,pid);int fd=-1;
 for(unsigned i=0;i<16;++i){hex139(temp+21,++file_sequence139);fd=open_file(d,temp,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC|O_NOFOLLOW);if(fd>=0||error_code()!=EEXIST)break;}
 if(fd<0)return false;struct stat own{},done{};bool owned=!stat_file(fd,&own)&&S_ISREG(own.st_mode)&&own.st_nlink==1;
 bool ok=owned;size_t at=0;unsigned retries=0;
 while(ok&&at<n){size_t want=n-at;if(want>65536)want=65536;long got=write139(fd,p+at,want);
  if(got<0&&error_code()==EINTR&&retries++<16)continue;if(got<=0||(size_t)got>want){ok=false;break;}at+=(size_t)got;}
 ok=ok&&!sync139(fd)&&!stat_file(fd,&done)&&done.st_ino==own.st_ino&&done.st_dev==own.st_dev&&done.st_size==(off_t)n&&done.st_nlink==1;
 if(close_file(fd))ok=false;
 ok=ok&&unchanged139(d,temp,done,false)&&unchanged139(d,name,prior,absent);
 if(ok&&!rename139(d,temp,name,absent))return !sync139(d);
 struct stat left{};if(owned&&!leaf_stat139(d,temp,&left)&&left.st_ino==own.st_ino&&left.st_dev==own.st_dev)unlink139(d,temp);
 return false;
}
static int config_read139(int d,const char*name,Cache139*c,struct stat*id,uint8_t**bytes){
 size_t n=0;int r=read_record139(d,name,ConfigBytes139,bytes,&n,id);if(r==1&&!decode_config139(*bytes,n,c)){free(*bytes);*bytes=nullptr;return -1;}return r;
}
static int cache_load139(Cache139*c,Iq4Cube133**model){
 int d=cache_root139();if(d<0)return -1;int result=-1;
 for(const char*name:{config_name139,backup_name139}){
  Cache139 candidate;uint8_t*cfg=nullptr,*blob=nullptr;size_t n=0;int r=config_read139(d,name,&candidate,nullptr,&cfg);free(cfg);
  if(r==0){if(name==backup_name139&&result==0)break;if(name==config_name139)result=0;continue;}if(r!=1){result=-1;continue;}
  if(read_record139(d,cache_names139[candidate.slot],CacheMax139,&blob,&n,nullptr)==1&&n==candidate.bytes&&hash139(blob,n)==candidate.hash){
   *model=iq4_cube_decode_139(blob,n);if(*model){*c=candidate;result=name==backup_name139?2:1;free(blob);break;}}
  free(blob);result=-1;
 }
 if(close_file(d)){iq4_cube_free_133(*model);*model=nullptr;return -1;}return result;
}

/* Validate without allocating a decoded model. In particular an allocation
 * failure must never be mistaken for corruption and quarantine good data. */
static bool valid_blob139(const uint8_t*p,size_t n){
 if(!p||n<212||n>CacheMax139||memcmp(p,"IQ4LUTB1",8)||le32_139(p+8)!=n)return false;
 const unsigned side=le32_139(p+12);if(side<2||side>65||n!=116+(size_t)side*side*side*12)return false;
 uint32_t checksum=2166136261u;for(size_t i=0;i<n-4;++i)checksum=(checksum^p[i])*16777619u;
 if(le32_139(p+n-4)!=checksum)return false;
 const char*title=(const char*)p+40;size_t length=strnlen(title,65);
 if(!length||length>=65||!utf8_139(title,length))return false;
 for(size_t i=40+length+1;i<112;++i)if(p[i])return false;
 for(unsigned i=0;i<3;++i){uint32_t a=le32_139(p+16+4*i),b=le32_139(p+28+4*i);float lo,hi;memcpy(&lo,&a,4);memcpy(&hi,&b,4);
  if(!__builtin_isfinite(lo)||!__builtin_isfinite(hi)||lo<-1e6f||hi>1e6f||!(hi>lo)||!__builtin_isfinite(hi-lo))return false;}
 for(size_t i=112;i<n-4;i+=4){uint32_t raw=le32_139(p+i);float value;memcpy(&value,&raw,4);if(!__builtin_isfinite(value)||value<-1e6f||value>1e6f)return false;}
 return true;
}
/* -1 means uncertain I/O or an unsafe file type; 2 means positively invalid
 * contents in an exact private, singly linked regular file. Only 2 may be
 * quarantined. A transient read failure must leave the record alone. */
struct Record139 {
 int state=0;uint8_t*bytes=nullptr;size_t count=0;struct stat id{};uint64_t hash=0;
 ~Record139(){free(bytes);}
};
static void probe_record139(int d,const char*name,size_t maximum,Record139&r){
 if(leaf_stat139(d,name,&r.id)){r.state=error_code()==ENOENT?0:-1;return;}
 if(!S_ISREG(r.id.st_mode)||r.id.st_nlink!=1){r.state=-1;return;}
 if(r.id.st_size<=0||(uint64_t)r.id.st_size>maximum){r.state=2;return;}
 r.state=read_record139(d,name,maximum,&r.bytes,&r.count,&r.id);
 if(r.state==1)r.hash=hash139(r.bytes,r.count);
}
static bool quarantine139(int d,const char*name,const struct stat&id){
 if(!S_ISREG(id.st_mode)||id.st_nlink!=1)return false;
 char retained[64];int count=snprintf(retained,sizeof retained,"%s.invalid",name);
 if(count<=0||(size_t)count>=sizeof retained)return false;
 struct stat prior{};if(!leaf_stat139(d,retained,&prior)||error_code()!=ENOENT)return false;
 if(!unchanged139(d,name,id,false)||rename139(d,name,retained,true))return false;
 return !sync139(d);
}
static bool clear_invalid139(int d,const char*name,Record139&r){
 if(r.state!=2)return r.state>=0;
 if(!quarantine139(d,name,r.id))return false;r.state=0;r.id={};return true;
}
static bool pair139(const Record139&cfg,const Cache139&value,const Record139 blobs[3]){
 return cfg.state==1&&value.slot<3&&blobs[value.slot].state==1&&
  blobs[value.slot].count==value.bytes&&blobs[value.slot].hash==value.hash;
}
static bool cache_save139(Cache139&next,const uint8_t*new_blob,unsigned live_slot=3u,
                          bool*split_slots=nullptr){
 if(split_slots)*split_slots=false;
 int d=cache_root139();if(d<0)return false;
 struct Close139 {int d;~Close139(){if(d>=0)close_file(d);}}close{d};
 Record139 cfg[2],blobs[3];Cache139 values[2];
 const char*names[]={config_name139,backup_name139};
 for(unsigned i=0;i<2;++i){probe_record139(d,names[i],ConfigBytes139,cfg[i]);if(cfg[i].state<0)return false;
  if(cfg[i].state==1&&!decode_config139(cfg[i].bytes,cfg[i].count,&values[i]))cfg[i].state=2;}
 for(unsigned i=0;i<3;++i){
  // Editing display scope or strength never replaces a model. Validate
  // every referenced slot, including the prior backup and the live choice
  // after an unconfirmed directory sync. Imports still compare all bytes.
  if(!new_blob&&i!=next.slot&&!(cfg[0].state==1&&values[0].slot==i)&&
     !(cfg[1].state==1&&values[1].slot==i))continue;
  auto&blob=blobs[i];
  probe_record139(d,cache_names139[i],CacheMax139,blob);
  if(blob.state==1&&!valid_blob139(blob.bytes,blob.count))blob.state=2;
  if(!new_blob){free(blob.bytes);blob.bytes=nullptr;}
 }
 bool valid[2]={};
 for(unsigned i=0;i<2;++i)if(cfg[i].state==1){
  if(blobs[values[i].slot].state<0)return false; /* unreadable is not corrupt */
  valid[i]=pair139(cfg[i],values[i],blobs);if(!valid[i])cfg[i].state=2;
 }
 if(new_blob){
  // After a failed startup read, a new selection may still have a saved
  // scope and strength. Only trust a verified configuration/model pair.
  if(live_slot==3u){
   if(valid[0]||valid[1]){
    const auto&saved=values[valid[0]?0:1];
    if(next.mode)next.mode=saved.mode;
    next.strength=saved.strength;
   }else if(cfg[0].state||cfg[1].state)next.mode=0;
  }
  if(next.bytes>CacheMax139||!valid_blob139(new_blob,next.bytes)||hash139(new_blob,next.bytes)!=next.hash)return false;
  unsigned slot=3;
  /* Identical bytes may reuse even a referenced slot without changing it. */
  for(unsigned i=0;i<3;++i)if(blobs[i].state==1&&blobs[i].count==next.bytes&&blobs[i].hash==next.hash&&!memcmp(blobs[i].bytes,new_blob,next.bytes)){slot=i;break;}
  // A damaged slot can have an older quarantine record already. Prefer
  // a usable slot before attempting to quarantine any unreferenced blob.
  for(unsigned pass=0;pass<2&&slot==3;++pass)for(unsigned i=0;i<3;++i){
   if(i==live_slot||(valid[0]&&values[0].slot==i)||(valid[1]&&values[1].slot==i))continue;
   const int state=blobs[i].state;
   if(state>=0&&(state==2)==(pass==1)){slot=i;break;}
  }
  if(slot==3){
   if(split_slots&&live_slot<3&&blobs[live_slot].state==1&&valid[0]&&valid[1]&&
      values[0].slot!=values[1].slot&&values[0].slot!=live_slot&&values[1].slot!=live_slot)
    *split_slots=true;
   return false;
  }
  next.slot=slot;
  Record139&target=blobs[slot];
  if(target.state!=1||target.count!=next.bytes||target.hash!=next.hash||memcmp(target.bytes,new_blob,next.bytes)){
   if(!clear_invalid139(d,cache_names139[slot],target)||!publish139(d,cache_names139[slot],new_blob,next.bytes,target.id,target.state==0))return false;
  }
 }else if(next.slot>=3||blobs[next.slot].state!=1||blobs[next.slot].count!=next.bytes||blobs[next.slot].hash!=next.hash)return false;
 uint8_t bytes[ConfigBytes139];encode_config139(next,bytes);bool ok=true;
 if(valid[0]&&!memcmp(cfg[0].bytes,bytes,ConfigBytes139))ok=!sync139(d);
 else{
  /* A recovered backup stays untouched when current references bad data.
   * Do not promote a merely well-formed config into a known-good backup. */
  if(valid[0])ok=clear_invalid139(d,names[1],cfg[1])&&publish139(d,names[1],cfg[0].bytes,ConfigBytes139,cfg[1].id,cfg[1].state==0);
  if(ok)ok=clear_invalid139(d,names[0],cfg[0])&&publish139(d,names[0],bytes,ConfigBytes139,cfg[0].id,cfg[0].state==0);
 }
 if(close_file(d))ok=false;close.d=-1;return ok;
}
