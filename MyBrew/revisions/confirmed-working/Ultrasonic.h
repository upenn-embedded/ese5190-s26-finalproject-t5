#ifndef MYBREW_ULTRASONIC_H
#define MYBREW_ULTRASONIC_H
#include <stdbool.h>
#include <stdint.h>
void ultrasonic_init(void);
/* Timer1, clock /8. Bounded polling, at most ~6 ms; 0 means no valid echo. */
uint16_t ultrasonic_distance_mm(void);
#endif
