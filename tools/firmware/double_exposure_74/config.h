#ifndef IQ4_DE_CONFIG74_H
#define IQ4_DE_CONFIG74_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct Iq4DeConfig74 {uint32_t flags,opacity,revision;} Iq4DeConfig74;
enum Iq4DeConfigResult74 {IQ4_DE_CONFIG_OK74=0,IQ4_DE_CONFIG_ABSENT74=1,
 IQ4_DE_CONFIG_INVALID74=2,IQ4_DE_CONFIG_IO74=3,IQ4_DE_CONFIG_UNCERTAIN157=4};
enum Iq4DeConfigResult74 iq4_de_config_load_74(Iq4DeConfig74*);
enum Iq4DeConfigResult74 iq4_de_config_save_74(const Iq4DeConfig74*);
#ifdef __cplusplus
}
#endif
#endif
