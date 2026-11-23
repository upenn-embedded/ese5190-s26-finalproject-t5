#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include <stdint.h>

void ultrasonic_init(void);

/*
 * Trigger one bounded measurement and return millimeters.
 * Returns 0 when no valid echo is received before SONAR_TIMEOUT_US.
 */
uint16_t ultrasonic_distance_mm(void);

#endif /* ULTRASONIC_H */
