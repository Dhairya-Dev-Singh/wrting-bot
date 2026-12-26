# WRITING BOT A4 Pen Plotter

this is my writing bot. it holds a normal pen and writes or draws on a4 paper. i keep a sheet on the bed, open a page on my phone, add an image and it starts drawing. no app and no internet needed

an arduino uno runs the 3 stepper motors and the servo which lifts the pen. an esp32 makes its own wifi, gives the website and sends the drawing to the uno one line at a time. the image gets changed into pen lines in the browser itself

everything to build it is here, the cad, the stl files, code for both boards, the wiring diagram and a parts list with links.

the cad, code, website and wiring diagram are done but the real machine is not built yet. so the code has only run in a simulator, not on real hardware. some things will probably change when i build it.

![full cad model of the writing bot](images/09-real-parts.png)
![bridge, carriage and electronics](images/12-uno.png)
![close view of the carriage](images/10-carriage.png)

## Features

- writes and draws on a4 paper with a normal pen
- 3 nema 17 motors, one for left and right and two for front and back
- mgn12h linear rails and gt2 belts, 80 steps per mm
- sg90 servo lifts the pen
- esp32 makes its own wifi so there is no router needed
- plain website, works from the phone or laptop
- drawing starts by itself when an image is added, with a preview
- two types, writing or line drawing and photo
- width, speed and pen angles can be changed from the website
- both axes move together so diagonal lines come out straight
- it looks ahead so it does not stop at every small line
- it refuses any point outside the a4
- stop button slows it down and lifts the pen
- if the uno stops answering the drawing is cancelled and the website shows why
- 12 different printed parts, 19 pieces total

## BOM Bill of Materials

### Main Parts

