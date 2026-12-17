// Electric filament rewinder for dry boxes.
// See driver-control.h for pin assignments, pulse timing, and the rewind limit.

#include <Wire.h>
#include "driver-control.h"

// The global controller configures the driver and sensor pins before setup().
Driver c_driver;

void setup()   {
  // Enable serial output here to use the optional trace in Driver::update_state().
  //Serial.begin(9600);

  // Start with the activity indicator off.
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);
}

void loop() {
  // Clear the indicator first. An active channel sets it HIGH during tick().
  digitalWrite(LED_BUILTIN, LOW);

  // Each call reads all five sensors and toggles the shared step output once.
  // Extra work in this loop increases the time between step edges.
  c_driver.tick();
}
