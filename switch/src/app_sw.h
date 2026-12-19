
#ifndef APP_SW_H
#define APP_SW_H

#include <stdbool.h>

#define RELAY_PIN 26
#define BUTTON_PIN 23

void init_hw(void);
void switch_set(bool status);
bool switch_get(void);

#endif
