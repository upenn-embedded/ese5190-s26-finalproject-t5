#ifndef TIMEBASE_H
#define TIMEBASE_H

#include <stdint.h>

/* Timer1 CTC interrupt provides a 1 ms monotonic timebase. */
void timebase_init(void);
uint32_t millis(void);

#endif /* TIMEBASE_H */
