int iq4_f4_movie_frame66(struct Iq4Mkv*mux,const struct Iq4MoviePart66 p[3],enum Iq4MkvStatus*out){
 if(!mux||!out)return 0;
 if(mux->io.append!=append||mux->io.patch!=patch)return 0;
 /* Only our own exact containing object may use the native fd fast path. */
 struct F4Movie01*m=mux->io.context;
 if(!m||&m->mux!=mux){mux->state=IQ4_MKV_UNKNOWN;*out=IQ4_MKV_HOLD;return 1;}
 if(m->state!=F4_MOVIE_WRITING||m->write_fd<0||!valid(m)){unknown(m);mux->state=IQ4_MKV_UNKNOWN;*out=IQ4_MKV_HOLD;return 1;}
 uint64_t total=0;
 for(unsigned i=0;i<3;++i){if(!p[i].bytes||!p[i].count||p[i].count>UINT32_MAX||total>UINT32_MAX-p[i].count){m->state=F4_MOVIE_FAILED;mux->state=IQ4_MKV_FAILED;*out=IQ4_MKV_IO;return 1;}total+=p[i].count;}
 if(total>mux->max_file_bytes||m->accepted_bytes>mux->max_file_bytes-total){m->state=F4_MOVIE_FAILED;mux->state=IQ4_MKV_FAILED;*out=IQ4_MKV_IO;return 1;}
 struct F3SysResult r=iq4_f4_movie_writev66(m->write_fd,p);
 if(r.value>0&&(uint64_t)r.value<=total)m->accepted_bytes+=(uint64_t)r.value;
 if(lost(r)||!valid(m)){unknown(m);mux->state=IQ4_MKV_UNKNOWN;*out=IQ4_MKV_HOLD;return 1;}
 if(r.value!=(int64_t)total){m->state=F4_MOVIE_FAILED;mux->state=IQ4_MKV_FAILED;*out=IQ4_MKV_IO;return 1;}
 mux->file_bytes+=total;*out=IQ4_MKV_OK;return 1;
}
