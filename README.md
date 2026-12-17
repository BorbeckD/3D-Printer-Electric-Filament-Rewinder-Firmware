# Electric Filament Rewinder for Dry Boxes

Arduino firmware by [Denis Borbeck (44656e) on Printables](https://www.printables.com/@44656e_230102).

One controller takes up loose filament on up to five spools. Each dry box has its own sensor and motor driver. When a sensor detects slack, the controller starts the corresponding motor. Once the slack is gone, the motor stops. The controller runs independently of the 3D printer.

> **Before first use**  
> An open or disconnected sensor input reads `HIGH` and requests rewinding. Make sure every unused input reads `LOW`. The firmware checks all five inputs, even if you have installed only one rewinder.

## Hardware

- An Arduino-compatible controller with enough digital pins for the selected pin assignments
- One digital filament slack sensor, stepper driver and stepper motor per spool
- A rewinding mechanism for each spool, such as the planetary gearbox in this project

The original build used a TB6600 driver and a NEMA 17 stepper motor rated at 17 NÂ·cm and 1 A.

## Pin assignments

The table lists the digital pin numbers used in `driver-control.h` on the controller side.

| Dry box | Sensor input | Driver enable output |
| --- | ---: | ---: |
| 1 | 33 | 51 |
| 2 | 35 | 49 |
| 3 | 37 | 47 |
| 4 | 39 | 45 |
| 5 | 41 | 43 |

**Pin 24** supplies the shared STEP signal. The sketch drives an active channelâ€™s enable output `HIGH` and an idle or suspended channelâ€™s output `LOW`. Check that your driver wiring matches this polarity. Motor direction is set externally because the sketch does not control a DIR pin.

## Installation

1. Extract the ZIP and keep `Prusa-Board.ino` and `driver-control.h` together in the `Prusa-Board` folder.
2. Open `Prusa-Board.ino` in the Arduino IDE. Select your board and port.
3. Compare the pin assignments above with your wiring. Edit the pin definitions in `driver-control.h` if needed.
4. Verify the sketch and upload it to the controller.

The sketch includes `Wire.h`, `wiring_constants.h` and `wiring_digital.h`. If a header is missing during compilation, check the selected board package and its Arduino core.

## First test

Start with one channel and keep the other inputs `LOW`. The sensor inputs use `INPUT_PULLUP`.

| Test | Expected response |
| --- | --- |
| All inputs read `LOW` | All enable outputs are `LOW` and the built-in LED is off. |
| Introduce slack in the first dry box | Pin 33 reads `HIGH`. Pin 51 goes `HIGH`, the LED lights and the spool should take up filament. |
| Remove the slack | Pin 33 returns to `LOW`. Pin 51 goes `LOW` and the channel resets for the next run. |

If the spool feeds filament out, check the driverâ€™s direction setting. If the LED stays on, check the other sensor inputs for an open connection.

## Adjusting speed and run length

Edit these constants in `driver-control.h`, then upload the sketch again.

| Constant | Default | Effect |
| --- | ---: | --- |
| `DELAY_CYCLES_START` | 4000 | Initial delay between STEP transitions. A larger value gives a slower start. |
| `DELAY_CYCLES` | 500 | Minimum delay. A larger value reduces the maximum pulse rate. |
| `ACELERATION` | 1 | Amount subtracted from the delay per active control cycle. A larger value shortens the ramp. |
| `STEPS_TO_RETRACT` | 150000 | Number of consecutive active control cycles allowed before the counter exceeds the limit. |

Keep the spelling `ACELERATION` as shown in the source. The delay values control a software loop. Actual timing depends on the board, compiler and work performed in each cycle.

### Continuous rewind limit

Each call to `tick()` reads the sensors and toggles STEP once. Two calls produce one full pulse period. The limit therefore counts active control cycles. With the default setting, a continuous request lasts about 75,000 pulse periods. The amount of filament rewound depends on the driverâ€™s microstepping, the gear ratio and the diameter of the wound filament.

When the counter exceeds the limit, the controller drives that channelâ€™s enable output `LOW` on the next update. A `LOW` sensor reading clears the suspension and resets the counter. The next `HIGH` reading starts a new run.

### Running several spools

Each channel has its own enable output and run counter. All enabled drivers receive the same pulse rate. If multiple channels accelerate at once, the last channel still accelerating in the scan from 1 to 5 sets the shared delay. Starting another spool can therefore change the speed of a spool already turning.

Pin 24 continues to toggle when all channels are idle. Check the individual enable outputs when troubleshooting motor activity.
