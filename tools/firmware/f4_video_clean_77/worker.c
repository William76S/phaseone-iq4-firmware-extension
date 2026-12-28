#include "../f4_h264_encoder_67/encoder.h"
#include "../f4_native_source_02/worker.h"
#include "../f4_native_source_02/native_calls.h"
#include "../f4_h264_mux_67/h264_mkv.h"
#include <string.h>
static Iq4F4Worker02 *codec_owner;
static uint64_t codec_tid;
int iq4_f4_worker_cleanup_67(Iq4F4Worker02*w){
 if(!codec_owner)return IQ4_F4_WORKER_PACKET;
 if(w!=codec_owner||iq4_f4_native_tid_02()!=codec_tid)return IQ4_F4_WORKER_HOLD;
 if(iq4_h264_close_67(w)!=IQ4_H264_OK_67){w->held_uncertain=1;return IQ4_F4_WORKER_HOLD;}
 codec_owner=0;codec_tid=0;w->ready=0;return IQ4_F4_WORKER_PACKET;
}
int iq4_f4_worker_init_02(Iq4F4Worker02*w,void*source,struct Iq4Mkv*m,unsigned char*p,uint32_t cap,int quality,Iq4F4SelfRead02 read,void*ctx){
 (void)ctx;
 if(!w||!source||!m||m->state!=IQ4_MKV_WRITING||!p||cap<1024||cap>32u*1024u*1024u||quality<1||quality>100||!read||codec_owner)return IQ4_F4_WORKER_REJECTED;
 uint64_t tid=iq4_f4_native_tid_02();if(!tid)return IQ4_F4_WORKER_REJECTED;
 memset(w,0,sizeof*w);w->native_worker_tid=tid;w->source=source;w->mkv=m;w->packet=p;w->packet_capacity=cap;w->quality=quality;
 codec_owner=w;codec_tid=tid;uint8_t avcc[512];uint32_t n=0;
 int r=iq4_h264_open_67(w,m->width,m->height,avcc,sizeof avcc,&n);
 if(r==IQ4_H264_CLEANUP_UNKNOWN_67){w->held_uncertain=1;return IQ4_F4_WORKER_HOLD;}
 if(r!=IQ4_H264_OK_67){(void)iq4_f4_worker_cleanup_67(w);return IQ4_F4_WORKER_REJECTED;}
 if(iq4_mkv_h264_config_67(m,avcc,n)!=IQ4_MKV_OK){
  int closed=iq4_f4_worker_cleanup_67(w);if(closed==IQ4_F4_WORKER_HOLD||m->state==IQ4_MKV_UNKNOWN){w->held_uncertain=1;return IQ4_F4_WORKER_HOLD;}return IQ4_F4_WORKER_FILE_ERROR;}
 /* Only the fixed-parameter avc1 producer can safely adjust a level in
  * the header. Other users of the low-level mux keep their own SPS. */
 if(avcc[3]==32)m->active_level157=32;
 w->ready=1;return IQ4_F4_WORKER_PACKET;
}
int iq4_f4_worker_pump_one_02(Iq4F4Worker02*w){Iq4F4OwnedFrame02 f;Iq4H264Packet67 packet;uint64_t extended;uint32_t delta;int r;
 if(!w||!w->ready||w!=codec_owner||iq4_f4_native_tid_02()!=w->native_worker_tid||codec_tid!=w->native_worker_tid)return IQ4_F4_WORKER_REJECTED;
 if(w->held_uncertain)return IQ4_F4_WORKER_HOLD;
 r=iq4_f4_source_worker_claim_02(w->source,&f);
 if(r==IQ4_F4_SRC_HOLD){w->held_uncertain=1;return IQ4_F4_WORKER_HOLD;}if(r==IQ4_F4_SRC_EMPTY)return IQ4_F4_WORKER_EMPTY;if(r!=IQ4_F4_SRC_OK)return IQ4_F4_WORKER_REJECTED;
 /* Snapshot metadata before releasing the reusable source slot. */
 const Iq4F4FrameMetadata02 m=f.metadata;
 if(m.width!=w->mkv->width||m.height!=w->mkv->height||m.stride!=(uint64_t)m.width*3||m.bytes!=(uint64_t)m.stride*m.height||!m.observed_completion_ns){++w->mode_errors;r=IQ4_F4_WORKER_REJECTED;goto release;}
 delta=m.software_id-w->last_id;
 if(w->seen_id&&(!delta||delta>=0x80000000u||UINT64_MAX-w->last_extended_id<delta)){++w->mode_errors;r=IQ4_F4_WORKER_REJECTED;goto release;}
 extended=w->seen_id?w->last_extended_id+delta:m.software_id;
 r=iq4_h264_encode_67(w,f.bytes,m.bytes,m.stride,m.observed_completion_ns,w->packet,w->packet_capacity,&packet);
 if(r!=IQ4_H264_OK_67||!packet.bytes||packet.bytes>w->packet_capacity){++w->codec_errors;int uncertain=r==IQ4_H264_CLEANUP_UNKNOWN_67;
  /* Adapter copies input before codec call and never retains borrowed RGB,
   * even when its internal cleanup becomes uncertain. */
  if(iq4_f4_source_worker_release_02(w->source,&f)!=IQ4_F4_SRC_OK){w->held_uncertain=1;return IQ4_F4_WORKER_HOLD;}
  if(uncertain){w->held_uncertain=1;return IQ4_F4_WORKER_HOLD;}return IQ4_F4_WORKER_CODEC_ERROR;}
 if(iq4_f4_source_worker_release_02(w->source,&f)!=IQ4_F4_SRC_OK){w->held_uncertain=1;return IQ4_F4_WORKER_HOLD;}
 r=iq4_mkv_h264_packet_67(w->mkv,w->packet,packet.bytes,m.observed_completion_ns,extended,packet.idr);
 if(r==IQ4_MKV_LIMIT&&w->mkv->state==IQ4_MKV_WRITING&&w->encoded&&
    w->encoded==w->mkv->frames)return IQ4_F4_WORKER_LIMIT157;
 if(r!=IQ4_MKV_OK){if(w->mkv->state==IQ4_MKV_UNKNOWN)w->held_uncertain=1;return w->held_uncertain?IQ4_F4_WORKER_HOLD:IQ4_F4_WORKER_FILE_ERROR;}
 w->seen_id=1;w->last_id=m.software_id;w->last_extended_id=extended;++w->encoded;return IQ4_F4_WORKER_PACKET;
 release:if(iq4_f4_source_worker_release_02(w->source,&f)!=IQ4_F4_SRC_OK){w->held_uncertain=1;return IQ4_F4_WORKER_HOLD;}return r;
}
int iq4_f4_worker_seal_02(Iq4F4Worker02*w){
 if(!w||!w->ready||iq4_f4_native_tid_02()!=w->native_worker_tid)return IQ4_F4_WORKER_REJECTED;
 if(w->held_uncertain)return IQ4_F4_WORKER_HOLD;
 int r=iq4_f4_source_fence_02(w->source);if(r==IQ4_F4_SRC_HOLD){w->held_uncertain=1;return IQ4_F4_WORKER_HOLD;}if(r!=IQ4_F4_SRC_OK)return IQ4_F4_WORKER_EMPTY;
 if(iq4_f4_worker_cleanup_67(w)!=IQ4_F4_WORKER_PACKET)return IQ4_F4_WORKER_HOLD;
 if(iq4_mkv_seal(w->mkv)!=IQ4_MKV_OK){if(w->mkv->state==IQ4_MKV_UNKNOWN)w->held_uncertain=1;return w->held_uncertain?IQ4_F4_WORKER_HOLD:IQ4_F4_WORKER_FILE_ERROR;}return IQ4_F4_WORKER_PACKET;
}
