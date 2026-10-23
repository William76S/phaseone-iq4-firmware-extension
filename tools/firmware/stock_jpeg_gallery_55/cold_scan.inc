/* Included by the active gallery implementation, after its native helpers.
 * No independent .o, guessed directory, retained search or new thread. */
struct ColdDirectory55 {
 uintptr_t cat,fs,dir;uint32_t card;char directory[220];
};
static int cold_directory_valid55(const char*s){
 const size_t n=strnlen(s,220);
 if(n<6||n>=220||memcmp(s,"DCIM/",5)||strstr(s,".."))return 0;
 for(size_t i=5;i<n;++i){const unsigned char c=(unsigned char)s[i];
  if(c<'!'||c>126||c=='/'||c=='\\')return 0;
 }return 1;
}
/* The native current-directory field is a C-string pointer. Neither its
 * allocation extent nor bytes after NUL are directory identity. Discover a
 * bounded NUL first, then verify only that exact prefix and zero our tail. */
static int cold_read_directory55(uintptr_t dir,char out[220]){
 memset(out,0,220);
 for(size_t n=0;n<220;++n){
  if(!rd(dir+n,out+n,1))return 0;
  if(!out[n]){
   char verify[220]={};
   return rd(dir,verify,n+1)&&!memcmp(out,verify,n+1)&&cold_directory_valid55(out);
  }
 }return 0;
}
static int directory_string_same130(uintptr_t dir,const char expected[220]){
 const size_t n=strnlen(expected,220);char now[220]={},verify[220]={};
 return n<220&&rd(dir,now,n+1)&&rd(dir,verify,n+1)&&
  !memcmp(now,verify,n+1)&&!memcmp(now,expected,n+1);
}
/* Pure reads: callers may hold the original recursive catalog mutex. */
static int cold_directory_same55(const ColdDirectory55*g){
 uintptr_t fs,dir;
 return !getHeld()&&g->cat==catalog55()&&card_fs(g->cat,g->card,&fs,&dir)&&
  fs==g->fs&&dir==g->dir&&directory_string_same130(dir,g->directory);
}
static int cold_guard55(void*v){
 auto*g=(ColdDirectory55*)v;
 return cold_directory_same55(g)&&
  iq4_stock_jpeg_gallery_card_guard_55(g->card)==1&&cold_directory_same55(g);
}
/* FindFirst=0 also means that the chosen DCIM folder does not yet exist.
 * Confirm the exact native-resolved directory before treating zero as empty.
 * This uses the same bound stock syscall port as the JPEG file reader. */
static int cold_directory_exists55(const ColdDirectory55*g){
 char path[260]={},expected[260]={};
 if(!cold_guard55((void*)g)||call(0x827348,g->fs,(uintptr_t)g->directory,(uintptr_t)path)!=1)return 0;
 const char*root=g->card==11?"/run/media/xqdcard/":"/run/media/sdcard/";
 const size_t rn=strlen(root),dn=strlen(g->directory);
 memcpy(expected,root,rn);memcpy(expected+rn,g->directory,dn+1);
 if(memcmp(path,expected,sizeof path)||!cold_guard55((void*)g))return 0;
#ifdef IQ4_JPEG_GALLERY_TEST
 extern int iq4_gallery_test_directory_55(const char*);
 const int exists=iq4_gallery_test_directory_55(path);
#else
 static_assert(sizeof(struct stat)==128&&offsetof(struct stat,st_mode)==16&&
               SYS_newfstatat==79&&AT_SYMLINK_NOFOLLOW==256,"AArch64 Linux directory stat ABI");
 struct stat status={};
 const int exists=iq4_gallery_syscall_55(SYS_newfstatat,(long)AT_FDCWD,(long)path,
   (long)&status,(long)AT_SYMLINK_NOFOLLOW,0L,0L)==0&&S_ISDIR(status.st_mode);
#endif
 return exists&&cold_guard55((void*)g);
}
static int cold_path55(const ColdDirectory55*g,const char*name,char out[260]){
 char relative[260]={};const size_t dn=strlen(g->directory),nn=strlen(name);
 if(!jpeg_name(name)||dn+nn+2>sizeof relative||!cold_guard55((void*)g))return 0;
 memcpy(relative,g->directory,dn);relative[dn]='/';memcpy(relative+dn+1,name,nn+1);
 memset(out,0,260);
 if(call(0x827348,g->fs,(uintptr_t)relative,(uintptr_t)out)!=1||
    !cold_guard55((void*)g))return 0;
 const char*root=g->card==11?"/run/media/xqdcard/":"/run/media/sdcard/";
 char expected[260]={};const size_t rn=strlen(root);
 if(rn+strlen(relative)+1>sizeof expected)return 0;
 memcpy(expected,root,rn);memcpy(expected+rn,relative,strlen(relative)+1);
 return !memcmp(out,expected,sizeof expected);
}
/* Reconcile identities after native rebuilding has removed or replaced its
 * nodes. An old freed node is only a token; it is never dereferenced here.
 * Existing RAW names and RAW presence bits are never adopted or changed. */
