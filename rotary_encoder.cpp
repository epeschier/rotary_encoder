#include "rotary_encoder.h"

// Debounce interval in ms
#define BUTTON_DEBOUNCE_MS 20

// Static instance pointer (required for static ISR)
RotaryEncoder* RotaryEncoder::instance = nullptr;


// Quadrature state table
const int8_t RotaryEncoder::enc_states[16] = {
    0,-1, 1,0,
    1, 0, 0,-1,
   -1, 0, 0, 1,
    0, 1,-1,0
};

RotaryEncoder::RotaryEncoder(uint8_t clk, uint8_t dt, uint8_t pinButton)
    : clk(clk), dt(dt), pinButton(pinButton), position(0), oldState(0) {}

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
    position += enc_states[index & 0x0F];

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

    if (reading != lastButtonReading) {
        lastButtonDebounceTime = now;
    }
    lastButtonReading = reading;

    if ((now - lastButtonDebounceTime) > BUTTON_DEBOUNCE_MS) {
        // Button is active low
        if (reading == LOW && !buttonWasPressed) {
            buttonWasPressed = true;
            pressed = true;
        }
        if (reading == HIGH) {
            buttonWasPressed = false;
        }
    }
    return pressed;
}

void RotaryEncoder::setMinMax(int min, int max) {
    minPosition = min * 4;
    maxPosition = max * 4;
    // Clamp current position if needed
    if (position < minPosition) position = minPosition;
    if (position > maxPosition) position = maxPosition;
}


