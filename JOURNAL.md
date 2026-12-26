---
title: 'writing bot'
author: 'dhairyadevsingh1'
description: 'a pen plotter that writes and draws on a4 paper from an image added on the phone'
created_at: '2026-12-26'
---

# December 11: the idea

so the idea is a bot which writes on a4 paper with a normal pen. i give it an image and it draws it thats all

there is a bridge which goes front and back on two rails and a small carriage on the bridge which goes left and right. then a servo lifts the pen when it has to move without drawing. only 3 movements and that is enough to write anything

first it was only simple blocks to see where the pen comes and where the paper comes. the picture is my rough sketch of it. the two long ones are the side rails, the box in the middle is the main head with the pen and the dotted line is the a4 sheet. one thing was clear from this, the bridge has to go over the full paper and not only the middle otherwise the top and bottom lines will never get written

![rough sketch of the idea](images/01-idea.jpg)

**Total time spent: 3 hours**

# December 12: bracket for the motor

next was the bracket which holds the stepper motor. the hole in the middle is 22.5 mm and the shaft is only 5 mm so it looks way too big. but the nema 17 has a round raised part on the front which is 22 mm, if that touches the plate the motor will not sit flat. so 22.5 leaves 0.25 mm gap all around

the 4 small holes are 31 mm apart from center to center

i also wanted slots in it to tighten the belt but then the slots were moving the motor towards me and not along the belt, so that does nothing. removed that idea. the tightening has to come from the pulley side now, this bracket will only hold the motor

![motor bracket](images/02-bracket.jpg)

**Total time spent: 1 hour**

# December 12: will the last letter fit

a4 is 210 mm wide so i thought 210 mm movement is enough. its not. if the paper is kept even a little bit wrong then the last letter of every line gets cut

so i want 10 mm extra on both sides and that makes it 230. a 280 mm rail with a 50 mm carriage gives exactly 230 but then there is no place for the stops, they need 10 mm on each end also and it comes back to 210

so i made the rail 15 mm longer on each side. now its 310 mm total and the pen gets 240 mm, so 5 mm is spare on both sides. this is only on paper for now bcz i dont have the real rail to measure

![small cad from the top, carriage at the left end](images/03-width.png)

**Total time spent: 2.5 hours**

# December 14: pen not reaching the top of the page

this one confused me at first. the side rails are 400 mm and a4 is only 297 mm long so there should be a lot of space, but the pen was still not reaching the top 6.5 mm of the paper

then i saw the problem, the pen is not in the center of the bridge. its 28 mm in front of it. so when the bridge goes fully back the pen is still 28 mm ahead. i was only counting how much the bridge moves

a longer rail is not needed for this. both rails just go back by the same 28 mm and its fixed. there was a lot of extra movement at the bottom of the page anyway so nothing is lost there

![small cad, the pen sits in front of the bridge](images/04-top-of-page.png)

**Total time spent: 3 hours**

# December 14: starting the real cad in fusion

now the proper cad. its made directly in fusion 360 with the mcp server on, and i wanted a proper timeline and not just bodies dumped in one file. so there are groups with names like bed, motor mounts and pen slider, and 46 parameters also have names

the parameters are really useful. if pen_x or bridge_y is changed then the whole machine moves and its easy to see if something is hitting

the bed is 400 x 540 x 8 mm. bed and motor mounts came first bcz everything else gets fixed on them. the picture is a small cad of only that part, rails and motors come later

![small cad of the bed and motor mounts](images/05-first-cad.png)

**Total time spent: 2.5 hours**

# December 15: how the pen goes up and down

the pen cant stay on the paper all the time otherwise every letter gets joined with a line. so there is a small sg90 servo on the carriage

the block in the front is the pen slider. pen goes in the big hole and a screw from the front holds it. the slider moves on two guide rods and the servo arm pushes it up by 5 mm

im not fully sure about this part. the 5 mm is only calculated and i have not tried it on a real servo, so it can change when i build it. also have to see that the pen comes down properly every time and does not press too hard on the paper

![small cad of the pen slider on its two rods](images/06-pen-slider.png)

**Total time spent: 3 hours**

# December 17: no dummy parts, only real ones

i didnt want dummy motors and rails in the cad. if the motor is just a box then the holes will not match later and the print is a waste. so all the bought parts had to be real step files from grabcad

i logged in and the parts were searched one by one. the motor is 17HS4401 and there are so many nema 17 models on grabcad, a lot of them have a different length so that has to match also

after the motor it was the rail with block, 2020 aluminium beam, gt2 pulley, gt2 idler, sg90 servo and the cnc shield. all of them had a good step file so nothing was made as a dummy

![searching the motor on grabcad](images/07-grabcad.jpg)

**Total time spent: 2 hours**

# December 17: the rail was only 100 mm

