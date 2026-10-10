#define _GNU_SOURCE
#include "vector.h"
#include <sys/syscall.h>
#include <sys/uio.h>
#include <stddef.h>
_Static_assert(sizeof(struct iovec)==sizeof(struct Iq4MoviePart66),"native iovec size");
_Static_assert(offsetof(struct iovec,iov_base)==offsetof(struct Iq4MoviePart66,bytes),"native iovec base");
_Static_assert(offsetof(struct iovec,iov_len)==offsetof(struct Iq4MoviePart66,count),"native iovec length");
extern long iq4_f3_original_syscall_03(long,...);
extern int*iq4_f3_original_errno_location_03(void);
struct F3SysResult iq4_f4_movie_writev66(int fd,const struct Iq4MoviePart66 p[3]){
 struct iovec v[3];for(unsigned i=0;i<3;++i){v[i].iov_base=(void*)p[i].bytes;v[i].iov_len=p[i].count;}
 /* Exact owned fd; one syscall. In particular do not retry EINTR/short writes:
  * the caller's existing finite/unknown accounting owns the result. */
 long n=iq4_f3_original_syscall_03(SYS_writev,fd,v,3);
 return(struct F3SysResult){n,n<0?*iq4_f3_original_errno_location_03():0};
}
