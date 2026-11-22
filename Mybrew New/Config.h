#ifndef MYBREW_CONFIG_H
#define MYBREW_CONFIG_H

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/* Units: grams, raw HX711 counts, or milliseconds as indicated. */
#define UART_BAUD_RATE             9600UL
#define SCALE_COUNTS_PER_GRAM      (-900L)   /* MUST calibrate for your load cell */
#define SCALE_AVERAGE_SAMPLES      8U
#define SCALE_TARE_SPAN_COUNTS     1800L     /* 2 g at the current calibration */
#define SCALE_TIMEOUT_MS           1000UL
#define TARE_TIMEOUT_MS            5000UL
#define CUP_MIN_WEIGHT_G           3U
#define CUP_CONFIRM_SAMPLES        3U
#define CUP_REMOVE_SAMPLES         2U

#define DEFAULT_WATER_G            20U
#define DEFAULT_COFFEE_G           10U
#define DEFAULT_MILK_G             20U
#define RECIPE_MAX_G               100U

#define PUMP_TIMEOUT_MS            30000UL
#define PUMP_SETTLE_MS             500UL
#define BASELINE_WAIT_MS           300UL

/* Sonar is supplementary. Cup weight, not sonar, controls the pumps. */
#define SONAR_PERIOD_MS            100UL
#define CUP_DISTANCE_MM            30U
#define CUP_RELEASE_MM             40U
#define SONAR_CONFIRM_SAMPLES      3U
#define SONAR_ECHO_TIMEOUT_US      6000UL

#define UI_REFRESH_MS              100UL

#endif
