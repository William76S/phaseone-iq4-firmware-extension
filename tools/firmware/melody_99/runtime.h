#ifndef IQ4_MELODY_RUNTIME_99_H
#define IQ4_MELODY_RUNTIME_99_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum Iq4MelodyStatus99 {
    IQ4_MELODY_READY99 = 0,
    IQ4_MELODY_PLAYING99 = 1,
    IQ4_MELODY_STOPPED99 = 2,
    IQ4_MELODY_UNAVAILABLE99 = 3,
    IQ4_MELODY_INTERRUPTED99 = 4,
    IQ4_MELODY_ERROR99 = 5
};
enum Iq4MelodySong99 {
    IQ4_MELODY_TIGERS99 = 0,
    IQ4_MELODY_ODE99 = 1,
    IQ4_MELODY_ELISE99 = 2,
    IQ4_MELODY_SONG_COUNT99 = 3
};
/* The binding owns the original buzzer and one joinable OS thread. Callbacks
 * return 1 on success, 0 on cancellation/unavailable, and must not throw.
 * ready only checks immutable code and live object identity; it performs no
 * hardware control and must not block. tone must serialize with original warning tones and recheck active(epoch)
 * after acquiring that lock on a registered native thread. A plain worker may
 * wait for a bounded event-queue receipt; it must never execute Igloo writes.
 * Queue delay is additional to the requested duration. A timeout must keep any
 * in-flight request immutable until its late callback has retired. */
typedef struct Iq4MelodyBackend99 {
    void *context;
    int (*ready)(void *context);
    int (*tone)(void *context, uint32_t pitch, uint32_t milliseconds,
                uint32_t epoch);
    int (*rest)(void *context, uint32_t milliseconds);
    int (*launch)(void *context, void *(*entry)(void *), void *argument);
    int (*join)(void *context);
} Iq4MelodyBackend99;
/* bind/shutdown are lifecycle operations, never menu callbacks. Successful
 * shutdown joins the worker before the native object may be destroyed. A zero
 * shutdown receipt requires the binding to keep its object/context alive. */
int iq4_melody_bind_99(const Iq4MelodyBackend99 *backend);
int iq4_melody_shutdown_99(void);
int iq4_melody_start_99(uint32_t song);
#ifdef __cplusplus
void iq4_melody_stop_99(void) noexcept;
void iq4_melody_interrupt_99(void) noexcept;
#else
void iq4_melody_stop_99(void);
void iq4_melody_interrupt_99(void);
#endif
uint32_t iq4_melody_status_99(void);
/* Includes an in-flight start or switch before the public playing state. */
int iq4_melody_interruptible_157(void);
uint32_t iq4_melody_song_99(void);
int iq4_melody_active_99(uint32_t epoch);
int iq4_melody_available_99(void);
#ifdef __cplusplus
}
#endif
#endif
