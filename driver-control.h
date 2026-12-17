#include "wiring_constants.h"
#include "wiring_digital.h"

// Electric filament rewinder for up to five dry boxes.
// Tested with a TB6600 driver and a NEMA 17 stepper motor (17 Ncm, 1 A).
//
// Written by Denis Borbeck (44656e)
// https://www.printables.com/@44656e_230102

// Each driver has its own enable output. The sketch sets it HIGH
// while the corresponding channel is active and LOW otherwise.
#define PIN_ENABLE01    51
#define PIN_ENABLE02    49
#define PIN_ENABLE03    47
#define PIN_ENABLE04    45
#define PIN_ENABLE05    43

// All five drivers share one step signal, toggled in software.
#define PIN_PULSE      24

// Match each sensor to the enable output with the same channel number.
#define PIN_INPUT05    41
#define PIN_INPUT04    39
#define PIN_INPUT03    37
#define PIN_INPUT02    35
#define PIN_INPUT01    33

// Shorter delays between signal transitions increase the pulse rate.
// delayCycles() converts these values to busy-wait loop iterations.
#define DELAY_CYCLES 500 // Minimum delay setting at full speed.
#define DELAY_CYCLES_START 4000 // Initial delay setting for each channel.
#define  ACELERATION 1 // Amount subtracted from the delay per active tick.

// Limit continuous rewinding if a sensor stays HIGH, for example
// when a spool is empty. The counter advances once per active tick.
// Two ticks make one full pulse period on the shared step output.
#define STEPS_TO_RETRACT 150000

class Driver
{
public:

  bool        up_level        =false; // Last level written to the step output.

  // Channels use indices 1 through 5. Index 0 is unused.
  short       enable_pin_array[6];    // Enable pin assigned to each driver.
  short       status_pin_array[6];    // Most recent sensor readings.
  bool        not_suspend_array[6];   // False after a channel exceeds its limit.
  long        current_speed_array[6]; // Delay setting for each channel's ramp.
  long        current_speed;          // Shared delay used for the next transition.
  long        step_counter_array[6];  // Active ticks since the last LOW reading.

  // Configure the pins and initialize all channels before setup() runs.
  Driver()
  {
      this->current_speed = DELAY_CYCLES_START;

      // Start each channel ready to rewind at the initial pulse rate.
      for(int i =0; i<6; i++)
      {
        this->step_counter_array[i] = 0;
        this->not_suspend_array[i] =true;
        this->current_speed_array[i] =DELAY_CYCLES_START;
      }

      enable_pin_array[1] = PIN_ENABLE01;
      enable_pin_array[2] = PIN_ENABLE02;
      enable_pin_array[3] = PIN_ENABLE03;
      enable_pin_array[4] = PIN_ENABLE04;
      enable_pin_array[5] = PIN_ENABLE05;

      // Configure the five enable outputs and the shared step output.
      pinMode(PIN_ENABLE01,     OUTPUT);
      pinMode(PIN_ENABLE02,     OUTPUT);
      pinMode(PIN_ENABLE03,     OUTPUT);
      pinMode(PIN_ENABLE04,     OUTPUT);
      pinMode(PIN_ENABLE05,     OUTPUT);
      pinMode(PIN_PULSE,        OUTPUT);

      // The internal pull-ups make an open input read HIGH.
      // Pulling an input to ground makes it read LOW.
      pinMode(PIN_INPUT01, INPUT_PULLUP);
      pinMode(PIN_INPUT02, INPUT_PULLUP);
      pinMode(PIN_INPUT03, INPUT_PULLUP);
      pinMode(PIN_INPUT04, INPUT_PULLUP);
      pinMode(PIN_INPUT05, INPUT_PULLUP);
  }

  // Read all sensors once, then update the drivers before the next step edge.
  void update_state()
  {
      status_pin_array[1] = digitalRead(PIN_INPUT01);
      status_pin_array[2] = digitalRead(PIN_INPUT02);
      status_pin_array[3] = digitalRead(PIN_INPUT03);
      status_pin_array[4] = digitalRead(PIN_INPUT04);
      status_pin_array[5] = digitalRead(PIN_INPUT05);

      for(int i =1; i<=5; i++)
      {
        // A HIGH input requests rewinding unless the channel is suspended.
        if(status_pin_array[i] == HIGH && this->not_suspend_array[i])
        {
           digitalWrite(this->enable_pin_array[i],HIGH);
           digitalWrite(LED_BUILTIN, HIGH);

           // Count this active tick. Once the count exceeds the limit,
           // the next update drives the enable output LOW.
           this->step_counter_array[i]++;
           if(this->step_counter_array[i] > STEPS_TO_RETRACT)
           {
            this->not_suspend_array[i] = false;
           }

          // Shorten the delay as this channel accelerates. If several
          // channels are ramping up, the last one processed sets the
          // pulse rate for all enabled drivers.
          if (this->current_speed_array[i] > DELAY_CYCLES)
          {
              this->current_speed_array[i] = this->current_speed_array[i] - ACELERATION;
              this->current_speed = this->current_speed_array[i];
          }
          else
          {
            // At full speed, leave the shared delay unchanged.
            this->current_speed_array[i] = DELAY_CYCLES;
          }
        }
        else
        {
          // Stop this channel and reset its ramp for the next start.
          digitalWrite(this->enable_pin_array[i],LOW);
          this->current_speed_array[i] = DELAY_CYCLES_START;
        }

        // A LOW reading clears the suspension and resets the counter.
        // The channel can rewind again when its input returns HIGH.
        if(status_pin_array[i] == LOW)
        {
          this->not_suspend_array[i] = true;
          this->step_counter_array[i] = 0;

            // Optional serial trace for LOW readings. Enable Serial in setup() first.
            //Serial.print("Un-Suspend: ");
            //Serial.print(i);
            //Serial.print("\n");
        }
      }
  }

  // The loop runs cycles / 3 times. Its duration depends on the CPU and compiler.
  // Sensor reads and output updates also add time between step edges.
  void delayCycles(uint32_t cycles) {
  for (volatile uint32_t i = 0; i < cycles / 3; i++) {
    // The volatile counter keeps the compiler from removing the delay loop.
      }
  }

  // Toggle the shared step output even when all enable outputs are LOW.
  void stepp_toggle()
  {
    delayCycles(this->current_speed);

    if(up_level)
    {
        digitalWrite(PIN_PULSE,LOW);
        up_level = false;
    }
    else
    {
        digitalWrite(PIN_PULSE,HIGH);
        up_level = true;
    }
  }

  // Run one control cycle and generate one edge of the shared step signal.
  int tick()
  {
    update_state();
    stepp_toggle();
  }
};
