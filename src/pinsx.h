#ifndef PINSX_H_
#define PINSX_H_

// Board selection — default_config.h keys the hw_caps model string off this.
#define IOT_PULSE_X

 // Specific pin mappings for IOT_PULSE_X
    #define RELAY1 13
    #define RELAY2 27
    #define RELAY3 2
    #define RELAY4 18
    #define RELAY5 19
    #define RELAY6 22


    #define PIN_INPUT1 35  // 19
    #define PIN_INPUT2 34  // 22
    #define PIN_INPUT3 39
    #define PIN_INPUT4 36

    #define PIN_POTENTIOMETER 33

    // Config/portal button. NOT the reference board's assignment: there
    // PIN_PROGRAM is PIN_INPUT4 = GPIO39, but on this board inputs 3 and 4 are
    // swapped and GPIO39 carries CYL_END_STROKE. GPIO36 is the free one here.
    //
    // GPIO34-39 are input-only with NO internal pull-up, so INPUT_PULLUP on this
    // pin is a silent no-op — it needs an external pull-up to 3V3 or the portal
    // will trigger on noise.
    #define PIN_PROGRAM         PIN_INPUT4   // GPIO36

    // Logical names — inputs
    #define START_SENSOR        PIN_INPUT1   // strap presence / trigger
    #define CUTTER_CONFIRM      PIN_INPUT2   // cutter done sensor
    #define CYL_END_STROKE      PIN_INPUT3   // cylinder end-of-stroke sensor

    // Logical names — outputs
    #define HOLD_CYLINDER       RELAY1       // clamp/hold solenoid
    #define AIR_FLOW            RELAY2       // blow solenoid
    #define COLLECT_CYLINDER    RELAY3       // eject/collect solenoid

    #define PIN_RS485_FLCTRL 5
    #define thermoDO 12
    #define thermoCS 15
    #define thermoCLK 14
    #define BIN_BUZZER 4
    // Define the LED pin and the number of LEDs in the WS2812B strip
    #define RGB_LED_PIN 23        // GPIO pin where WS2812B is connected
    #define NUM_LEDS 1       // Only one LED

// NOTE: unlike the sewing client, no status LED is mapped onto a relay here.
// RELAY1/2/3 drive HOLD_CYLINDER / AIR_FLOW / COLLECT_CYLINDER — blinking them
// as indicators would fire the pneumatics. core/led_status uses the WS2812 above.

#endif /* PINSX_H_ */