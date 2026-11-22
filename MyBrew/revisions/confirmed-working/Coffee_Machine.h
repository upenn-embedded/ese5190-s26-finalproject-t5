#ifndef COFFEE_MACHINE_H
#define COFFEE_MACHINE_H

/*
 * Initialize the coffee-machine application data.
 *
 * Hardware drivers and the LCD should already be initialized
 * before this function is called.
 */
void CoffeeMachine_Init(void);

/*
 * Run one application update (sonar polling is bounded to about 6 ms).
 *
 * This function reads user-input events, updates the recipe,
 * changes the system state, and refreshes the LCD when needed.
 */
void CoffeeMachine_Update(void);

#endif