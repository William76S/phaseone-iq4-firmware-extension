#ifndef IQ4_SETTINGS_EOF157_H
#define IQ4_SETTINGS_EOF157_H
#include <stddef.h>
#include <errno.h>

/* A full record is valid only at EOF. A signal may interrupt the extra
 * one-byte read just as it can interrupt a read of the record itself. */
static inline int iq4_settings_eof_157(int fd,long(*read_bytes)(int,void*,size_t),
                                      int(*error_code)(void),unsigned limit){
    unsigned char extra;
    for(unsigned n=0;n<limit;++n){
        long got=read_bytes(fd,&extra,1);
        if(got>=0)return got==0;
        if(error_code()!=EINTR)return 0;
    }
    return 0;
}
#endif
