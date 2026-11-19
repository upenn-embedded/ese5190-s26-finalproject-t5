#ifndef COFFEE_UI_H_
#define COFFEE_UI_H_

#include <stdint.h>

/* Four application states supplied by the coffee-machine controller. */
typedef enum {
    COFFEE_WAIT_CUP = 0,
    COFFEE_CONFIGURE,
    COFFEE_BREWING,
    COFFEE_READY
} CoffeeStage;

typedef struct {
    CoffeeStage stage;
    uint16_t water_g;
    uint16_t coffee_g;
    uint16_t milk_g;
    int16_t milk_temp_c;   /* Integer degrees Celsius: e.g. 25 = 25C */
    uint16_t dispensed_g;    /* actual cumulative dispensed mass, for BREWING */
    uint16_t target_g;       /* planned total mass, for BREWING */
} CoffeeUIData;

/* Call once after lcd_init(); draws static layout. */
void CoffeeUI_Init(void);

/* Call when controller data changes. Only affected screen regions are redrawn. */
void CoffeeUI_Update(const CoffeeUIData *data);

#endif /* COFFEE_UI_H_ */
