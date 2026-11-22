#ifndef MYBREW_CONFIG_H
#define MYBREW_CONFIG_H
#ifndef F_CPU
#define F_CPU 16000000UL
#endif
#define MILK_TEMP_F10 720 /* Existing placeholder: 72.0 F. */
#define RECIPE_MAX_G 100U
#define UART_BAUD_RATE 9600UL
#define SERIAL_REPORT_MS 1000UL
/* Approximate calibration supplied by the user:
 * raw 554000 -> 545000 for +10 g: (545000 - 554000) / 10 = -900.
 * Added grams = (raw - baseline_raw) / -900.
 * Baselines are measured by the application; 554000 is not a fixed zero.
 */
#define SCALE_COUNTS_PER_GRAM (-900.0f)
#define SCALE_AVERAGE_SAMPLES 8U
#define SCALE_TIMEOUT_MS 1500UL
#define TARE_TIMEOUT_MS 5000UL
#define PUMP_TIMEOUT_MS 30000UL
#define PUMP_SETTLE_MS 500UL
#define CUP_DISTANCE_MM 30U
#define CUP_RELEASE_MM 40U
#define SONAR_PERIOD_MS 70UL
#define CUP_CONFIRM_SAMPLES 3U
#endif
