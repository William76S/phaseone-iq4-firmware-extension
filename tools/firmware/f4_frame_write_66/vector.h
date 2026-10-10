#ifndef IQ4_F4_FRAME_VECTOR66_H
#define IQ4_F4_FRAME_VECTOR66_H
#include "../movie_card_01/movie.h"
struct Iq4MoviePart66 {const void *bytes;size_t count;};
/* Return0 only for a generic non-movie sink; no I/O then. Return1 means the
 * concrete movie accepted responsibility and *status is its finite result. */
int iq4_f4_movie_frame66(struct Iq4Mkv*,const struct Iq4MoviePart66[3],enum Iq4MkvStatus*);
struct F3SysResult iq4_f4_movie_writev66(int,const struct Iq4MoviePart66[3]);
#endif
