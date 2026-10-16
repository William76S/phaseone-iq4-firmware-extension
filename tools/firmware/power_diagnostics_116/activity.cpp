#include "activity.h"
#include "../native_activity_01/activity.h"
#include "../low_latency_preparation_96/runtime.h"
#include "../f4_quick_control_62/ui.h"
#include "../tether_jpeg_97/transport.h"

extern "C" int iq4_power_activity_observe_116(Iq4PowerActivity116 *out){
 if(!out)return 0;
 Iq4PowerActivity116 v{};v.size=sizeof v;v.version=1;
 if(iq4_power_card_observe_116(&v.card)){
  v.valid|=IQ4_POWER_CARD116;
  if(v.card.actor||v.card.gallery_lease||v.card.maintenance_mask||v.card.receipts)
   v.busy|=IQ4_POWER_CARD116;
  if(!v.card.bound||v.card.held||v.card.derived_held||v.card.actor>3||v.card.gallery_lease>2)
   v.uncertain|=IQ4_POWER_CARD116;
 }
 if(iq4_power_render_observe_116(&v.render)){
  v.valid|=IQ4_POWER_RENDER116;
  if(v.render.phase)v.busy|=IQ4_POWER_RENDER116;
  if(v.render.phase>=3)v.uncertain|=IQ4_POWER_RENDER116;
 }
 if(iq4_power_tether_observe_116(&v.tether)){
  v.tether.transport=iq4_tether_transport_state_97();
  v.valid|=IQ4_POWER_TETHER116;
  if(v.tether.worker||v.tether.pending||v.tether.transport==1)v.busy|=IQ4_POWER_TETHER116;
  if(v.tether.failed||v.tether.transport>=2)v.uncertain|=IQ4_POWER_TETHER116;
 }
 if(iq4_power_de_observe_116(&v.de)){
  v.valid|=IQ4_POWER_DE116;
  if(v.de.workers||v.de.full_leases||v.de.preview_leases||v.de.pending_second)
   v.busy|=IQ4_POWER_DE116;
  if(v.de.error==10)v.uncertain|=IQ4_POWER_DE116; // existing E_UNKNOWN
 }
 Iq4ActivitySnapshot01 movie{};
 if(iq4_activity_snapshot_01(&movie)==IQ4_ACTIVITY_OK01){
  v.valid|=IQ4_POWER_VIDEO116;
  v.video_actor=movie.actor==IQ4_ACTIVITY_MOVIE01?movie.actor:0;
  v.video_held=v.video_actor?movie.held:0;
  v.video_enabled=iq4_f4_mode_enabled_62();
  if(v.video_actor)v.busy|=IQ4_POWER_VIDEO116;
  if(v.video_held)v.uncertain|=IQ4_POWER_VIDEO116;
  if(movie.actor==IQ4_ACTIVITY_JPEG01){v.busy|=IQ4_POWER_CARD116;if(movie.held)v.uncertain|=IQ4_POWER_CARD116;}
 }
 v.standby_selected=iq4_standby_mode_96();v.standby_waiting=iq4_standby_waiting_96();
 v.valid|=IQ4_POWER_STANDBY116;
 if(v.standby_selected||v.standby_waiting)v.busy|=IQ4_POWER_STANDBY116;
 v.uncertain|=IQ4_POWER_ALL116&~v.valid;
 *out=v;return 1;
}
