#ifndef ROTARY_ENCODER_H
#define ROTARY_ENCODER_H

#include <Arduino.h>

class RotaryEncoder {
public:
    RotaryEncoder(uint8_t clk, uint8_t dt, uint8_t pinButton, uint16_t debounceMs);

    void begin();             // set up pins + interrupts

    int getPosition() const;
    void setPosition(int p);

    // Set min and max allowed positions (in detents)
    void setMinMax(int min, int max);

    // Returns true if button was pressed since last call
    bool buttonPressed();


private:
    uint8_t clk, dt, pinButton;
    uint16_t debounceMs;
    volatile int position;
    volatile uint8_t oldState;

    int minPosition = 0;
    int maxPosition = 99;

    bool buttonState = false;
    bool buttonWasPressed = false;
    unsigned int lastButtonDebounceTime = 0;
    bool lastButtonReading = HIGH;

    unsigned long lastTurnTime = 0;
    int8_t lastTurnDelta = 0;

    static RotaryEncoder* instance;   // static pointer for ISRs

    static void isrA();
    static void isrB();

    static const int8_t enc_states[16];

    void update();            // called from interrupts
};
#endif