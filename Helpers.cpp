#include "Helpers.h"

void Helpers::triggerBuzzer(uint8_t pin, uint32_t durationMs, uint8_t count) {
    for (uint8_t i = 0; i < count; i++) {
        digitalWrite(pin, HIGH);
        delay(durationMs);
        digitalWrite(pin, LOW);
        if (i < count - 1) delay(durationMs);
    }
}