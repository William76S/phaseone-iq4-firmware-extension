/* Native-format lifecycle fixture; no device, filesystems or mkfs. */
#define IQ4_FORMAT_HOST100
#include "runtime.cpp"
#include <assert.h>
#include <map>
#include <vector>
#include <stdexcept>
#include <functional>
#include <stdio.h>
#include <stdlib.h>

struct Memory100 {uintptr_t base;size_t bytes;};
static std::vector<Memory100> memory100;
static std::map<uintptr_t,unsigned char> code100;
static uintptr_t queue100,manager100,groups100[2],objects100[2],worker_base100;
static unsigned installation100,current_ui100,unsaved100[2],selected_mode100;
static unsigned constructors100,shows100,hides100,destructors100,setters100,formats100;
static unsigned stock_begin100,stock_commit100,stock_end100,standby_begin100,standby_ready100,standby_end100;
static unsigned stock_mask100,stock_frozen100,successful100,standby_serial100;
static uint32_t standby_owned100;
static int stock_begin_result100,stock_commit_result100,native_result100;
static unsigned ready_after100,commit_after100,pause_calls100;
static uint64_t now100,pause_advance100;
static bool pause_good100,standby_begin_good100,throw_show100,throw_hide100,throw_format100,throw_set100,set_then_throw100;
static std::function<void()> on_pause100;
static uint64_t commit_delay157;
static unsigned bit100(unsigned c){assert(c==10||c==11);return 1u<<(c-10);}
static uintptr_t allocate100(size_t bytes){void *p=calloc(1,bytes);assert(p);memory100.push_back({(uintptr_t)p,bytes});return (uintptr_t)p;}
template<class T> static void put100(uintptr_t p,T v){memcpy((void*)p,&v,sizeof v);}
template<class T> static T get100(uintptr_t p){T v;memcpy(&v,(void*)p,sizeof v);return v;}
extern "C" int format100_read(uintptr_t p,void *out,size_t n){
    for(const auto &m:memory100)if(p>=m.base&&p+n>=p&&p+n<=m.base+m.bytes){memcpy(out,(void*)p,n);return 1;}
    auto *b=(unsigned char*)out;for(size_t i=0;i<n;++i){auto it=code100.find(p+i);if(it==code100.end())return 0;b[i]=it->second;}return 1;
}
extern "C" uintptr_t format100_hook_target(unsigned i){assert(i<7);return 0xa00000+0x100*i;}
extern "C" uint64_t format100_clock(){return now100;}
extern "C" int format100_pause(){
    ++pause_calls100;if(on_pause100){auto f=on_pause100;on_pause100={};f();}
    now100+=pause_advance100;return pause_good100?1:0;
}
extern "C" uint32_t iq4_extensions_installation_stage_02(){return installation100;}
extern "C" int iq4_f4_native_current_02(uintptr_t *q){if(!current_ui100)return 0;*q=queue100;return 1;}
extern "C" int iq4_stock_card_maintenance_begin_100(uint32_t c){
    ++stock_begin100;if(stock_begin_result100!=1||(stock_mask100&bit100(c)))return 0;stock_mask100|=bit100(c);return 1;
}
extern "C" int iq4_stock_card_maintenance_commit_100(uint32_t c){
    now100+=commit_delay157;
    ++stock_commit100;assert(stock_mask100&bit100(c));
    if(stock_commit100<commit_after100)return 0;
    if(stock_commit_result100==1)stock_frozen100=c;return stock_commit_result100;
}
extern "C" void iq4_stock_card_maintenance_end_100(uint32_t c,unsigned success){
    ++stock_end100;assert(success<=1&&(stock_mask100&bit100(c)));
    if(stock_frozen100==c)stock_frozen100=0;
    stock_mask100&=~bit100(c);successful100+=success;
}
extern "C" uint32_t iq4_standby_maintenance_begin_100(){
    ++standby_begin100;if(!standby_begin_good100||standby_owned100)return 0;
    standby_owned100=++standby_serial100;return standby_owned100;
}
extern "C" int iq4_standby_maintenance_ready_100(uint32_t t){
    ++standby_ready100;assert(t&&t==standby_owned100);return standby_ready100>=ready_after100;
}
extern "C" void iq4_standby_maintenance_end_100(uint32_t t){
    ++standby_end100;assert(t&&t==standby_owned100);standby_owned100=0;
}
static void constructor100(void *p,const char *name,void *manager,void *group,const char *label){
    ++constructors100;assert(p&&name&&label&&(uintptr_t)manager==manager100);
    assert((uintptr_t)group==groups100[0]||(uintptr_t)group==groups100[1]);
    put100<uintptr_t>((uintptr_t)p,0xb9bf98);put100<uintptr_t>((uintptr_t)p+0x238,(uintptr_t)group);
}
static unsigned count_reads157,shown_count157;
static std::function<void()> before_count157,after_count157;
static void native_show100(void *p){
    assert(p);++shows100;
    const auto dto=get100<uintptr_t>((uintptr_t)p+0x238)+0x388;
    if(before_count157)before_count157();
    shown_count157=iq4_format_unsaved_157(dto);
    if(after_count157)after_count157();
    if(throw_show100)throw std::runtime_error("show100");
}
static void native_hide100(void *p){assert(p);++hides100;if(throw_hide100)throw std::runtime_error("hide100");}
static void native_dtor100(void *p){assert(p);++destructors100;}
static uint32_t unsaved_get100(uintptr_t dto){
    ++count_reads157;
    for(unsigned i=0;i<2;++i)if(dto==groups100[i]+0x388)return unsaved100[i];assert(false);return 0;
}
static void bool_set100(void *p,unsigned v){
    ++setters100;assert(v<=1&&((uintptr_t)p==groups100[0]+0x7d8||(uintptr_t)p==groups100[1]+0x7d8));
    if(!throw_set100||set_then_throw100)put100<unsigned char>((uintptr_t)p+0xc0,v);
    if(throw_set100)throw std::runtime_error("setter100");
}
static unsigned bool_get100(void *p){return get100<unsigned char>((uintptr_t)p+0xc0);}
static int native_format100(uintptr_t base){
    ++formats100;assert(base==worker_base100&&phase157(reservation157)==Formatting&&standby_owned100&&stock_frozen100==card157(reservation157));
    if(throw_format100)throw std::runtime_error("format100");return native_result100;
}
extern "C" uintptr_t format100_target(uintptr_t p){
    switch(p){
    case 0x524060:return (uintptr_t)&constructor100;
    case 0x5245d8:return (uintptr_t)&native_show100;
    case 0x524840:return (uintptr_t)&native_hide100;
    case 0x4f8f60:return (uintptr_t)&native_dtor100;
    case 0x414b28:return (uintptr_t)&unsaved_get100;
    case 0x4149b0:return (uintptr_t)&bool_set100;
    case 0x41497c:return (uintptr_t)&bool_get100;
    case 0x900e18:return (uintptr_t)&native_format100;
    default:assert(false);return 0;
    }
}
static void reset100(){
    commit_delay157=0;
    for(auto m:memory100)free((void*)m.base);memory100.clear();code100.clear();
    dialogs[0]={};dialogs[1]={};memset(table,0,sizeof table);table_ready=pin_checked=pin_good=0;reservation157=0;
    constructors100=shows100=hides100=destructors100=setters100=formats100=0;
    stock_begin100=stock_commit100=stock_end100=standby_begin100=standby_ready100=standby_end100=0;
    stock_mask100=stock_frozen100=successful100=standby_serial100=standby_owned100=0;
    stock_begin_result100=stock_commit_result100=native_result100=1;
    ready_after100=commit_after100=1;pause_calls100=0;now100=UINT64_C(1000000000);pause_advance100=UINT64_C(10000000);
    pause_good100=standby_begin_good100=true;throw_show100=throw_hide100=throw_format100=throw_set100=set_then_throw100=false;on_pause100={};
    installation100=100;current_ui100=1;selected_mode100=1;unsaved100[0]=unsaved100[1]=0;
    queue100=allocate100(0x1d0);manager100=allocate100(0x800);worker_base100=allocate100(0x400);
    put100<uintptr_t>(queue100,0xb91f48);put100<uintptr_t>(queue100+0x1c8,manager100);
    put100<uintptr_t>(manager100,0xb8f358);put100<uintptr_t>(manager100+8,queue100);
    for(unsigned i=0;i<2;++i){
        groups100[i]=allocate100(0x1600);objects100[i]=allocate100(0x2b8);
        put100<uintptr_t>(groups100[i],0xbca228);put100<unsigned char>(groups100[i]+0x13f3,i?4:2);
        put100<uintptr_t>(groups100[i]+0x7d8,0x9f18e0);
        put100<uintptr_t>(groups100[i]+0x388,0xc22df8);
    }
    for(const auto &p:format_pins100)for(unsigned i=0;i<p.size;++i)code100[p.va+i]=p.bytes[i];
    const uintptr_t sites[]={0x4f056c,0x4f0604,0x524a7c,0x524fbc,0x901f68,0x46bb1c,0x5245f0};
    for(unsigned i=0;i<7;++i){uint32_t op=0x94000000|((uint32_t)(((int64_t)format100_hook_target(i)-(int64_t)sites[i])/4)&0x3ffffff);
        for(unsigned b=0;b<4;++b)code100[sites[i]+b]=(unsigned char)(op>>(b*8));}
}
static void construct_both100(){
    iq4_format_xqd_ctor_100((void*)objects100[0],"FormatXqd",(void*)manager100,(void*)groups100[0],"XQD");
    iq4_format_sd_ctor_100((void*)objects100[1],"FormatSd",(void*)manager100,(void*)groups100[1],"SD");
    assert(constructors100==2&&dialogs[0].object==(void*)objects100[0]&&dialogs[1].object==(void*)objects100[1]);
    assert(get100<uintptr_t>(objects100[0])==(uintptr_t)&table[2]&&get100<uintptr_t>(objects100[1])==(uintptr_t)&table[2]);
    assert(table[2+0x158/8]==(uintptr_t)&show&&table[2+0x160/8]==(uintptr_t)&hide);
    assert(!stock_begin100&&!standby_begin100&&phase157(reservation157)==Idle&&!stock_mask100&&!standby_owned100);
}
static void clean100(unsigned mode_before){
    assert(phase157(reservation157)==Idle&&!card157(reservation157)&&!token157(reservation157)&&!standby_owned100&&!stock_frozen100&&selected_mode100==mode_before);
}
static int run100(unsigned selected){return selected==11?iq4_format_xqd_100(worker_base100):iq4_format_sd_100(worker_base100);}
static void failures100(){
    for(unsigned fail=0;fail<9;++fail){
        reset100();
        if(fail==0){code100[format_pins100[0].va]^=1;}
        if(fail==1){code100[0x901f68]^=4;}
        if(fail==2)stock_begin_result100=0;
        if(fail==3)standby_begin_good100=false;
        if(fail==4)now100=0;
        if(fail==5){ready_after100=10000;pause_advance100=UINT64_C(30000000000);}
        if(fail==6){commit_after100=10000;pause_advance100=UINT64_C(30000000000);}
        if(fail==7)stock_commit_result100=-1;
        if(fail==8){ready_after100=10000;pause_good100=false;}
        stock_mask100=bit100(10); // A foreign SD owner must survive every XQD failure.
        assert(run100(11)==2&&!formats100&&stock_mask100==bit100(10));clean100(1);
        if(fail<2)assert(!stock_begin100&&!standby_begin100&&!stock_end100);
        if(fail==2)assert(!standby_begin100&&!stock_end100);
        if(fail==3)assert(stock_end100==1&&!standby_end100);
        if(fail>=4)assert(stock_end100==1&&standby_end100==1);
    }
}
int main(){
    for(unsigned selected:{10u,11u}){
        for(uint64_t wait:{UINT64_C(29999999999),UINT64_C(30000000000),UINT64_C(31000000000)}){
            reset100();ready_after100=2;pause_advance100=wait;
            const bool allowed=wait<UINT64_C(30000000000);
            assert(run100(selected)==(allowed?1:2)&&formats100==(unsigned)allowed);
            assert(stock_end100==1&&standby_end100==1&&!stock_mask100);clean100(1);
        }
        reset100();commit_delay157=UINT64_C(30000000000);
        assert(run100(selected)==2&&!formats100&&stock_end100==1&&standby_end100==1);
        clean100(1);
    }
    for(unsigned next:{0u,1u}){
        reset100();construct_both100();show((void*)objects100[0]);
        const uint64_t observed=reservation157;
        assert(phase157(observed)==Shown&&card157(observed)==11);
        hide((void*)objects100[0]);show((void*)objects100[next]);
        const uint64_t newer=reservation157;
        assert(token157(newer)!=token157(observed));
        assert(!transition157(observed,reservation_for157(token157(observed),11,Formatting)));
        release(11,Shown,token157(observed),0);
        assert(reservation157==newer&&stock_mask100==bit100(next?10:11)&&!formats100);
        hide((void*)objects100[next]);assert(!stock_mask100&&standby_end100==2);clean100(1);
    }
    reset100();construct_both100();
    for(unsigned i=0;i<2;++i){
        show((void*)objects100[i]);assert(phase157(reservation157)==Shown&&card157(reservation157)==(i?10u:11u)&&stock_mask100==bit100(card157(reservation157)));
        hide((void*)objects100[i]);clean100(1);assert(!stock_mask100&&!formats100);
    }
    assert(shows100==2&&hides100==2&&stock_begin100==2&&stock_end100==2);
    reset100();construct_both100();unsaved100[0]=3;
    show((void*)objects100[0]);assert(shows100==1&&phase157(reservation157)==Idle&&!stock_begin100&&!standby_begin100);
    hide((void*)objects100[0]);clean100(1);assert(!stock_end100);

    // Maintenance follows the native branch even if the property changes
    // again before the original Show returns.
    for(unsigned i:{0u,1u})for(unsigned before:{0u,1u})for(unsigned during:{0u,1u,2u})for(unsigned after:{0u,1u}){
        reset100();construct_both100();unsaved100[i]=before;count_reads157=0;
        before_count157=[&](){unsaved100[i]=during;};
        after_count157=[&](){unsaved100[i]=after;};
        show((void*)objects100[i]);
        assert(shown_count157==during&&count_reads157==1&&!showing157);
        assert(phase157(reservation157)==(during?Idle:Shown));
        assert(standby_begin100==!during&&stock_begin100==!during);
        hide((void*)objects100[i]);clean100(1);assert(!stock_mask100&&!formats100);
        before_count157={};after_count157={};
    }
    // Confirmed Hide and stale FormatDone-like UI transitions cannot release
    // card exclusion before the actual worker has finished all I/O.
    reset100();construct_both100();show((void*)objects100[0]);
    const auto saved_token=token157(reservation157);
    iq4_format_confirm_100((void*)(groups100[0]+0x7d8),1);
    assert(phase157(reservation157)==Confirmed&&setters100==1&&token157(reservation157)==saved_token);
    hide((void*)objects100[0]);assert(phase157(reservation157)==Confirmed&&stock_mask100==bit100(11)&&standby_owned100==saved_token);
    ready_after100=3;commit_after100=2;
    assert(run100(11)==1&&formats100==1&&pause_calls100==3&&stock_end100==1&&standby_end100==1&&successful100==1);
    clean100(1);assert(!stock_mask100);

    // Native worker routes are admitted without a UI visit on either card;
    // both user modes and every original format return code pass unchanged.
    for(unsigned selected:{10u,11u})for(unsigned mode_before:{0u,1u})for(int result:{1,2,3,4,5,6}){
        reset100();selected_mode100=mode_before;native_result100=result;current_ui100=0;
        assert(run100(selected)==result&&formats100==1&&stock_commit100==1);
        assert(successful100==(unsigned)(result==1||result==3));clean100(mode_before);assert(!stock_mask100);
    }

    // The same-card and opposite-card second owners are rejected, without
    // releasing the first owner's selected mode or either of its fences.
    reset100();ready_after100=3;
    on_pause100=[](){
        const uint32_t first=token157(reservation157);
        assert(phase157(reservation157)==Formatting&&card157(reservation157)==11&&first&&stock_mask100==bit100(11));
        assert(run100(11)==2&&run100(10)==2&&!formats100);
        assert(phase157(reservation157)==Formatting&&card157(reservation157)==11&&token157(reservation157)==first&&!stock_end100&&!standby_end100);
    };
    assert(run100(11)==1&&formats100==1&&stock_begin100==1&&standby_begin100==1);clean100(1);
    failures100();
    reset100();ready_after100=2;on_pause100=[](){selected_mode100=0;};
    assert(run100(11)==1&&formats100==1);clean100(0);
    reset100();code100[format_pins100[0].va]^=1;
    iq4_format_xqd_ctor_100((void*)objects100[0],"FormatXqd",(void*)manager100,(void*)groups100[0],"XQD");
    assert(constructors100==1&&!dialogs[0].object&&get100<uintptr_t>(objects100[0])==0xb9bf98);
    show((void*)objects100[0]);assert(shows100==1&&!stock_begin100&&!standby_begin100&&phase157(reservation157)==Idle);

    // Native exceptions propagate, but unwind only the exact owning format
    // reservation. Another card's exclusion remains untouched.
    reset100();stock_mask100=bit100(10);throw_format100=true;
    try{(void)run100(11);assert(false);}catch(const std::runtime_error &e){assert(!strcmp(e.what(),"format100"));}
    clean100(1);assert(stock_mask100==bit100(10)&&formats100==1&&stock_end100==1&&standby_end100==1&&!successful100);
    for(unsigned hide_error=0;hide_error<2;++hide_error){
        reset100();construct_both100();
        if(hide_error){show((void*)objects100[0]);throw_hide100=true;}
        else throw_show100=true;
        try{if(hide_error)hide((void*)objects100[0]);else show((void*)objects100[0]);assert(false);}
        catch(const std::runtime_error&){}
        clean100(1);assert(stock_end100==1&&standby_end100==1&&!stock_mask100&&!formats100);
    }
    // A setter may enqueue and then throw. A still-true native request keeps
    // the reservation for its worker, while a proven false request releases it.
    for(unsigned enqueued=0;enqueued<2;++enqueued){
        reset100();construct_both100();show((void*)objects100[0]);throw_set100=true;set_then_throw100=enqueued;
        try{iq4_format_confirm_100((void*)(groups100[0]+0x7d8),1);assert(false);}catch(const std::runtime_error&){}
        if(enqueued){assert(phase157(reservation157)==Confirmed&&!stock_end100&&standby_owned100);throw_set100=false;assert(run100(11)==1);}
        clean100(1);assert(!stock_mask100&&stock_end100==1&&standby_end100==1);
    }
    reset100();construct_both100();show((void*)objects100[0]);iq4_format_base_dtor_100((void*)objects100[0]);
    clean100(1);assert(!dialogs[0].object&&destructors100==1&&stock_end100==1);
    reset100();construct_both100();show((void*)objects100[0]);iq4_format_confirm_100((void*)(groups100[0]+0x7d8),1);
    iq4_format_base_dtor_100((void*)objects100[0]);assert(phase157(reservation157)==Confirmed&&!dialogs[0].object&&!stock_end100);
    assert(run100(11)==1);clean100(1);
    reset100();puts("PASS native format lifecycle: boot/UI/unsaved, dual-owner drain, exact gates, return codes, cancellation and exceptions");
}