found a proper mgn12h rail model, then opened it and the rail was only 100 mm long. the block was fine so i kept the block from this file and the 400 mm rail came from another one

the bridge needs 300 mm. so its the same 400 mm rail cut shorter in fusion, which means the real one also has to be cut or i just buy a 300 mm

downloading was a bit confusing also. every file opens a save window on my mac and it was easy to miss it, so the same download got clicked again and i had to save them one by one. all 8 files came in the end

![mgn12h rail model](images/08-rail.jpg)

**Total time spent: 1.5 hours**

# December 17: putting the real parts in

real parts are in the cad now and it finally looks like a machine. rails, blocks, beam, 3 motors, pulleys, idlers, servo and the cnc shield

some things did not match. the rail holes start 10 mm from the end and in my model it was 12.5 mm so the bed holes had to move. the servo mount went a little bit down also bcz the real servo has its holes in a different place. this is why i didnt want dummy parts

then there was a collision check with the bridge in the center, in all 4 corners and with the pen up. nothing is hitting. only the belts and guide rods are not from grabcad, those were drawn separately

![all the real parts fitted](images/09-real-parts.png)

**Total time spent: 3.5 hours**

# December 17: removing colours and fixing wrong cuts

the parts had different colours and i didnt like it so i got all of them removed. its plain steel now and looks more clean

there was one bug also. when a cut was made for the rail it went through other parts too, so there was a small groove in the front edge of the bed which should not be there. those cuts were deleted and made again with only the correct body selected

the servo wires were hitting the carriage so it got a small slot for them. its a small thing but without that slot the servo would not go in properly and i would find out only after printing it

![carriage after the fixes](images/10-carriage.png)

**Total time spent: 2.5 hours**

# December 18: folder and stl files

made a folder on the desktop with cad and code inside. the cad folder has the f3d, the step and all the stl files to print

there are 11 different parts and 18 pieces in total bcz some are needed more than once, like 4 feet and 2 motor mounts. the number at the end of the file name is how many to print so i dont have to remember it

the bed is not in the stl. 400 x 540 mm is too big for a printer so that will be cut from plywood or mdf

i will print only one motor mount first and check it with a real motor. no point printing everything and then finding out its wrong

![parts to print and the bed, from the back](images/11-parts-to-print.png)

**Total time spent: 3.5 hours**

# December 19: arduino uno under the shield

added the uno in the cad, it goes below the cnc shield. it fits but one standoff of the tray was touching a solder pin on the bottom of the uno so the standoffs were made thinner. on the real one that pin can lift the board or short something so its better to fix it now

only 2 of the 4 holes can take a m3 screw. the other two are too close to the connectors and the screw head will not go there. the board still sits on all 4 standoffs so i think its fine

also the shield comes just above the metal usb socket so i have to put some tape there

![uno and shield at the back](images/12-uno.png)

**Total time spent: 2 hours**

# December 19: so many screws

the screw list is long. its 184 pieces with screws, nuts, t nuts and heat inserts

the models are from one grabcad set and it has only one length for every size, so they were made shorter or longer to match the sizes which shops actually sell. m3 is the most, 44 of the 8 mm ones and 34 of the 16 mm ones

some parts had to change after this. the bridge riser got deeper pockets so the screws hold the rail blocks better, and the x idler mount got thicker bcz the idler was loose. so if someone printed the old files then these two and the tray have to be printed again

![the fastener set](images/13-screws.jpg)

**Total time spent: 2 hours**

# December 19: checking the screws again

in one picture the rail holes were looking empty so i had a doubt if the screws are even there. so the position of every screw was checked again and also if any of them got added two times

they are there. in this picture they are sitting inside the rail holes

the collision check was also done again with every screw and nut counted separately and with the bridge in the corners. nothing is hitting

fusion still shows a warning on two old cuts, the belt slots and the uno holes. the shape is correct when the file is opened again so im leaving it for now

![screws inside the rail](images/14-rail-screws.png)

**Total time spent: 1 hour**

# December 22: starting the arduino code

cad is mostly done so now the code. the uno runs the 3 motors and the servo

all the settings which might change are at the top, like which motor is reversed, the speed and the pen angles. steps per mm is 80, that is 200 steps x 16 microsteps divided by 20 teeth x 2 mm belt

the right y motor is inverted bcz it faces the other side. if both turn the same way they will fight and the bridge will twist

pen up is 90 and pen down is 60 but thats just a guess, i have to set it with the real servo. drawing speed is 35 mm per second and moving without the pen is 80

![settings at the top of the uno code](images/15-uno-settings.jpg)

**Total time spent: 3 hours**

# December 22: moving the motors together

if x and y dont move at the same time then a diagonal line looks like stairs. so there is a timer on the uno which runs 20000 times every second and decides if a motor should take a step or not. both motors finish the line together so it comes out straight

left and right y get their step at the same time also so the bridge stays straight