static int cold_reconcile55(const ColdDirectory55*g){
 Lock55 lock(g->cat+0x1c0);uintptr_t map;uint32_t count;
 if(!cold_directory_same55(g)||!catalog_shape(g->cat,&map,&count))return 0;
 for(auto&e:entries){
  if(e.catalog!=g->cat||e.state!=1||e.card!=g->card)continue;
  char path[260]={};const char*root=g->card==11?"/run/media/xqdcard/":"/run/media/sdcard/";
  const size_t rn=strlen(root),dn=strlen(g->directory),nn=strnlen(e.name,13);
  if(nn>=13||rn+dn+nn+2>sizeof path){e={};continue;}
  memcpy(path,root,rn);memcpy(path+rn,g->directory,dn);path[rn+dn]='/';
  memcpy(path+rn+dn+1,e.name,nn+1);
  bool found=false;
  if(!memcmp(path,e.path,sizeof path))for(uint32_t i=0;i<count;++i){
   uintptr_t p=call(0x48f4f0,map,i),node;char name[13];uint8_t flags;uint16_t attr;
   if(!name13(p,name)||!stable(p+0xe,&flags)||!stable(p+0x10,&attr)||
      !stable(p+0x20,&node))return 0;
   if(!memcmp(name,e.name,13)&&(flags==16||flags==0)&&!(attr&1)){
    /* A replacement node must be adopted only after probing its real JPEG,
     * never by transferring the former node's metadata identity here. */
    /* Preserve its previous token until the real-file probe succeeds;
     * snapshot rejects a different node or the cleared presence byte. */
    found=true;break;
   }
  }
  if(!found)e={};
 }return 1;
}
/* 2 appended, 4 changed JPEG presence/adopted JPEG, 1 unchanged,
 * 0 refusal. RAW nodes/names and RAW presence bits are never changed. */
