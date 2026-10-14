#include "score.h"
#include "runtime.h"
/* Hand-entered, single-voice excerpts of public-domain melodies. Parameters
 * follow conventional nominal note frequencies. The original 880/1244/1760
 * tone sequence supports relative pitch use, but does not calibrate physical
 * Hz. These are note instructions, not decoded recordings or PCM samples. */
enum { G4=392, C5=523, D5=587, E5=659, F5=698, G5=784, GS5=831,
       A5=880, B5=988, C6=1047, D6=1175, DS6=1245, E6=1319 };
static const Iq4MelodyNote99 tigers[] = {
    {C5,320},{D5,320},{E5,320},{C5,320},
    {C5,320},{D5,320},{E5,320},{C5,320},
    {E5,320},{F5,320},{G5,640},
    {E5,320},{F5,320},{G5,640},
    {G5,160},{A5,160},{G5,160},{F5,160},{E5,320},{C5,320},
    {G5,160},{A5,160},{G5,160},{F5,160},{E5,320},{C5,320},
    {C5,320},{G4,320},{C5,640},
    {C5,320},{G4,320},{C5,640}
};
static const Iq4MelodyNote99 ode[] = {
    {E5,320},{E5,320},{F5,320},{G5,320},
    {G5,320},{F5,320},{E5,320},{D5,320},
    {C5,320},{C5,320},{D5,320},{E5,320},
    {E5,480},{D5,160},{D5,640},
    {E5,320},{E5,320},{F5,320},{G5,320},
    {G5,320},{F5,320},{E5,320},{D5,320},
    {C5,320},{C5,320},{D5,320},{E5,320},
    {D5,480},{C5,160},{C5,640}
};
static const Iq4MelodyNote99 elise[] = {
    {E6,160},{DS6,160},{E6,160},{DS6,160},{E6,160},
    {B5,160},{D6,160},{C6,160},{A5,480},{0,160},
    {C5,160},{E5,160},{A5,160},{B5,480},{0,160},
    {E5,160},{GS5,160},{B5,160},{C6,480},{0,160},
    {E6,160},{DS6,160},{E6,160},{DS6,160},{E6,160},
    {B5,160},{D6,160},{C6,160},{A5,480},{0,160},
    {C5,160},{E5,160},{A5,160},{B5,480},{0,160},
    {E5,160},{C6,160},{B5,160},{A5,640}
};
#define SCORE(a) {a, (uint32_t)(sizeof(a)/sizeof(a[0]))}
static const Iq4MelodyScore99 scores[] = {SCORE(tigers),SCORE(ode),SCORE(elise)};
extern "C" const Iq4MelodyScore99 *iq4_melody_score_99(uint32_t song) {
    return song<IQ4_MELODY_SONG_COUNT99 ? &scores[song] : 0;
}
