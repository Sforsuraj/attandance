#ifndef HELPERS_H
#define HELPERS_H

#include <Arduino.h>

class Helpers {
public:
    static void triggerBuzzer(uint8_t pin, uint32_t durationMs, uint8_t count);
};

#endif