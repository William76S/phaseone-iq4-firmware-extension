#ifndef IQ4_LOCALIZATION_70_H
#define IQ4_LOCALIZATION_70_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { IQ4_L10N_RATIO70=1252,IQ4_L10N_OPACITY70,IQ4_L10N_VIDEO70,
 IQ4_L10N_DE70,IQ4_L10N_DE_OPACITY70,IQ4_L10N_JPEG_SIZE70,IQ4_L10N_XQD70,
 IQ4_L10N_JPEG_TIMING70,IQ4_L10N_MANUAL_WB84,IQ4_L10N_WB_PICK88,
 IQ4_L10N_WB_STEP89,IQ4_L10N_WB_K_STEP89,IQ4_L10N_WB_TINT_STEP89,IQ4_L10N_PERSPECTIVE90,IQ4_L10N_PERSPECTIVE_LENS90,IQ4_L10N_STANDBY96,IQ4_L10N_STANDBY_TRACE99,IQ4_L10N_MELODY99,IQ4_L10N_JPEG_CROP112 };
int iq4_l10n_chinese_70(void);
const char *iq4_l10n_text_70(const char *);
char *iq4_l10n_copy_70(char *,int32_t,const char *);
void iq4_l10n_title_bind_70(void *,uint32_t);
const char *iq4_l10n_title_text_70(void *,uint32_t);
#ifdef __cplusplus
}
#endif
#endif
