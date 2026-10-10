#include "internal.h"
/* The exact original DeleteFile removes/renumbers catalog entries before
 * native disk deletion. Neither processing-ready nor a remembered index
 * proves an owner-safe retirement transaction. This build does not widen the
 * existing JPEG-only receipt contract or silently unlink originals. See the
 * frozen capture74 DELETION_REVIEW.md for the missing native invariants. */
extern "C" int iq4_de_retention_available_74(){return 0;}
extern "C" int iq4_de_retire_pair_on_ui_74(const Iq4DeCapture74*,const Iq4DeCapture74*,unsigned,unsigned){return 0;}
