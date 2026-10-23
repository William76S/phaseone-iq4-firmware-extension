/* Exercise the real live-state API. Persistence is a controlled dependency;
 * snapshot reads must never call it or construct/read a native UI object. */
#define IQ4_F1_MENU_HOST
#include "../../tools/firmware/localization_70/ratio_menu.c"
#include <assert.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>

static unsigned load_calls, save_calls, save_failure;
static struct Iq4RatioMaskSettings disk_value = {8, 0, 8};
static pthread_mutex_t save_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t save_condition = PTHREAD_COND_INITIALIZER;
static int block_save, save_entered, allow_save;

enum Iq4RatioSettingsResult iq4_ratio_settings_load_01(struct Iq4RatioMaskSettings *v) {
    ++load_calls;
    *v = disk_value;
    return IQ4_RATIO_SETTINGS_OK;
}
enum Iq4RatioSettingsResult iq4_ratio_settings_save_01(const struct Iq4RatioMaskSettings *v) {
    ++save_calls;
    if (block_save) {
        assert(!pthread_mutex_lock(&save_mutex));
        save_entered = 1;
        assert(!pthread_cond_broadcast(&save_condition));
        while (!allow_save) assert(!pthread_cond_wait(&save_condition, &save_mutex));
        assert(!pthread_mutex_unlock(&save_mutex));
    }
    if (save_failure) return IQ4_RATIO_SETTINGS_IO;
    disk_value = *v;
    return IQ4_RATIO_SETTINGS_OK;
}
uintptr_t iq4_f1_test_word(uintptr_t p) {(void)p; assert(!"native read from snapshot"); return 0;}
void *iq4_f1_test_new(size_t n) {(void)n; assert(!"native allocation from snapshot"); return NULL;}
void iq4_f1_test_ctor(uintptr_t f, void *p, uint32_t v, void *a, void *b) {
    (void)f; (void)p; (void)v; (void)a; (void)b; assert(!"native constructor from snapshot");
}
void iq4_f1_test_append(void *p, void *i) {(void)p; (void)i; assert(!"native append from snapshot");}
int iq4_l10n_host_chinese_70(void) {return 0;}
unsigned iq4_digital_zoom_mode_132(void) {assert(!"digital zoom queried by ratio snapshot");return 0;}
int iq4_digital_zoom_set_on_ui_132(unsigned v) {(void)v;assert(!"digital zoom changed by ratio snapshot");return 0;}
unsigned iq4_pc_enabled_90(void) {return 0;}
unsigned iq4_pc_focal_90(void) {return 0;}
void iq4_pc_enable_90(unsigned v) {(void)v;}
void iq4_pc_set_focal_90(unsigned v) {(void)v;}
Pc90View iq4_pc_view_90(void) {return (Pc90View){0, 0, 0, 0};}
unsigned iq4_pc_photo_status_91(void) {return 0;}
int32_t iq4_pc_photo_pitch_92(void) {return INT32_MIN;}

static void *set_one(void *unused) {
    (void)unused;
    assert(iq4_f1_mode_set_on_ui_01(1));
    return NULL;
}
static unsigned stress_ready, stress_go, stress_done;
static void *change_choices(void *unused) {
    (void)unused;
    __atomic_store_n(&stress_ready, 1, __ATOMIC_RELEASE);
    while (!__atomic_load_n(&stress_go, __ATOMIC_ACQUIRE)) sched_yield();
    for (unsigned i = 0; i < 100000; ++i)
        assert(iq4_f1_mode_set_on_ui_01(i % IQ4_RATIO_MASK_MODE_COUNT));
    __atomic_store_n(&stress_done, 1, __ATOMIC_RELEASE);
    return NULL;
}
int main(void) {
    /* Boot default is display-off until the UI initialization publishes load. */
    assert(iq4_f1_mode_get_01() == 0 && load_calls == 0 && save_calls == 0);
    iq4_f1_menu_initialize_04();
    assert(iq4_f1_mode_get_01() == 8 && load_calls == 1 && save_calls == 0);
    assert(iq4_f1_opacity_get_01() == 0); /* Transparent still means enabled. */
    assert(iq4_f1_toggle_on_ui_01() && iq4_f1_mode_get_01() == 0);
    assert(iq4_f1_opacity_set_on_ui_01(65) && iq4_f1_mode_get_01() == 0);
    assert(iq4_f1_toggle_on_ui_01() && iq4_f1_mode_get_01() == 8);
    for (unsigned mode = 0; mode < IQ4_RATIO_MASK_MODE_COUNT; ++mode) {
        assert(iq4_f1_mode_set_on_ui_01(mode));
        assert(iq4_f1_mode_get_01() == mode);
    }
    assert(!iq4_f1_mode_set_on_ui_01(9) && !iq4_f1_mode_set_on_ui_01(UINT32_MAX));
    assert(iq4_f1_mode_get_01() == 8);
    assert(iq4_f1_mode_set_on_ui_01(2));
    unsigned captured = iq4_f1_mode_get_01();
    assert(iq4_f1_mode_set_on_ui_01(3) && captured == 2);
    save_failure = 1;
    assert(iq4_f1_mode_set_on_ui_01(6));
    assert(iq4_f1_mode_get_01() == 6 && disk_value.mode == 3);
    save_failure = 0;

    /* Slow storage cannot expose the intended next mode before it is active.
     * A capture during that interval takes the prior complete live choice. */
    pthread_t writer;
    block_save = 1;
    assert(!pthread_create(&writer, NULL, set_one, NULL));
    assert(!pthread_mutex_lock(&save_mutex));
    while (!save_entered) assert(!pthread_cond_wait(&save_condition, &save_mutex));
    assert(iq4_f1_mode_get_01() == 6);
    allow_save = 1;
    assert(!pthread_cond_broadcast(&save_condition));
    assert(!pthread_mutex_unlock(&save_mutex));
    assert(!pthread_join(writer, NULL));
    block_save = 0;
    assert(iq4_f1_mode_get_01() == 1);
    unsigned prior_saves = save_calls;
    for (unsigned i = 0; i < 100000; ++i) assert(iq4_f1_mode_get_01() == 1);
    assert(save_calls == prior_saves && load_calls == 1);

    /* One UI writer versus an independent capture reader. Every observed
     * word is one complete off/ratio choice; no separate enabled read exists. */
    assert(!pthread_create(&writer, NULL, change_choices, NULL));
    while (!__atomic_load_n(&stress_ready, __ATOMIC_ACQUIRE)) sched_yield();
    __atomic_store_n(&stress_go, 1, __ATOMIC_RELEASE);
    unsigned samples = 0;
    do {
        assert(iq4_f1_mode_get_01() < IQ4_RATIO_MASK_MODE_COUNT);
        ++samples;
    } while (!__atomic_load_n(&stress_done, __ATOMIC_ACQUIRE));
    assert(!pthread_join(writer, NULL));
    assert(samples > 0 && load_calls == 1);
    assert(iq4_f1_mode_get_01() == 99999u % IQ4_RATIO_MASK_MODE_COUNT);
    puts("PASS live atomic ratio snapshot: off/toggle, all ratios, zero opacity, failed/slow persistence, frozen capture and concurrent reader");
    return 0;
}
