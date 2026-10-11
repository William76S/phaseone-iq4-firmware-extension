#ifndef IQ4_MANUAL_WB_BACKUP84_H
#define IQ4_MANUAL_WB_BACKUP84_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
struct Iq4ManualWbBackup84 {
    uint32_t mode;
    float active[3];
    float custom3[3];
};
/* Preserve the first pre-Manual snapshot; never replace an existing leaf.
 * 1: durable valid backup, -1: invalid values/record, -2: I/O or identity. */
int iq4_manual_wb_backup_84(const struct Iq4ManualWbBackup84 *);
#ifdef __cplusplus
}
#endif
#endif
