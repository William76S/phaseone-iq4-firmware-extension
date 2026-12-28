#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { IQ4_LUT_OFF133=0,IQ4_LUT_LV133=1,IQ4_LUT_JPEG133=2,IQ4_LUT_BOTH133=3 };
enum { IQ4_LUT_EMPTY133,IQ4_LUT_READY133,IQ4_LUT_WAIT133,IQ4_LUT_READING133,
 IQ4_LUT_CARD133,IQ4_LUT_FILE133,IQ4_LUT_PARSE133,IQ4_LUT_MEMORY133,IQ4_LUT_CANCEL133,
 IQ4_LUT_SCANNING139,IQ4_LUT_SAVING139,IQ4_LUT_SAVE_FAILED139,IQ4_LUT_RESTORE_FAILED139,IQ4_LUT_RECOVERED139 };
unsigned iq4_lut_mode_133(void);
unsigned iq4_lut_strength_133(void);
unsigned iq4_lut_status_133(void);
unsigned iq4_lut_recovery_notice_157(void);
int iq4_lut_has_selection_157(void);
int iq4_lut_set_mode_133(unsigned);
int iq4_lut_set_strength_133(unsigned);
int iq4_lut_request_import_133(unsigned card);
void iq4_lut_cancel_import_133(void);
int iq4_lut_import_pending_133(void);
int iq4_lut_import_drain_133(void); /* Existing JPEG worker, with its performance lease. */
void iq4_lut_title_133(char*,size_t);
/* A nonzero key owns one reference. Snapshots include immutable strength and
 * model generation; changing the menu cannot recolor an already queued shot. */
uint64_t iq4_lut_capture_133(void);
uint64_t iq4_lut_display_133(void);
int iq4_lut_retain_133(uint64_t);
void iq4_lut_release_133(uint64_t);
int iq4_lut_rgb_133(uint64_t,const uint8_t*,uint8_t*,uint32_t,uint32_t,int(*)(void));
int iq4_lut_lcd_133(uint64_t,uint8_t*,int32_t,int32_t,int32_t,int32_t);
/* Import reads a bounded file first, parses off the UI thread, then commits. */
typedef struct Iq4Cube133 Iq4Cube133;
Iq4Cube133 *iq4_cube_parse_133(const char*,size_t,unsigned*);
void iq4_cube_free_133(Iq4Cube133*);
int iq4_lut_install_133(Iq4Cube133*); /* transfers ownership on success only */
/* Card library, persistent selection and startup restoration. File I/O is
 * confined to startup and the existing idle worker, never pixel callbacks. */
enum { IQ4_LUT_LIBRARY_MAX139=32,IQ4_LUT_LIBRARY_MERGED139=64,IQ4_LUT_NAME_BYTES139=128 };
void iq4_lut_startup_139(void);
void iq4_lut_selected_name_139(char*,size_t);
int iq4_lut_library_refresh_139(void);
/* card=0 selects the merged, filename-deduplicated view (XQD wins). */
unsigned iq4_lut_library_count_139(unsigned card);
int iq4_lut_library_name_139(unsigned card,unsigned index,char*,size_t);
uint64_t iq4_lut_library_item_139(unsigned card,unsigned index,char*,size_t);
int iq4_lut_library_select_item_139(unsigned card,uint64_t token);
int iq4_lut_library_selected_139(unsigned card,unsigned index);
int iq4_lut_library_select_139(unsigned card,unsigned index);
int iq4_lut_choose_mode_139(unsigned);
int iq4_lut_choose_strength_139(unsigned);
/* Resident original-queue bridge: bind on UI, notify from worker, refresh only
 * on that UI queue. The callback and menu graphs live for the process. */
int iq4_lut_ui_bind_140(void(*refresh)(void));
void iq4_lut_ui_changed_140(void);
void iq4_lut_ui_menu_changed_140(void*);
/* Reserved models have a reference but are not visible to a capture until
 * commit. This lets failed persistence leave the previous model intact. */
uint64_t iq4_lut_reserve_139(Iq4Cube133*);
int iq4_lut_commit_139(uint64_t,unsigned mode,unsigned strength);
int iq4_lut_settings_139(unsigned mode,unsigned strength);
void *iq4_cube_encode_139(const Iq4Cube133*,size_t*);
Iq4Cube133 *iq4_cube_decode_139(const void*,size_t);
#ifdef __cplusplus
}
struct Iq4LutLease133 {
 uint64_t key=0;
 Iq4LutLease133()=default;
 explicit Iq4LutLease133(uint64_t k):key(iq4_lut_retain_133(k)?k:0){}
 ~Iq4LutLease133(){iq4_lut_release_133(key);}
 Iq4LutLease133(const Iq4LutLease133&)=delete;
 Iq4LutLease133&operator=(const Iq4LutLease133&)=delete;
};
#endif
