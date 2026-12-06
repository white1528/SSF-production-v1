#ifndef APP_518P_TYPES_H
#define APP_518P_TYPES_H

#include <stdint.h>

typedef struct
{
    float pv;
    float sv;
    uint8_t mv;
    uint8_t status_word;
} app_518p_status_t;

#endif


