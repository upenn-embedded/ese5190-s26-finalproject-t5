#ifndef MYBREW_ULTRASONIC_H
#define MYBREW_ULTRASONIC_H
#include <stdbool.h>
#include <stdint.h>
void ultrasonic_init(void);
/* Timer1, clock /8. Bounded polling, at most ~12 ms.
 * Returns 1..SONAR_MAX_MM, or 0 = no object within 1 m / no valid echo. */
uint16_t ultrasonic_distance_mm(void);
#endif