it uses PORTD and PORTB directly bcz digitalWrite is slow for this. in the simulator on the laptop the circle was off by only 0.016 mm. i dont think a real belt will be that perfect but the code side is fine

![timer code for the motors](images/16-motor-timer.jpg)

**Total time spent: 2.5 hours**

# December 22: not stopping at every corner

if the bot stops after every small line then a circle takes forever and the ink makes dots. so the code keeps the next few moves in a queue and looks ahead

if the next line goes almost in the same direction it keeps the speed. if there is a sharp corner it slows down before it

this is the hardest part of the uno code. the motors are already running while it is calculating the next speeds, so if its late then it has to calculate again. in the simulator it was interrupted in the middle of the calculation many times to see if it breaks and it was fine

![planner code](images/17-planner.jpg)

**Total time spent: 2 hours**

# December 23: commands and the stop button

the uno takes simple g code. G0 is move, G1 is draw, M3 is pen down and M5 is pen up. J is for moving it by hand from the website

the corner has to be set before drawing otherwise it says set the origin first. it also refuses any point outside the a4, so a wrong file cant take it off the paper

stop is not instant. it slows down quickly and then lifts the pen so it still knows its position. in the simulator the stop got stuck once in an empty loop so a small delay was added there. then it was stopped 200 times and all of them passed

![command code](images/18-commands.jpg)

**Total time spent: 3 hours**

# December 23: esp32 makes the wifi

the uno has no wifi so i need one more board, a normal esp32. it makes its own network called WritingBot so there is no router needed. the phone connects to it and then the page opens on 192.168.4.1

the code for this is short. it starts the wifi in setup and then there are a few links like upload, start, stop and status. the page is saved inside the esp32 so it works without internet. the phone may complain that this wifi has no internet but it just has to stay connected

it compiles and takes 61 percent of the space. not running on a real board yet

![wifi and server code](images/19-esp32-wifi.jpg)

**Total time spent: 2 hours**

# December 23: sending the drawing line by line

a drawing can have thousands of lines and the uno has very little memory so it cant take the full file. so the esp32 saves the file and gives one line at a time. uno does it and says ok then the next line goes

if the uno gives an error or stops answering for 60 seconds then the drawing is cancelled and the website shows why. if the uno restarts in the middle then also it cancels, bcz after a restart it doesnt know where the pen is

this was tried on the laptop with a fake uno, with things like full storage and a dead uno. the correct message came every time

![sending one line at a time](images/20-feed-job.jpg)

**Total time spent: 2.5 hours**

# December 25: the website, no design

i didnt want any design or stylish stuff on the website so its plain html. it only has to work

the pen is moved to the front left corner of the paper with the buttons and then set corner is pressed. after that i add an image and it starts drawing by itself. there is a preview also so i can see what it will draw before the ink goes on the paper

width, speed and pen angles can be changed from the page. it has two types, one for writing or line drawing and one for photo. photo makes shading with a lot of lines so its slow, a full page dark one took around 1 hour in the simulation

![the plain website](images/21-website.jpg)

**Total time spent: 4 hours**

# December 26: small dots were missing

when the image was changed into lines the small dots were missing, like the one on the letter i. the code makes every stroke 1 pixel thin and a small dot was getting deleted fully in that step

there were tiny gaps in the circles also so the pen was lifting again and again for no reason. the figure 8 was drawn in 10 strokes

then the thinning was fixed and it follows the line in both directions now, so the 8 comes in only 1 stroke. after that 28 different shapes were tried and all of them pass. thick letters still come as a single line in the middle but for writing thats ok

![what the pen traced in the simulator](images/22-tracing.jpg)

**Total time spent: 1.5 hours**

# December 26: adding the esp32 in the cad

the esp32 was not in the cad so now it has its own small tray. there was a 58 mm gap between the uno and the right motor so it went there

the model is the 30 pin devkit v1 from grabcad. it had 520 bodies in it so the tiny printed text was removed otherwise fusion gets slow

the board clips in without screws bcz its holes are too tight for m3. it sits upside down with the pins on top so the names are hidden, so i have to connect the wires first and then put it in. the carriage passes near it at 42 mm height so the wires have to stay below 40 mm

![esp32 in its tray](images/23-esp32-tray.png)

**Total time spent: 1 hour**

# December 26: wiring diagram

last thing was the wiring. its made in cirkit designer without any login

x motor goes to the x socket, left y to the y socket and right y to the a socket with two jumpers for d12 and d13. servo signal goes on z+ bcz that is pin 11

there are two resistors between the uno and esp32, 1k and 2k. the uno gives 5v and the esp32 can only take 3.3v so without them it can get damaged. the 12v is only for the motors so the uno needs its own usb cable

all 34 wires were checked with the pins in the code. next i have to buy the parts and print one motor mount to see if it really fits

![wiring diagram](images/24-wiring.png)

**Total time spent: 2.5 hours**
