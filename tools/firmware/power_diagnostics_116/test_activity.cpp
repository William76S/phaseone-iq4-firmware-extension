#include "activity.h"
#include "../native_activity_01/activity.h"
#include <cassert>
#include <cstdio>
#include <cstring>

static unsigned available=IQ4_POWER_ALL116,transport,video,standby,waiting;
static Iq4PowerCard116 card;
static Iq4PowerRender116 render;
static Iq4PowerTether116 tether;
static Iq4PowerDe116 de;
static Iq4ActivitySnapshot01 movie;
extern "C" int iq4_power_card_observe_116(Iq4PowerCard116*p){if(!(available&1))return 0;*p=card;return 1;}
extern "C" int iq4_power_render_observe_116(Iq4PowerRender116*p){if(!(available&2))return 0;*p=render;return 1;}
extern "C" int iq4_power_tether_observe_116(Iq4PowerTether116*p){if(!(available&4))return 0;*p=tether;return 1;}
extern "C" int iq4_power_de_observe_116(Iq4PowerDe116*p){if(!(available&8))return 0;*p=de;return 1;}
extern "C" int iq4_activity_snapshot_01(Iq4ActivitySnapshot01*p){if(!(available&16))return IQ4_ACTIVITY_BUSY01;*p=movie;return IQ4_ACTIVITY_OK01;}
extern "C" unsigned iq4_f4_mode_enabled_62(){return video;}
extern "C" unsigned iq4_tether_transport_state_97(){return transport;}
extern "C" unsigned iq4_standby_mode_96(){return standby;}
extern "C" unsigned iq4_standby_waiting_96(){return waiting;}
static Iq4PowerActivity116 sample(){Iq4PowerActivity116 v{};assert(iq4_power_activity_observe_116(&v));assert(v.size==sizeof v&&v.version==1);return v;}
static void reset(){available=IQ4_POWER_ALL116;transport=video=standby=waiting=0;card={};card.bound=1;render={};tether={};de={};movie={};}
int main(){
 assert(!iq4_power_activity_observe_116(nullptr));reset();auto v=sample();assert(v.valid==63&&!v.busy&&!v.uncertain);
 // Failed try-locks never turn unknown producer state into quiet evidence.
 available=IQ4_POWER_CARD116;v=sample();assert(v.valid==(IQ4_POWER_CARD116|IQ4_POWER_STANDBY116));assert(v.uncertain==30);
 reset();card.bound=0;v=sample();assert(v.uncertain&IQ4_POWER_CARD116);
 // The producer can be finished while its late RAW renderer still runs.
 reset();render.phase=2;v=sample();assert(v.busy==IQ4_POWER_RENDER116);
 render.phase=3;v=sample();assert(v.busy==2&&v.uncertain==2);
 // Historical status text or unassigned card-only capture observations are
 // not falsely counted as outstanding network work. Actual pending is.
 reset();tether.status=1;tether.unassigned=20;v=sample();assert(!v.busy);
 tether.pending=1;v=sample();assert(v.busy==4);
 tether.pending=0;transport=2;v=sample();assert(!v.busy&&v.uncertain==4);
 // A retained first-photo buffer is not a running composite. Live borrowed
 // pixels, queued second photos and a held worker remain observable.
 reset();de.enabled=1;de.pairs=1;v=sample();assert(!v.busy);
 de.full_leases=1;v=sample();assert(v.busy==8);
 de.full_leases=0;de.pending_second=1;v=sample();assert(v.busy==8);
 reset();movie={7,IQ4_ACTIVITY_MOVIE01,1};v=sample();assert(v.busy==16&&v.uncertain==16);
 reset();movie={7,IQ4_ACTIVITY_JPEG01,1};v=sample();assert(v.busy==1&&v.uncertain==1&&!v.video_actor&&!v.video_held);
 reset();card.receipts=2;card.derived_held=1;v=sample();assert(v.busy==1&&v.uncertain==1);
 reset();standby=1;v=sample();assert(v.busy==32);standby=0;waiting=1;v=sample();assert(v.busy==32);
 puts("power activity: unknown/late renderer/retained reference/network admission/held lease distinctions PASS");
}
