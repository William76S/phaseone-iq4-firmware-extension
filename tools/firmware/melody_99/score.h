#ifndef IQ4_MELODY_SCORE_99_H
#define IQ4_MELODY_SCORE_99_H
#include <stdint.h>
typedef struct Iq4MelodyNote99 {
    uint16_t pitch;
    uint16_t milliseconds;
} Iq4MelodyNote99;
typedef struct Iq4MelodyScore99 {
    const Iq4MelodyNote99 *notes;
    uint32_t count;
} Iq4MelodyScore99;
#ifdef __cplusplus
extern "C" {
#endif
const Iq4MelodyScore99 *iq4_melody_score_99(uint32_t song);
#ifdef __cplusplus
}
#endif
#endif
