#include "../f4_h264_encoder_67/encoder.h"
#include "codec_api.h"
#include "parallel.h"
#include "../f4_rgb_neon_69/convert.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>
struct Context67 {void *owner;ISVCEncoder *enc;uint8_t *i420;
 uint32_t width,height,initialized,poisoned,frames;uint64_t first_ns,last_ns;
 uint32_t sn,pn;uint8_t sps[256],pps[256];};
static Context67 c;
static int nal(const uint8_t*p,int n,const uint8_t**body,uint32_t*size){
 if(!p||n<4||n>32*1024*1024)return 0;
 unsigned start=p[0]==0&&p[1]==0&&p[2]==1?3:p[0]==0&&p[1]==0&&p[2]==0&&p[3]==1?4:0;
 if(!start||(unsigned)n<=start||(p[start]&0x80))return 0;
 *body=p+start;*size=(uint32_t)n-start;return 1;
}
int iq4_h264_close_67(void *owner){
 if(!c.owner)return IQ4_H264_OK_67;
 if(owner!=c.owner||c.poisoned)return IQ4_H264_CLEANUP_UNKNOWN_67;
 try{
  if(c.enc){if(c.enc->Uninitialize()!=0){c.poisoned=1;return IQ4_H264_CLEANUP_UNKNOWN_67;}
   c.initialized=0;WelsDestroySVCEncoder(c.enc);c.enc=0;}
 }catch(...){c.poisoned=1;return IQ4_H264_CLEANUP_UNKNOWN_67;}
 free(c.i420);memset(&c,0,sizeof c);return IQ4_H264_OK_67;
}
static int fail_open(int error){int closed=iq4_h264_close_67(c.owner);return closed==IQ4_H264_OK_67?error:closed;}
int iq4_h264_open_67(void *owner,uint32_t w,uint32_t h,uint8_t *avcc,uint32_t cap,uint32_t *bytes){
 if(bytes)*bytes=0;
 if(!owner||!avcc||!bytes||cap<16||cap>512||!w||!h||(w&1)||(h&1)||!((w==640&&h==480)||(w==1024&&(h==764||h==768))))return IQ4_H264_ARGUMENT_67;
 if(c.owner)return c.poisoned?IQ4_H264_CLEANUP_UNKNOWN_67:IQ4_H264_STATE_67;
 uint32_t eligible=iq4_h264_eligible_cpus_69(),threads=iq4_h264_choose_threads_69(eligible);
 c.owner=owner;c.width=w;c.height=h;c.i420=(uint8_t*)malloc((size_t)w*h*3/2);
 if(!c.i420)return fail_open(IQ4_H264_CODEC_67);
 try{
  if(WelsCreateSVCEncoder(&c.enc)||!c.enc)return fail_open(IQ4_H264_CODEC_67);
  int trace=WELS_LOG_QUIET;if(c.enc->SetOption(ENCODER_OPTION_TRACE_LEVEL,&trace))return fail_open(IQ4_H264_CODEC_67);
  SEncParamExt p={};if(c.enc->GetDefaultParams(&p))return fail_open(IQ4_H264_CODEC_67);
  p.iUsageType=CAMERA_VIDEO_REAL_TIME;p.iPicWidth=(int)w;p.iPicHeight=(int)h;
  p.iTargetBitrate=24000000;p.iMaxBitrate=36000000;p.iRCMode=RC_BITRATE_MODE;
  p.fMaxFrameRate=30;p.iTemporalLayerNum=1;p.iSpatialLayerNum=1;
  p.iComplexityMode=LOW_COMPLEXITY;p.iMultipleThreadIdc=(unsigned short)threads;p.bUseLoadBalancing=(threads==2||threads==4);
  p.uiIntraPeriod=30;p.iNumRefFrame=1;p.bEnableFrameSkip=false;
  /* avc1 describes one immutable SPS/PPS pair for the whole recording. */
  p.eSpsPpsIdStrategy=CONSTANT_ID;
  p.bEnableDenoise=false;p.bEnableBackgroundDetection=false;p.bEnableAdaptiveQuant=false;
  p.bEnableSceneChangeDetect=false;p.iEntropyCodingModeFlag=0;p.bPrefixNalAddingCtrl=false;p.bEnableSSEI=false;
  SSpatialLayerConfig &l=p.sSpatialLayers[0];l.iVideoWidth=(int)w;l.iVideoHeight=(int)h;
  l.fFrameRate=30;l.iSpatialBitrate=24000000;l.iMaxSpatialBitrate=36000000;l.uiProfileIdc=PRO_BASELINE;
  l.sSliceArgument.uiSliceMode=SM_FIXEDSLCNUM_SLICE;l.sSliceArgument.uiSliceNum=threads;
  l.bVideoSignalTypePresent=true;l.uiVideoFormat=5;l.bFullRange=false;
  l.bColorDescriptionPresent=true;l.uiColorPrimaries=1;l.uiTransferCharacteristics=13;l.uiColorMatrix=1;
  if(c.enc->InitializeExt(&p))return fail_open(IQ4_H264_CODEC_67);c.initialized=1;
  SEncParamExt actual={};if(c.enc->GetOption(ENCODER_OPTION_SVC_ENCODE_PARAM_EXT,&actual))return fail_open(IQ4_H264_CODEC_67);
  const SSpatialLayerConfig &al=actual.sSpatialLayers[0];
  if(actual.eSpsPpsIdStrategy!=CONSTANT_ID||actual.iMultipleThreadIdc!=threads||al.sSliceArgument.uiSliceNum!=threads||
    al.sSliceArgument.uiSliceMode!=(threads==1?SM_SINGLE_SLICE:SM_FIXEDSLCNUM_SLICE)||actual.bEnableFrameSkip||actual.iTargetBitrate!=24000000)
   return fail_open(IQ4_H264_CODEC_67);
  SFrameBSInfo info={};if(c.enc->EncodeParameterSets(&info))return fail_open(IQ4_H264_CODEC_67);
  const uint8_t *sps=0,*pps=0;uint32_t sn=0,pn=0;
  if(info.iLayerNum<1||info.iLayerNum>4)return fail_open(IQ4_H264_CODEC_67);
  for(int k=0;k<info.iLayerNum;++k){SLayerBSInfo &l=info.sLayerInfo[k];
   if(!l.pBsBuf||!l.pNalLengthInByte||l.iNalCount<1||l.iNalCount>16)return fail_open(IQ4_H264_CODEC_67);
   uint32_t off=0;for(int i=0;i<l.iNalCount;++i){const uint8_t *p=0;uint32_t n=0;int raw=l.pNalLengthInByte[i];
    if(raw<=0||raw>512||off>2048u-(uint32_t)raw||!nal(l.pBsBuf+off,raw,&p,&n))return fail_open(IQ4_H264_CODEC_67);
    if((p[0]&31)==7){if(sps)return fail_open(IQ4_H264_CODEC_67);sps=p;sn=n;}
    else if((p[0]&31)==8){if(pps)return fail_open(IQ4_H264_CODEC_67);pps=p;pn=n;}
    off+=(uint32_t)raw;
   }
  }
  if(!sps||!pps||sn<4||sn>256||!pn||pn>256||sn+pn+11>cap||sps[1]!=66)return fail_open(IQ4_H264_CODEC_67);
  memcpy(c.sps,sps,sn);memcpy(c.pps,pps,pn);c.sn=sn;c.pn=pn;
  uint32_t n=0;avcc[n++]=1;avcc[n++]=sps[1];avcc[n++]=sps[2];avcc[n++]=sps[3];avcc[n++]=255;avcc[n++]=225;
  avcc[n++]=(uint8_t)(sn>>8);avcc[n++]=(uint8_t)sn;memcpy(avcc+n,sps,sn);n+=sn;avcc[n++]=1;
  avcc[n++]=(uint8_t)(pn>>8);avcc[n++]=(uint8_t)pn;memcpy(avcc+n,pps,pn);n+=pn;
  *bytes=n;return IQ4_H264_OK_67;
 }catch(...){/* OpenH264 does not promise allocation-exception rollback. */
  c.poisoned=1;return IQ4_H264_CLEANUP_UNKNOWN_67;}
}
int iq4_h264_encode_67(void *owner,const uint8_t *rgb,uint64_t bytes,uint32_t stride,uint64_t ns,uint8_t *packet,uint32_t cap,Iq4H264Packet67 *out){
 if(out)memset(out,0,sizeof *out);
 if(!owner||owner!=c.owner||!c.enc||!c.initialized)return IQ4_H264_STATE_67;
 if(c.poisoned)return IQ4_H264_CLEANUP_UNKNOWN_67;
 if(!rgb||!packet||!out||cap<16||cap>32u*1024u*1024u||stride!=(uint64_t)c.width*3||bytes!=(uint64_t)stride*c.height||!ns||(c.frames&&ns<=c.last_ns))return IQ4_H264_ARGUMENT_67;
 uintptr_t a=(uintptr_t)rgb,b=(uintptr_t)packet;if(a>UINTPTR_MAX-bytes||b>UINTPTR_MAX-cap||!(a+bytes<=b||b+cap<=a))return IQ4_H264_ARGUMENT_67;
 iq4_rgb_to_i420_69(rgb,c.i420,c.width,c.height);
 try{
  SSourcePicture p={};p.iColorFormat=videoFormatI420;p.iPicWidth=(int)c.width;p.iPicHeight=(int)c.height;
  p.iStride[0]=(int)c.width;p.iStride[1]=p.iStride[2]=(int)c.width/2;
  p.pData[0]=c.i420;p.pData[1]=c.i420+(size_t)c.width*c.height;p.pData[2]=c.i420+(size_t)c.width*c.height*5/4;
  uint64_t first=c.frames?c.first_ns:ns;p.uiTimeStamp=(long long)((ns-first)/1000000);
  if(!c.frames&&c.enc->ForceIntraFrame(true))return IQ4_H264_CODEC_67;
  SFrameBSInfo info={};int encode_result=c.enc->EncodeFrame(&p,&info);
  int encode_ok=!encode_result&&info.eFrameType!=videoFrameTypeSkip&&info.iLayerNum>=1&&info.iLayerNum<=4;
  if(!encode_ok)return IQ4_H264_CODEC_67;
  uint32_t n=0,seen_vcl=0,seen_idr=0,rawsum=0;
  for(int k=0;k<info.iLayerNum;++k){SLayerBSInfo &l=info.sLayerInfo[k];
   if(!l.pBsBuf||!l.pNalLengthInByte||l.iNalCount<1||l.iNalCount>64)return IQ4_H264_CODEC_67;
   uint32_t off=0;for(int j=0;j<l.iNalCount;++j){const uint8_t*body=0;uint32_t len=0;int raw=l.pNalLengthInByte[j];
    if(raw<=0||(uint32_t)raw>cap||off>cap-(uint32_t)raw||!nal(l.pBsBuf+off,raw,&body,&len))return IQ4_H264_CODEC_67;
    unsigned type=body[0]&31;if(type!=1&&type!=5&&type!=6&&type!=7&&type!=8&&type!=9)return IQ4_H264_CODEC_67;
    /* OpenH264 repeats the sets at IDR frames. Keep the verified copy in
     * avcC only. Never discard a changed set required by later slices. */
    if(type==7||type==8){
     if(len!=(type==7?c.sn:c.pn)||memcmp(body,type==7?c.sps:c.pps,len))return IQ4_H264_CODEC_67;
     off+=(uint32_t)raw;continue;
    }
    if(type==1||type==5)seen_vcl=1;if(type==5)seen_idr=1;
    if(n>cap-4||len>cap-n-4)return IQ4_H264_CAPACITY_67;
    packet[n++]=(uint8_t)(len>>24);packet[n++]=(uint8_t)(len>>16);packet[n++]=(uint8_t)(len>>8);packet[n++]=(uint8_t)len;
    memcpy(packet+n,body,len);n+=len;off+=(uint32_t)raw;
   }
   if(rawsum>UINT32_MAX-off)return IQ4_H264_CODEC_67;rawsum+=off;
  }
  if(!seen_vcl||(!c.frames&&!seen_idr)||rawsum!=(uint32_t)info.iFrameSizeInBytes||(seen_idr!=(info.eFrameType==videoFrameTypeIDR)))return IQ4_H264_CODEC_67;
  c.first_ns=first;c.last_ns=ns;++c.frames;out->bytes=n;out->idr=seen_idr;return IQ4_H264_OK_67;
 }catch(...){c.poisoned=1;return IQ4_H264_CLEANUP_UNKNOWN_67;}
}
int iq4_h264_live_67(void){return c.owner!=0;}
