#include "rotary_encoder.h"

// Debounce interval in ms is now a constructor parameter

// Static instance pointer (required for static ISR)
RotaryEncoder* RotaryEncoder::instance = nullptr;


// Quadrature state table
const int8_t RotaryEncoder::enc_states[16] = {
    0,-1, 1,0,
    1, 0, 0,-1,
   -1, 0, 0, 1,
    0, 1,-1,0
};

RotaryEncoder::RotaryEncoder(uint8_t clk, uint8_t dt, uint8_t pinButton, uint16_t debounceMs)
    : clk(clk), dt(dt), pinButton(pinButton), debounceMs(debounceMs), position(0), oldState(0) {}

void RotaryEncoder::begin() {
    instance = this;

    pinMode(clk, INPUT);
    pinMode(dt, INPUT);
    pinMode(pinButton, INPUT);

    oldState = (digitalRead(clk) << 1) | digitalRead(dt);

    attachInterrupt(digitalPinToInterrupt(clk), isrA, CHANGE);
    attachInterrupt(digitalPinToInterrupt(dt), isrB, CHANGE);

    // Initialize button state to avoid false press on first read
    lastButtonReading = digitalRead(pinButton);
    buttonWasPressed = (lastButtonReading == LOW); // active low
    lastButtonDebounceTime = millis();
}

void RotaryEncoder::isrA() {
    instance->update();
}

void RotaryEncoder::isrB() {
    instance->update();
}

void RotaryEncoder::update() {
    uint8_t state = (digitalRead(clk) << 1) | digitalRead(dt);
    uint8_t index = (oldState << 2) | state;
    int8_t delta = enc_states[index & 0x0F];
    position += delta;

    // Record last movement time and delta
    if (delta != 0) {
        lastTurnTime = millis();
        lastTurnDelta = delta;
    }

    // Clamp position to min/max
    if (position < minPosition) position = minPosition;
    if (position > maxPosition) position = maxPosition;
    oldState = state;
}

int RotaryEncoder::getPosition() const {
    return position / 4;
}

void RotaryEncoder::setPosition(int p) {
    position = p * 4;
    // Clamp position to min/max
    if (position < minPosition) position = minPosition;
    if (position > maxPosition) position = maxPosition;
}

bool RotaryEncoder::buttonPressed() {
    bool reading = digitalRead(pinButton);
    unsigned long now = millis();
    bool pressed = false;

    // Debounce: only update state if stable for debounceMs
    if (reading != lastButtonReading) {
        lastButtonDebounceTime = now;
    }

    if ((now - lastButtonDebounceTime) > debounceMs) {
        // Only act if the reading has been stable
        if (reading != buttonWasPressed) {
            buttonWasPressed = reading;
            if (buttonWasPressed == LOW) {
                // Button was just pressed (active low)
                pressed = true;
                // If a turn occurred within the last debounceMs, revert it
                if ((now - lastTurnTime) < debounceMs && lastTurnDelta != 0) {
                    position -= lastTurnDelta;
                    // Clamp position to min/max
                    if (position < minPosition) position = minPosition;
                    if (position > maxPosition) position = maxPosition;
                }
            }
        }
    }
    lastButtonReading = reading;
    return pressed;
}

void RotaryEncoder::setMinMax(int min, int max) {
    minPosition = min * 4;
    maxPosition = max * 4;
    // Clamp current position if needed
    if (position < minPosition) position = minPosition;
    if (position > maxPosition) position = maxPosition;
}