static int insert_jpeg(const ColdDirectory55*g,const char*name,uint32_t timestamp){
 char path[260],raw[13];
 if(!cold_path55(g,name,path))return 0;
 memcpy(raw,name,13);memcpy(raw+strlen(raw)-4,".IIQ",5);
 Iq4JpegDecodeResult55 meta={};
 const int rc=iq4_stock_jpeg_probe_file_55(path,cold_guard55,(void*)g,&meta);
 uint32_t angle;if(rc< -1){setHeld();return 0;}
 if(rc!=1||!meta.source_width||!meta.source_height||
    !degrees(meta.source_orientation,&angle)||!cold_guard55((void*)g))return 0;
 Lock55 lock(g->cat+0x1c0);uintptr_t map,p;uint32_t count,max;
 if(!cold_directory_same55(g)||!catalog_shape(g->cat,&map,&count)||
    !stable(g->cat+0x1a8,&max))return 0;
 Entry55*e=find(g->cat,name);
 if(e&&(e->state!=1||e->card!=g->card||memcmp(e->path,path,sizeof path)))return 0;
 for(uint32_t i=0;i<count;++i){char existing[13];uint8_t flags;uint16_t attr;uintptr_t node;
  p=call(0x48f4f0,map,i);
  if(!name13(p,existing)||!stable(p+0xe,&flags))return 0;
  if(!memcmp(existing,raw,13)&&(flags&6)){
   /* Native 493598 uses the matching .IIQ basename and ORs 0x10 at
    * record+0xe (493898..4938c4). Here the actual JPEG was also probed
    * under its card lease. Keep its RAW renderer/node and every other bit;
    * do not register it as a standalone JPEG or touch RAW metadata. */
   if(flags&16)return 1;
   put<uint8_t>(p+0xe,(uint8_t)(flags|16));return 4;
  }
  if(memcmp(existing,name,13))continue;
  /* Native prepare_route clears bit16 globally. Only a pre-existing exact
   * registry path/card may restore that cleared byte after probing. An
   * unknown zero-flags native name is not permission to adopt a record. */
  if((flags!=16&&(flags!=0||!e))||!stable(p+0x10,&attr)||(attr&1)||!stable(p+0x20,&node))return 0;
  if(flags==0&&e->node&&e->node!=node)return 0;
  if(!e)e=vacant();if(!e)return 0;
  const bool unchanged=e->state==1&&e->node==node&&(flags&16)&&
   e->width==meta.source_width&&e->height==meta.source_height&&
   e->orientation==meta.source_orientation;
  Entry55 next={};next.catalog=g->cat;next.node=node;next.card=g->card;next.state=1;
  next.width=meta.source_width;next.height=meta.source_height;next.orientation=meta.source_orientation;
  memcpy(next.name,name,13);memcpy(next.path,path,sizeof path);*e=next;
  put<uint8_t>(p+0xe,(uint8_t)(flags|16));
  if(node&&!unchanged){call(0x48da14,node);call(0x48d9e4,node);put<uint8_t>(node+0x24,0);}
  return unchanged?1:4;
 }
 /* Reuse only this exact stale registry identity, never make duplicate
  * basename entries whose first match still points to a freed node. */
 if(!e)e=vacant();uint16_t attributes;uintptr_t node;uint8_t first,tail_flags;
 if(!e||count>=max||count>=call(0x48f4bc,map))return 0;
 p=call(0x48f4f0,map,count);
 if(!p||!stable(p,&first)||first||!stable(p+0xe,&tail_flags)||tail_flags||
    !stable(p+0x10,&attributes)||attributes||!stable(p+0x20,&node)||node)return 0;
 Entry55 next={};next.catalog=g->cat;next.card=g->card;next.state=1;
 next.width=meta.source_width;next.height=meta.source_height;next.orientation=meta.source_orientation;
 memcpy(next.name,name,13);memcpy(next.path,path,sizeof path);
 const uint32_t creation=(uint32_t)call(0x49037c,g->cat+0x4e0,0);
 memcpy((void*)p,name,13);put<uint8_t>(p+0xe,16);put<uint16_t>(p+0x10,0x20);
 put<uint32_t>(p+0x14,timestamp);put<uint32_t>(p+0x18,creation);*e=next;
 call(0x48ae68,g->cat,count+1);return 2;
}
struct ColdCandidate55 {char name[13];uint32_t timestamp;};
struct ColdWork55 {
 ColdDirectory55 directory;uint32_t count,index;ColdCandidate55 files[1024];
};
static ColdWork55 cold_work55;
static uint32_t cold_requests55,cold_active55,cold_running55;
static void cold_request55(){__atomic_fetch_or(&cold_requests55,3u,__ATOMIC_RELEASE);}
extern "C" void iq4_stock_jpeg_gallery_cold_dirty_55(uintptr_t cat){
 if(cat==catalog55()&&!getHeld())cold_request55();
}
extern "C" unsigned iq4_stock_jpeg_gallery_cold_pending_55(void){
 if(getHeld()||!catalog55())return 0;
 return (__atomic_load_n(&cold_requests55,__ATOMIC_ACQUIRE)|
         __atomic_load_n(&cold_active55,__ATOMIC_ACQUIRE))!=0;
}
class ColdRun55 {bool owns;public:
 ColdRun55():owns(false){uint32_t zero=0;owns=__atomic_compare_exchange_n(&cold_running55,&zero,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);}
 ~ColdRun55(){if(owns)__atomic_store_n(&cold_running55,0,__ATOMIC_RELEASE);}
 bool good()const{return owns;}
};
/* Discovery copies bounded names/timestamps only, then closes the native
 * search before this drain returns. It reads no JPEG entropy and never walks
 * other DCIM folders or the entire card. */
