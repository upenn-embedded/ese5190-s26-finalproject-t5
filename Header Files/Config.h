#ifndef MYBREW_CONFIG_H
#define MYBREW_CONFIG_H

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/* Recipe and display defaults. */
#define RECIPE_MAX_G              100U
#define DEFAULT_WATER_G           20U
#define DEFAULT_COFFEE_G          10U
#define DEFAULT_MILK_G            20U
#define MILK_TEMP_F10             720

/* HX711 calibration: added grams = (raw - baseline) / counts-per-gram. */
#define SCALE_COUNTS_PER_GRAM     (-900.0f)
#define SCALE_AVERAGE_SAMPLES     8U
#define SCALE_TIMEOUT_MS          1500UL
#define TARE_EMPTY_DELAY_MS       1000UL
#define TARE_TIMEOUT_MS           7000UL

/* Dispensing safety limits. */
#define PUMP_TIMEOUT_MS           30000UL
#define PUMP_SETTLE_MS            500UL

/* Ultrasonic cup detection. Adjust after measuring the final enclosure. */
#define CUP_DISTANCE_MM           30U
#define CUP_RELEASE_MM            40U
#define CUP_CONFIRM_SAMPLES       3U
#define SONAR_PERIOD_MS           70UL
#define SONAR_TIMEOUT_US          6000U

/* UART diagnostics. */
#define UART_BAUD_RATE            9600UL
#define SERIAL_REPORT_MS          1000UL

#endif /* MYBREW_CONFIG_H */
