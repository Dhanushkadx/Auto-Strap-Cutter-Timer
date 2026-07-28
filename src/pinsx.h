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