| component | quantity | purpose | purchase link | price |
|-----------|:--------:|---------|:-------------:|------:|
| Arduino UNO R3 compatible board | 1 | controls the motors and servo | [buy here](https://robocraze.com/products/uno-r3-board-compatible-with-arduino) | $4.52 |
| CNC Shield V3 | 1 | holds the motor drivers, goes on top of the uno | [buy here](https://robocraze.com/products/cnc-shield-for-arduino) | $1.82 |
| A4988 stepper driver with heatsink | 3 | drives the stepper motors | [buy here](https://robocraze.com/products/a4988-stepper-motor-driver) | $2.55 ($0.85 each) |
| ESP32 DevKit V1 30-pin | 1 | wifi and website | [buy here](https://robocraze.com/products/esp32-development-board-with-cp2102-wifi-bluetooth-dual-core-30-pin) | $4.67 |
| NEMA 17 stepper motor 17HS4401 | 3 | moves the bridge and carriage | [buy here](https://robocraze.com/products/17hs4401-nema17-stepper-motor-40mm) | $19.86 ($6.62 each) |
| SG90 servo 180 degree | 1 | lifts the pen | [buy here](https://robocraze.com/products/sg90-micro-servo-motor) | $1.96 |
| MGN12 rail 400 mm with MGN12H block | 3 | two for the sides, one cut to 300 mm for the bridge | [buy here](https://robokits.co.in/mechanical-parts/cnc-router-xyz-axis-part/astro-lm-guide-rail-block/lm-guideways-miniature-linear-guide-linear-slider-400mm-mgn12-mgn12h) | $36.45 ($12.15 each) |
| 2020 aluminium extrusion 300 mm | 1 | bridge beam | [buy here](https://robu.in/product/easymech-20x20-t-slot-aluminium-extrusion-profile-280-mm/) | $1.93 |
| GT2 pulley 20 teeth, 5 mm bore | 3 | on the motor shafts | [buy here](https://robocraze.com/products/gt2-6mm-belt-width-20-teeth-5mm-bore-timing-pulley) | $1.50 ($0.50 each) |
| GT2 idler 20 teeth, 5 mm bore | 3 | other end of the belts | [buy here](https://robocraze.com/products/2gt-20-teeth-pulley-wheel-for-belt-6mm-perlin-passive-idler-pulley-wheel-bore-5mm) | $3.18 ($1.06 each) |
| GT2 open belt 6 mm wide | 5 m roll | around 2.7 m is used, keep some extra | [see belts here](https://robu.in/product-category/3d-printer-parts/timing-belt-and-pulley) | $4.30 |
| 12V 5A power supply | 1 | power for the motors | [buy here](https://robocraze.com/products/kento-g-12v-power-adapter-5a-60w-with-5-5mm-dc-plug-standard-ac-to-dc-power-supply) | $4.62 |

estimated cost of the main parts: $87.36

estimated cost with the screws and small parts: $109.98

links for the parts are in [bom.csv](bom.csv).

the prices are from online listings in december 2026, changed from rupees at 1 USD = 92.87 INR, so they are not exact. some items can be out of stock also. delivery, 3d printing, the bed, the pen, usb chargers and one M3 x 12 screw are not in the total.

check the pulleys and idlers before buying. they have to be gt2 with 2 mm pitch, 20 teeth, 5 mm bore and for 6 mm belt, other ones will not fit.

### Small Parts

| component | quantity | purpose |
|-----------|:--------:|---------|
| 1k resistor | 1 | protects the esp32 from the 5V signal |
| 2k resistor | 1 | protects the esp32 from the 5V signal |
| jumper caps | 11 | 9 for microstepping and 2 for the A motor |
| steel rod 4 mm, about 34 mm long | 2 | guide rods for the pen slider |
| plywood or mdf 400 x 540 x 8 mm | 1 | bed |
| USB cable and 5V charger | 2 each | power for the uno and esp32 |
| jumper wires | as required | connections |
| dc jack to screw terminal adapter | 1 | connects the 12V supply to the shield |
| pen, less than 11 mm thick | 1 | writing |

### Screws and Nuts

| size | quantity | size | quantity |
|------|:--------:|------|:--------:|
| M3 x 8 | 44 | M3 nut | 36 |
| M3 x 12 | 1 | M4 nut | 16 |
| M3 x 16 | 36 | M5 nut | 3 |
| M4 x 10 | 4 | M3 T-nut | 12 |
| M4 x 20 | 16 | M4 T-nut | 4 |
| M5 x 10 | 3 | M5 T-nut | 3 |
| M5 x 25 | 3 | M3 heat insert | 7 |

its 188 pieces in total. buy a few extra of each.

## Circuit Diagram

these are all the connections. they match the pins in the code so if you change a wire then change the code also.

### Main Connections

![wiring diagram](images/24-wiring.png)

the cnc shield sits on top of the uno. drivers go in the X, Y and A sockets, Z stays empty.

### Motors to CNC Shield

| motor | shield socket | step pin | direction pin |
|-------|---------------|:--------:|:-------------:|
| X motor (carriage) | X | D2 | D5 |
| left Y motor | Y | D3 | D6 |
| right Y motor | A | D12 | D13 |

in the diagram the motor wires go green, black, red, blue from top to bottom. the colours can be different on your motor so check the coil pairs first.

### Jumper Caps on the Shield

| place | caps |
|-------|------|
| M0, M1 and M2 under the X, Y and A drivers | 9 caps, this gives 1/16 microstepping |
| D12 and D13 | 2 caps, this connects the A socket |
| EN/GND | no cap, the code controls the enable pin D8 |

### Servo to CNC Shield

| servo | CNC shield |
|-------|------------|
| Signal (orange) | Z+ signal pin (D11) |
| VCC (red) | 5V |
| GND (brown) | GND |

### ESP32 to CNC Shield

| ESP32 | CNC shield |
|-------|------------|
| TX2 (GPIO 17) | RX (D0) |
| RX2 (GPIO 16) | TX (D1) through the 1k resistor |
| RX2 (GPIO 16) | GND through the 2k resistor |
| GND | GND |

dont skip the two resistors. the uno gives a 5V signal and the esp32 can only take 3.3V so it can get damaged.

### Power

| part | power |
|------|-------|
| motors | 12V supply to the + and - terminal on the shield |
| arduino uno | its own USB cable |
| esp32 | its own USB cable |

all the grounds are connected together. check the + and - of the 12V supply before switching it on, and never plug or unplug a motor while the power is on, it can kill the driver.

## How to Build This

step 1 get all the parts from the bom.

step 2 print only one `Y-motor-mount` first and check it with the real motor. if it fits then print the rest. the number at the end of each stl name is how many to print.

step 3 cut the bed from 8 mm plywood or mdf, 400 x 540 mm. the hole positions are in the cad file.

step 4 fix the two 400 mm rails, the Y motor mounts, the Y idler mounts and the feet on the bed. the two rails have to be parallel otherwise the bridge will get stuck.

step 5 make the bridge with the 2020 extrusion, the 300 mm rail, the X motor mount and the X idler mount. then fix it on the side rail blocks with the two bridge risers.

step 6 put the carriage on the bridge rail, then the servo, the two guide rods and the pen slider. the slider should go up and down freely.

step 7 put the pulleys, idlers and belts and hold the belt ends with the belt clamps. push the bridge by hand, it should move smoothly.

step 8 fix the uno with the shield and the esp32 in their trays.

step 9 upload the code to both boards before connecting them to each other. how to do that is in the code section.

step 10 set the current limit on the A4988 drivers. start low and increase it only if the motor misses steps.

step 11 do the wiring from the diagram and check it once more before giving power.

step 12 move the bot a little with the website buttons. if a motor goes the wrong way then change its `INVERT` setting in the uno code. both Y motors must move the bridge in the same direction. if they are fighting each other then switch off the power immediately.

step 13 set the pen up and pen down angles from the website and try a small drawing first.

## How to Use

1. switch on the bot and connect the phone to the wifi `WritingBot`, password is `writingbot`
2. open `http://192.168.4.1` in the browser
3. the phone may say this wifi has no internet, just stay connected
4. move the pen to the front left corner of the paper with the buttons and press Set corner
5. choose the type, width and speed
6. add an image and it starts drawing by itself
7. press Stop any time, it stops and lifts the pen

![the website](images/21-website.jpg)

## Website

the website is plain html, i didnt want any design on it. its saved inside the esp32 so it works without internet.

these are the options on it

- step for moving the pen, 1, 10 or 50 mm
- back, front, left and right buttons
- pen up and pen down with their angles
- set corner and motors off
- type, either writing or line drawing, or photo
- width from 10 to 190 mm
- speed from 5 to 80 mm per second
- dark level, 0 means automatic
- draw again and stop

writing or line drawing makes every stroke into one pen line. photo makes shading with a lot of lines so its slow, a full page dark photo took around 1 hour in the simulation.

![what the pen traced in the simulator](images/22-tracing.jpg)

## Code

there are two programs, one for each board

| file | board | work |
|------|-------|------|
| `Code/writing_bot_uno/writing_bot_uno.ino` | Arduino UNO | motors, servo and commands |
| `Code/writing_bot_esp32/writing_bot_esp32.ino` | ESP32 | wifi, website server and sending the drawing |
| `Code/writing_bot_esp32/page.h` | ESP32 | the website |

### Uploading

step 1 open Arduino IDE and install the `Servo` library and the esp32 board package. WiFi, WebServer and LittleFS come with the esp32 package.

step 2 open `writing_bot_uno.ino`, select Arduino Uno and the port and upload it.

step 3 open `writing_bot_esp32.ino`, select the ESP32 board and port and upload it. `page.h` has to stay in the same folder.

remove the wires from RX and TX on the shield whenever you upload to the uno, otherwise the upload can fail.

### Settings

the settings which you may have to change are at the top of the uno code

```cpp
const bool INVERT_X       = false;
const bool INVERT_Y_LEFT  = false;
const bool INVERT_Y_RIGHT = true;

const float STEPS_PER_MM = 80.0;
const float DRAW_SPEED   = 35.0;
const float TRAVEL_SPEED = 80.0;

int penDownAngle = 60;
int penUpAngle   = 90;
```

80 steps per mm is 200 steps x 16 microsteps divided by 20 teeth x 2 mm belt. the pen angles are only a guess for now, they have to be set with the real servo.

### Pin Configuration

```cpp
const byte PIN_STEP_X = 2, PIN_STEP_Y = 3, PIN_DIR_X = 5, PIN_DIR_Y = 6;
const byte PIN_ENABLE = 8, PIN_SERVO = 11, PIN_STEP_A = 12, PIN_DIR_A = 13;
```

changing only these numbers is not enough for the motor pins, the code also uses them directly through PORTD and PORTB.

### Commands

the uno takes these commands at 115200 baud

| command | work |
|---------|------|
| `G0 X Y` | move without drawing |
| `G1 X Y F` | draw a line, F is speed in mm per minute |
| `G92` | set the current position as the corner |
| `M3 S` | pen down, S is the servo angle |
| `M5 S` | pen up, S is the servo angle |
| `M17` | motors on |
| `M18` | motors off |
| `M400` | wait till all moves are finished |
| `J X Y` | move by hand |
| `?` | show the position |
| `!` | stop |

## CAD Models

the cad is made in fusion with a proper timeline and named parameters. motors, rails, extrusion, pulleys, idlers, servo, boards and screws are real step models from grabcad so the holes match. some of them were cut or changed to the length i needed, like the bridge rail and the screws. the belts, guide rods and printed parts were made for this project.

- `CAD/Writing-Bot-v2.f3d` the fusion file with the timeline
- `CAD/Writing-Bot-v2.step` the full assembly for other cad software
- `CAD/STL/` all the printable parts

| part | print |
|------|:-----:|
| Bed-foot | 4 |
| Bridge-riser | 2 |
| Y-motor-mount | 2 |
| Y-idler-mount | 2 |
| Y-belt-clamp | 2 |
| X-motor-mount | 1 |
| X-idler-mount | 1 |
| X-carriage | 1 |
| X-belt-clamp | 1 |
| Pen-slider | 1 |
| Electronics-tray | 1 |
| ESP32-tray | 1 |

![the printed parts and the bed](images/11-parts-to-print.png)
![esp32 in its tray](images/23-esp32-tray.png)

## Working Principle

the bridge goes front and back on the two side rails and the carriage goes left and right on the bridge. the servo lifts the pen between two strokes. with these three movements it can write anything on the page.

it looks something like this

```text
              PHONE OR LAPTOP
        (image is changed to pen lines)
                    |
                   WIFI
                    |
                  ESP32
         (website and saved drawing)
                    |
             one line at a time
                    |
               ARDUINO UNO
                    |
               CNC SHIELD
                    |
     +---------+---------+---------+
     |         |         |         |
  X MOTOR   LEFT Y    RIGHT Y    SERVO
     |         |         |         |
 CARRIAGE      +--BRIDGE-+        PEN
```

the browser changes the image into lines and sends them to the esp32. the esp32 saves the full drawing bcz the uno has very little memory. then it gives one line, waits for the uno to say ok and gives the next one.

the uno keeps the next few moves in a queue. if the next line goes almost in the same direction it keeps the speed, and it slows down before a sharp corner.

## Known Issues

1. the machine is not built yet so the speed, pen angles and motor directions can change on the real one
2. no limit switches, so the corner has to be set by hand after every restart or after motors off
3. the move buttons dont know where the rail ends so use small steps near the ends
4. thick letters come as a single line in the middle, they are not filled
5. photos are slow
6. if the uno restarts in the middle of a drawing it gets cancelled, bcz it doesnt know where the pen is
7. RX and TX wires have to be removed while uploading to the uno
8. the shield sits just above the metal usb socket of the uno so put some tape there
9. the esp32 sits upside down in its tray and the pin names are hidden, so connect its wires first
10. esp32 wires have to stay below 40 mm height bcz the carriage passes near it

## Final Result

it started with simple blocks just to check the movement. now the full cad is there with real parts, and the code, website and wiring diagram are also done.

next i have to buy the parts and print one motor mount to see if it really fits. then i will build the full machine and update this.

how it was made is in [JOURNAL.md](JOURNAL.md).
