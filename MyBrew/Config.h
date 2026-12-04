#ifndef MYBREW_CONFIG_H
#define MYBREW_CONFIG_H

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/* Units: grams, raw HX711 counts, or milliseconds as indicated. */
#define UART_BAUD_RATE             9600UL
#define SCALE_COUNTS_PER_GRAM      (-413L)   /* MUST calibrate for your load cell */
#define SCALE_AVERAGE_SAMPLES      8U
#define SCALE_TARE_SPAN_COUNTS     500L     /* 1.2 g at the current calibration */
#define SCALE_TIMEOUT_MS           1000UL
#define TARE_TIMEOUT_MS            5000UL
#define CUP_MIN_WEIGHT_G           2U
#define CUP_CONFIRM_SAMPLES        3U
#define CUP_REMOVE_SAMPLES         2U

#define DEFAULT_WATER_G            0U
#define DEFAULT_COFFEE_G           0U
#define DEFAULT_MILK_G             0U
#define RECIPE_MAX_G               100U

#define PUMP_TIMEOUT_MS            100000UL
#define PUMP_SETTLE_MS             500UL
#define BASELINE_WAIT_MS           300UL

/* Sonar is supplementary. Cup weight, not sonar, controls the pumps. */
#define SONAR_PERIOD_MS            100UL
#define CUP_DISTANCE_MM            50U
#define CUP_RELEASE_MM             60U
#define SONAR_CONFIRM_SAMPLES      3U
#define SONAR_MAX_MM               1000U    /* Ignore anything beyond 1 m. */
#define SONAR_ECHO_TIMEOUT_US      6000UL   /* ~1.03 m round trip; > SONAR_MAX_MM */

/* Standby: in TARE / WAIT_CUP, nothing within SONAR_MAX_MM for this long
 * turns the screen off. One echo within 1 m (or a knob press) wakes it. */
#define STANDBY_TIMEOUT_MS         10000UL
#define LCD_ON_BRIGHTNESS          255U

/* Empty reservoir: a pump that runs this long while the cup gains less than
 * EMPTY_MIN_GAIN_G is treated as pumping from an empty container. */
#define EMPTY_CHECK_MS             10000UL
#define EMPTY_MIN_GAIN_G           1
#define EMPTY_BEEP_MS              1000U

/* Drink ready: two short, higher-pitched beeps. */
#define READY_BEEP_COUNT           2U
#define READY_BEEP_MS              120U
#define READY_GAP_MS               100U

/* 0 = active buzzer (has its own oscillator, just needs DC).
 * 1 = passive buzzer: PD0 is toggled by the 4 kHz Timer2 tick.
 * Tone = 2000 Hz / half-period ticks (only matters for a passive buzzer). */
#define BUZZER_PASSIVE             1
#define BUZZER_LOW_HALF_TICKS      4U   /* 500 Hz: empty reservoir */
#define BUZZER_HIGH_HALF_TICKS     1U   /* 2 kHz: drink ready */

#define UI_REFRESH_MS              100UL

#endif
