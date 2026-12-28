/* Existing module tests link the real LUT core but do not exercise card I/O.
 * The dedicated import test supplies real files and explicit card ports. */
#include "lut.h"
#include <string.h>
static unsigned test_library_count139;
static void(*test_ui_refresh140)(void);
static void*test_ui_menus140[6];static unsigned test_ui_count140;
int iq4_lut_ui_bind_140(void(*f)(void)){test_ui_refresh140=f;return f!=0;}
void iq4_lut_ui_changed_140(void){}
void iq4_lut_ui_menu_changed_140(void*p){if(test_ui_count140<6)test_ui_menus140[test_ui_count140++]=p;}
void iq4_lut_test_ui_complete_140(void){test_ui_count140=0;if(test_ui_refresh140)test_ui_refresh140();}
unsigned iq4_lut_test_ui_count_140(void){return test_ui_count140;}
void*iq4_lut_test_ui_menu_140(unsigned i){return i<test_ui_count140?test_ui_menus140[i]:0;}
void iq4_lut_test_library_count_139(unsigned n){test_library_count139=n;}
unsigned iq4_lut_status_133(void){return IQ4_LUT_EMPTY133;}
unsigned iq4_lut_recovery_notice_157(void){return 0;}
int iq4_lut_has_selection_157(void){char title[65]={0};iq4_lut_title_133(title,sizeof title);return !!title[0];}
int iq4_lut_request_import_133(unsigned card){return card==10||card==11;}
void iq4_lut_cancel_import_133(void){}
int iq4_lut_import_pending_133(void){return 0;}
int iq4_lut_import_drain_133(void){return 0;}
void iq4_lut_startup_139(void){}
void iq4_lut_selected_name_139(char*p,size_t n){if(n)*p=0;}
int iq4_lut_library_refresh_139(void){return 1;}
unsigned iq4_lut_library_count_139(unsigned card){(void)card;return test_library_count139;}
int iq4_lut_library_name_139(unsigned c,unsigned i,char*b,size_t n){(void)c;(void)i;if(n)b[0]=0;return 0;}
uint64_t iq4_lut_library_item_139(unsigned c,unsigned i,char*b,size_t n){(void)c;if(n)b[0]=0;if(i>=test_library_count139)return 0;const char*s="Amber.cube";size_t k=strlen(s);if(k>=n)return 0;memcpy(b,s,k+1);return UINT64_C(256)+i+1;}
int iq4_lut_library_selected_139(unsigned c,unsigned i){(void)c;(void)i;return 0;}
int iq4_lut_library_select_139(unsigned c,unsigned i){(void)c;(void)i;return 0;}
int iq4_lut_library_select_item_139(unsigned c,uint64_t i){(void)c;return i>=257&&i<257+test_library_count139;}
int iq4_lut_choose_mode_139(unsigned v){return iq4_lut_set_mode_133(v);}
int iq4_lut_choose_strength_139(unsigned v){return iq4_lut_set_strength_133(v);}

void *iq4_film_menu_root_151(void){return 0;} /* Group placement tested by native-menu suite. */
