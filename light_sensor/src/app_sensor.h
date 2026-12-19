
#ifndef APP_SENSOR_H
#define APP_SENSOR_H

#include <stdbool.h>

#define LIGHT_SENSOR_PIN 27
#define DARK_LEVEL 1

typedef void (*light_changed_f)(bool);

void init_hw(light_changed_f callback);
bool is_light_low(void);

#endif