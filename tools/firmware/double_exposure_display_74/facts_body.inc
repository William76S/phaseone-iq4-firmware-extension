    s=c->caller_sp;
    if(s<4096||s>UINTPTR_MAX-0x170)return 0;
    /* Exact BL provenance plus native on-stack objects. No fake external owner.
     * The stack belongs to the active original LV callback for this call only. */
    if(c->return_pc!=0x51ddd0||!s||(s&15)||c->caller_fp!=s||
       c->args[1]!=s+0x110||c->args[4]!=s+0xc0||c->args[6]!=s+0x128||
       c->args[8]!=s+0xf8||c->args[2]!=0||c->args[3]!=0||c->args[7]!=0){return 0;}
    surface=ptr(s+0x30);lv=ptr(s+0x38);
    if(surface<4096||lv<4096||surface>UINTPTR_MAX-0x60||lv>UINTPTR_MAX-0x1c0||(surface&7)||(lv&7)||surface!=c->args[0]||ptr(lv)!=LV_VT){return 0;}
    /* Classify the inherited LCD object before reading its +58 IScreen or
     * any vtable slots. Manager owns the very same IScreen subobject. */
    if(ptr(surface)!=LCD_SURFACE_VT){return 0;}
    manager=ptr(lv+0xb0);
    if(manager<4096||manager>UINTPTR_MAX-0x110||(manager&7)||ptr(manager)!=0xb8f358||surface>UINTPTR_MAX-0x58){return 0;}
    provider=ptr(manager+0x108);
    if(provider!=surface+0x58||ptr(provider)!=LCD_SCREEN_VT){return 0;}
    engine=ptr(s+0x168);draw=ptr(surface+8);
    if(engine<4096||draw<4096||engine>UINTPTR_MAX-0x60||draw>UINTPTR_MAX-8||(engine&3)||(draw&7)){return 0;}
    f->destination=rect(c->args[1]);f->projected=rect(c->args[8]);
    f->clip=rect(c->args[6]);f->roi=rect(s+0xa0);f->surface_bounds=rect(surface+0x20);
    f->format=(int32_t)u32(s+0xc0);f->source_w=(int32_t)u32(s+0xc4);
    f->source_h=(int32_t)u32(s+0xc8);f->stride=(int32_t)u32(s+0xcc);
    f->source_pixels=ptr(s+0xd0);f->surface_pixels=ptr(surface+0x38);
    if(!f->source_pixels||f->source_pixels!=ptr(lv+0x188)){return 0;}
    f->locked_w=(int32_t)u32(s+0xb8);f->locked_h=(int32_t)u32(s+0xbc);
    f->engine_w=(int32_t)u32(engine+4);f->engine_h=(int32_t)u32(engine+8);
    f->requested_w=(int32_t)u32(engine+0x58);f->requested_h=(int32_t)u32(engine+0x5c);
    f->surface_pitch=(int32_t)u32(surface+0x14);f->surface_height=(int32_t)u32(surface+0x18);
    f->surface_vt=ptr(surface);f->screen_vt=ptr(provider);f->draw_vt=ptr(draw);
    if(f->draw_vt!=DRAW_VT){return 0;}
    f->provider_matches_surface=1;f->native_tables_valid=(uint32_t)(lcd_tables()&&code_pins());
    f->rotation=(uint32_t)c->args[5];
    if(f->rotation!=u32(lv+0x1b0)){return 0;}
    f->scale_bits=u32(lv+0x190);f->normal_scale_bits=u32(lv+0x194);
    f->animation_active=*(const uint8_t*)(lv+0x138);f->countdown=u32(lv+0x1b8);
    return !f->animation_active;
