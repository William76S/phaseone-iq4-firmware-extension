/* Included inside the Manual WB UI namespace. The native controls retain
 * their observer, subscription, hit testing and destruction. Only gesture
 * dispatch and gesture-mask setup are derived; short taps stay native. */
static uintptr_t shortcut_control_table136[55],shortcut_grid_table136[43];
static void *shortcut_popup136;
static unsigned shortcut_building136,shortcut_blocked136;
static uintptr_t shortcut_source136,shortcut_session136;
static uint32_t shortcut_start136;
static bool shortcut_pins136() {
    static unsigned checked,allowed;
    if(!checked) {
        checked=1;allowed=1;unsigned char bytes[64];
        for(const auto&p:wb_shortcut_pins136)for(size_t o=0;o<p.size;o+=sizeof bytes) {
            const size_t n=p.size-o<sizeof bytes?p.size-o:sizeof bytes;
            if(!rd(p.va+o,bytes,n)||memcmp(bytes,p.bytes+o,n)){allowed=0;return false;}
        }
    }
    return allowed!=0;
}
static bool shortcut_is_k136(void*p) {
    uintptr_t vt,dto;uint32_t index;
    if(!pointer(p)||!word((uintptr_t)p,&vt))return false;
    if(vt==(uintptr_t)&shortcut_control_table136[2])
        return word((uintptr_t)p+0xb8,&dto)&&wb_property(dto)&&current_index((void*)dto)==8;
    return vt==(uintptr_t)&shortcut_grid_table136[2]&&word((uintptr_t)p+0x80,&dto)&&
        wb_property(dto)&&rd((uintptr_t)p+0x88,&index,4)&&index==8;
}
static bool shortcut_open136() {
    if(held||shortcut_blocked136||shortcut_building136)return false;
    if(shortcut_popup136&&in_stack(shortcut_popup136))return true;
    for(const auto&v:numeric)if(v.dialog&&in_stack(v.dialog))return true;
    shortcut_building136=1;
    struct Done {~Done(){shortcut_building136=0;}} done;
    try {
        if(!build_tree(ShortcutTree)||!refresh_draft())return false;
        if(!shortcut_popup136) {
            /* Keep one resident popup, including a failed/ambiguous ctor.
             * Never repeatedly allocate after an unknown native failure. */
            shortcut_blocked136=1;void*p=nullptr;
            if(!iq4_f4_menu_new_03(0x4b8,&p)||!p)return false;
            popup_ctor(p);shortcut_popup136=p;shortcut_blocked136=0;
        }
        popup_set(shortcut_popup136,trees[ShortcutTree].menu);
        show(shortcut_popup136);return true;
    } catch(...) {shortcut_blocked136=1;return false;}
}
static void shortcut_gesture136(void*p,void*event) {
    uint32_t kind=0;
    if(event&&rd((uintptr_t)event,&kind,4)&&kind==32&&
       iq4_extensions_installation_stage_02()==100&&pins()&&shortcut_pins136()&&
       on_ui()&&shortcut_is_k136(p)) {
        uintptr_t session=0;uint32_t start=0;
        if(word((uintptr_t)event+8,&session)&&pointer((void*)session)&&rd(session+0xc4,&start,4)) {
            if(shortcut_source136==(uintptr_t)p&&shortcut_session136==session&&shortcut_start136==start)return;
            if(shortcut_open136()) {
                shortcut_source136=(uintptr_t)p;shortcut_session136=session;shortcut_start136=start;return;
            }
        }
    }
    if(kind==1)shortcut_source136=0;
    stock_gesture(p,event);
}
static void shortcut_mask136(void*p,uint64_t mask) {
    stock_gesture_mask(p,mask|UINT64_C(0x100000000));
}
static bool derive_shortcut136(void*p,bool grid) {
    if(!shortcut_pins136())return false;
    uintptr_t*table=grid?shortcut_grid_table136:shortcut_control_table136;
    const uintptr_t base=grid?0xb96810:0xb86c10;
    const unsigned count=grid?43:55;
    if(!table[2]) {
        uintptr_t temp[55];
        for(unsigned i=0;i<count;++i)if(!word(base+8*i,temp+i))return false;
        memcpy(table,temp,count*8);
        table[2+0x108/8]=(uintptr_t)shortcut_gesture136;
        table[2+0x120/8]=(uintptr_t)shortcut_mask136;
    }
    uint64_t mask=0;if(!rd((uintptr_t)p+0x72,&mask,8))return false;
    put(p,0,(uintptr_t)&table[2]);shortcut_mask136(p,mask);return true;
}
