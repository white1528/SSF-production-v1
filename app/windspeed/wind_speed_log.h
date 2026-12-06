#ifndef WIND_SPEED_LOG_H
#define WIND_SPEED_LOG_H

#include <stdio.h>

#ifndef WIND_SPEED_DEBUG_ENABLE
#define WIND_SPEED_DEBUG_ENABLE 1
#endif

#if WIND_SPEED_DEBUG_ENABLE
#define WIND_SPEED_LOG_E(fmt, ...) printf("[WIND_SPEED_E] " fmt "\r\n", ##__VA_ARGS__)
#define WIND_SPEED_LOG_I(fmt, ...) printf("[WIND_SPEED_I] " fmt "\r\n", ##__VA_ARGS__)
#else
#define WIND_SPEED_LOG_E(fmt, ...) ((void)0)
#define WIND_SPEED_LOG_I(fmt, ...) ((void)0)
#endif

#endif /* WIND_SPEED_LOG_H */


