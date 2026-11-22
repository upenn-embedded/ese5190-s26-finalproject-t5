#ifndef MYBREW_CONFIG_H
#define MYBREW_CONFIG_H
#ifndef F_CPU
#define F_CPU 16000000UL
#endif
#define MILK_TEMP_F10 720 /* Existing placeholder: 72.0 F. */
#define RECIPE_MAX_G 100U
#define UART_BAUD_RATE 9600UL
#define SERIAL_REPORT_MS 1000UL
/* Existing HX711 test had RAW ONLY, no calibration curve.
 * 1 is an explicit placeholder: displayed g are raw counts until calibrated.
 * Set to (loaded_raw - empty_raw) / known_grams; negative is allowed.
 */
#define SCALE_COUNTS_PER_GRAM 1.0f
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