static int cold_discover55(ColdWork55*w){
 auto*g=&w->directory;
 /* Stock FindFirst is not a glob API. It stats and opens the exact directory,
  * then calls FindNext once. Adding a wildcard suffix produces a nonexistent literal path
  * and silently returns zero after a cold boot. */
 alignas(8) unsigned char file[0x150]={};bool constructed=false,search=false;
 try{call(0x48df80,(uintptr_t)file);constructed=true;search=true;
  int next=(int)call(0x826010,g->fs,(uintptr_t)g->directory,(uintptr_t)file);
  uintptr_t handle=0;
  /* Stock FindFirst can still return 1 when opendir failed; only the actual
   * FileInfo+140 handle proves enumeration opened. A genuine empty folder
   * retains a handle and differs from a transient failed search. */
  const bool opened=next==1&&stable((uintptr_t)file+0x140,&handle)&&handle;
  if(!opened)next=0;
  for(unsigned visits=0;next==1&&visits<65536&&w->count<1024&&cold_guard55(g);++visits){
   char name[13];uint32_t bytes;memcpy(&bytes,file+0x104,4);
   if(!file[0x108]&&bytes>64&&name13((uintptr_t)file,name)&&jpeg_name(name)){
    auto*c=&w->files[w->count++];memcpy(c->name,name,13);
    c->timestamp=(uint32_t)call(0x709be4,(uintptr_t)file+0x110);
   }
   next=(int)call(0x826080,g->fs,(uintptr_t)file);
  }
  call(0x826388,g->fs,(uintptr_t)file);search=false;
  call(0x48f36c,(uintptr_t)file);constructed=false;
  return opened&&cold_guard55(g)?1:0;
 }catch(...){setHeld();
  if(search)try{call(0x826388,g->fs,(uintptr_t)file);}catch(...){setHeld();}
  if(constructed)try{call(0x48f36c,(uintptr_t)file);}catch(...){setHeld();}
  return -1;
 }
}
static void cold_finish55(){cold_work55={};__atomic_store_n(&cold_active55,0,__ATOMIC_RELEASE);}
static void cold_forget_absent55(uintptr_t cat,uint32_t card){
 Lock55 lock(cat+0x1c0);
 /* Release only extension registry identities. Native records, RAW bits,
  * prepared retirement receipts and old node memory remain untouched. */
 for(auto&e:entries)if(e.state==1&&e.catalog==cat&&e.card==card)e={};
}
extern "C" int iq4_stock_jpeg_gallery_cold_reset_100(uint32_t card){
 if((card!=10&&card!=11)||!iq4_stock_card_worker_safe_100())return 0;
 if(getHeld()||!catalog55())return -1;
 ColdRun55 run;if(!run.good())return 0;
 try{
  /* Only copied identities/candidates are discarded here. The native format
   * has already retired its filesystem; no search, file or card token is
   * stored in ColdWork and no unknown borrower is forcibly released. */
  cold_forget_absent55(catalog55(),card);
  if(__atomic_load_n(&cold_active55,__ATOMIC_ACQUIRE)&&cold_work55.directory.card==card)cold_finish55();
  __atomic_fetch_or(&cold_requests55,card==11?2u:1u,__ATOMIC_RELEASE);
  return 1;
 }catch(...){setHeld();return -1;}
}
extern "C" int iq4_stock_jpeg_gallery_cold_drain_55(void){
 if(getHeld()||!catalog55())return -1;
 ColdRun55 run;if(!run.good())return 3;
 uint32_t active=__atomic_load_n(&cold_active55,__ATOMIC_ACQUIRE);
 if(!active){const uint32_t requested=__atomic_load_n(&cold_requests55,__ATOMIC_ACQUIRE);
  if(!requested)return 0;
  /* Complete XQD first so mirror basenames retain the primary true card. */
  active=(requested&2u)?2u:1u;
  __atomic_fetch_and(&cold_requests55,~active,__ATOMIC_ACQ_REL);
  cold_work55={};cold_work55.directory.cat=catalog55();
  cold_work55.directory.card=active==2u?11u:10u;
  __atomic_store_n(&cold_active55,active,__ATOMIC_RELEASE);
 }
 auto*w=&cold_work55;auto*g=&w->directory;
 unsigned changed=0,appended=0;uintptr_t notify_cat=0;
 try{const int present=iq4_stock_jpeg_gallery_card_present_55(g->card);
  if(present==0){cold_forget_absent55(g->cat,g->card);cold_finish55();
   return getHeld()?-1:iq4_stock_jpeg_gallery_cold_pending_55()?3:0;
  }
  if(present!=1)return 3;
  {Lease55 lease(g->card);if(!lease.good())return getHeld()?-1:3;
  if(!g->fs){
   if(!card_fs(g->cat,g->card,&g->fs,&g->dir)||
      !cold_read_directory55(g->dir,g->directory)){g->fs=0;g->dir=0;return 3;}
   if(!cold_directory_exists55(g)||!cold_reconcile55(g)){g->fs=0;g->dir=0;return 3;}
   const int discovery=cold_discover55(w);
   if(discovery!=1){if(discovery<0)return -1;
    __atomic_fetch_or(&cold_requests55,active,__ATOMIC_RELEASE);cold_finish55();return 3;}
  }
  for(unsigned batch=0;batch<4&&w->index<w->count&&cold_guard55(g);++batch){
   const auto&candidate=w->files[w->index++];
   const int rc=insert_jpeg(g,candidate.name,candidate.timestamp);
   if(rc==2){++changed;++appended;}else if(rc==4)++changed;
  }
  if(getHeld())return -1;
  if(!cold_guard55(g)){
   __atomic_fetch_or(&cold_requests55,active,__ATOMIC_RELEASE);cold_finish55();return 3;
  }
  if(appended){Lock55 lock(g->cat+0x1c0);
   if(!cold_directory_same55(g))return 3;
   call(0x48b828,g->cat); /* Original sort repairs real node indices. */
  }
  notify_cat=g->cat;
  if(w->index==w->count)cold_finish55();
  } /* Retire the actual requester before synchronous type-4 observers. */
  if(getHeld())return -1;
  if(changed)call(0x487ab8,notify_cat);
  return iq4_stock_jpeg_gallery_cold_pending_55()?3:0;
 }catch(...){setHeld();return -1;}
}
