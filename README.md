# Mains Switch

Switches a lamp or another small 230 V load on and off over LoRa radio, from your home receiver's web page or by a button. A ready-made relay module in its own closed enclosure does the switching. The printed unit beside it only sends 5 V to that relay. You can print and build the unit yourself, but **an electrician has to do the mains side.**

| Closed | Battery pack tipped out |
|---|---|
| ![The closed unit: a red button, a green light and the words 5 V ONLY at the coil lead](docs/images/closed.png) | ![The battery pack tipped out of the case](docs/images/pack_out.png) |

The printed unit is 83 × 87 × 24 mm, plus 1.4 mm where the battery pack latches on. Its two cables are not drawn here.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!CAUTION]
> **This is an uncertified proof of concept that controls 230 V.** Nobody has tested it for electrical safety.
>
> - **No mains wire ever goes into the printed case.** Mains stays in bought, rated, closed enclosures.
> - **A licensed electrician does all the mains work,** and checks the whole installation before it is used. Interns, students and anyone else without that licence don't work on the mains side, not even to have a look.
> - **"Off" does not mean safe to touch.** Relay contacts can stick. Switch off the breaker before anyone changes a bulb or touches the load.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.
>
> **This product works with mains power or safety. Have a qualified person check it before use, and don't rely on it as your only protection.**

## What it may switch

At most **2 A (460 W)**, for example a lamp, a sign, or a small table fan. The relay is rated for 6 A continuously, but only for a short surge of 10 A, and LED lamps and motors take a big surge when they start. So our own cautious limits are 50 W of LED lamps together, and one small fan. We have not tested them.

**Never use it for:**

- heaters, irons, geysers, cookers or anything else that gets hot
- medical equipment, or anything a person's health depends on
- anything that can hurt somebody or do damage when it **starts** unattended: tools, pumps, gates, compressors
- anything that does harm when it **stops**: fridges, aquarium heaters, alarms, routers you rely on
- sockets where somebody could plug in one of these

## What it does

- **Takes orders from the [LoRa Receiver](https://github.com/boodskap/lora-receiver)'s web page,** without Wi-Fi or internet at the switch. The receiver can pass its state on to [Boodskap](https://boodskap.io), an IoT platform.
- **Asks for orders once a minute.** An order therefore takes up to about a minute. The button works at once.
- **Starts switched off,** after every restart, every power cut and every pulled charger. It stays off until somebody gives a new order.
- **Refuses old orders.** If you ordered "on" while the power was out, the load does not come on by surprise when the power returns.
- **Switches off by itself** after four hours, or after the time you set, and also when the home receiver has not answered for 15 minutes.
- **Reports a power cut,** because a battery keeps the radio going.
- **Watches the 5 V side** and warns when the coil lead or the transistor fails.
- **Works with a LoRaWAN gateway** instead of the home receiver, but then orders take longer.

## How it fits together

![Cutaway of the control unit on a wall, below the relay's enclosure and the breaker box, with the 5 V coil lead between them](docs/images/cutaway.png)

![Exploded view of the control unit with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model. Small details on the bought boards are simplified, and the two bought boxes are only outlines. Wires, the antenna, the spring contacts and the screws are not drawn.

### Why the load goes off when something fails

| What happens | What the design does |
|---|---|
| Power cut, or the charger is pulled | The relay's coil only gets 5 V from the charger, never from the battery. It lets go |
| The chip restarts or is being programmed | A resistor holds the transistor off |
| The program hangs | The program that drives the coil also feeds a watchdog. If it stops, the chip restarts after two minutes, with the load off |
| The receiver or the radio fails | Off after 15 minutes |
| Everybody forgets it | Off after the longest run, `max_run_min` |
| Somebody presses the button while an order is on its way | The button wins |
| The coil lead breaks, or the transistor fails | `sensor_fault` warns on the receiver's page. If the transistor stays on, only the charger or the breaker can switch off |
| The XIAO's D0 pin was not cut (see [Wiring](#wiring)), so the check of the coil can't work | It refuses to switch on, and `sensor_fault` warns. While off, it tries the transistor every 10 seconds and before each switching on, for a ten-thousandth of a second. By our reckoning that is too short for the relay to move |
| **The relay's contacts stick** | **Nothing. The unit can't see the mains side.** It would report "off" while the load is on. That is what the breaker is for |

## Parts and cost

About **₹5,800** before delivery and without the electrician, if you have a spare phone charger and cable. Prices were on Indian shops' pages in December 2026, and those marked "est." are our estimates. The home receiver is separate and costs about ₹3,100. One receiver serves all your sensors.

### The control unit, about ₹2,410

| Part | About ₹ |
|---|---|
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, at most 50.5 mm long over everything ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| TP4056 charger board, USB-C, with protection: B+, B−, OUT+ and OUT− pads ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which stops charging when the cell is too hot or cold. Nobody has made or tested that one yet | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| Push button PBS-110, normally open, 7 mm thread ([FlyRobo](https://www.flyrobo.in/pbs-110-push-button-switch-press-through-green)) | 29 |
| Transistor BC337 ([DNA Tech](https://www.dnatechindia.com/bc-337-npn-transistor.html)) | 5 |
| Diode 1N4007, and a resettable fuse with 200 mA hold current | 15 (est.) |
| Resistors: three of 1 kΩ, one each of 10, 47 and 100 kΩ. A green 3 mm LED | 20 (est.) |
| Piece of perforated board, 19 × 28 mm. Not needed with the [circuit board](#circuit-board) | 20 (est.) |
| M2.5 × 8 mm screws: 3 pan head for the pack, 4 countersunk for the lid | 30 (est.) |
| Wall screws with plugs: two 4 mm pan head, two 3.5 mm countersunk | 20 (est.) |
| About 70 g of PETG filament | 85 (est.) |
| Two-core round cable with an outer sheath, 2 × 0.5 mm², 300/500 V, up to 2 m, about 6 mm thick | 60 (est.) |
| Wire, heat-shrink tube, foam and mounting tape, small cable ties, epoxy | 100 (est.) |
| USB phone charger with a BIS mark, 5 V and at least 1 A, and a USB-C cable with a straight plug | have one, or 250 (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

### The mains side, about ₹3,400, chosen and fitted by the electrician

| Part | About ₹ |
|---|---|
| Relay module **Phoenix Contact PLC-RSC- 5DC/21**, article [1119897](https://www.phoenixcontact.com/en-us/products/relay-module-plc-rsc-5dc21-1119897), with a 5 V DC coil | 1,800 (est., sold for about US$18 abroad) |
| Closed polycarbonate enclosure with a DIN rail and a lid that needs a tool. **The relay is listed as 80 mm high and 94 mm deep, so an ordinary shallow breaker box is not deep enough** | 800 (est.) |
| Two-pole breaker, 6 A, C curve, for example Schneider A9F07206 | 355 |
| Small breaker box with its own door | 200 |
| Cable glands, one of them only for the coil lead, terminals, ferrules, and mains cable of the right size | 250 (est.) |

The circuit must already be behind a **30 mA earth-leakage switch** (RCCB). If it isn't, add one first.

**Why this relay?** The coil is on the side that people touch, and 230 V is on the other. According to its listings, this module has reinforced insulation between the two, tested at 4,000 V. For the cheap blue relay boards we could not find such a statement, so **do not replace it with one of them.** A different module has to have a 5 V DC coil under 100 mA and state "safe isolation" or "reinforced insulation". Check the current data sheet before you buy.

## Printing

> [!TIP]
> Measure the spring contacts, the boards, the cell and both cables before you print. If yours differ, change `contact_l`, `contact_w`, `cable_d` and `lead_d` in [`case.part.txt`](hardware/source/case.part.txt), and `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt). The pack is made for a cell of 50 × 34 × 10 mm and leaves about 2 mm above it, because these cells vary and swell a little with age. Do not press in a larger one.

PETG or ASA, 4 walls, 0.2 mm layers. Nothing needs supports, and the files already lie the right way up. The lid prints with its face down. PLA is not a good choice, because the charger gets warm and the pack's latch bends often.

| File in [`hardware/stl`](hardware/stl) | Copies |
|---|---|
| `case.stl`, `lid.stl` | 1 each |
| `pack_shell.stl`, `pack_cover.stl` | 1 each |

[`mains_switch_plate.3mf`](hardware/mains_switch_plate.3mf) holds all four together, set to PETG, and [`mains_switch.step`](hardware/mains_switch.step) is for changing them in a CAD program. The pack is the same as in our other indoor sensors. **Do not print anything for the mains side.**

A pull of 20 N at the lid of a unit on its four wall screws reached 7 times the strength needed in a simulation (PETG at 40 °C, a brief pull). The latch and the pack are the shared ones and were simulated there, at 2 to 3 times. These are estimates and not tests of a printed part. **Print one pack first and try its latch.**

## Wiring

![Wiring diagram with every part named](docs/images/wiring.png)

Also as a [PDF to print](docs/wiring_diagram.pdf).

### First, before the two boards are joined: cut the D0 pin

> [!IMPORTANT]
> This is for hand wiring only. **With our [circuit board](#circuit-board), do not cut it.**
>
> The radio board has a 10 kΩ resistor from D0 to 3V3 and a small button from D0 to GND. If the XIAO's D0 pin reaches it, the unit can't check its coil lead, and it reports a fault and will not switch on.
>
> 1. With the XIAO's USB socket at the top, D0 is the first pin on the left. **Cut that one pin flush with its black strip,** so that it can't enter the radio board. If the pin strip isn't soldered yet, pull that pin out of it instead.
> 2. Solder the wire for D0 to the XIAO itself, and the battery lead to the BAT pads. Then join the boards.
> 3. **Check with a meter, with no battery, no USB and nothing else on the D0 wire yet:** between D0 and 3V3 there must not be about 10 kΩ. If there is, the pin still touches the radio board.

### Our side, 5 V

| From | To |
|---|---|
| Battery pack +, − | XIAO BAT+, BAT− pads |
| Phone charger's cable | XIAO's own USB-C socket |
| XIAO 5V | 200 mA resettable fuse, and from there to the coil lead's A1 wire |
| 1 kΩ | Between the XIAO's 5V and GND. It drains an idle charger, so that a power cut is noticed quickly |
| Coil lead's A2 wire | BC337 collector |
| BC337 emitter | GND |
| D6 | 1 kΩ, and from there to the BC337's base |
| 10 kΩ | Between base and GND. **It keeps the relay off while the chip starts. Never leave it out** |
| 1N4007 | Between the A1 and A2 wires, stripe on the A1 (+) side |
| Coil lead's A2 wire | 47 kΩ to the wire on the XIAO's D0, whose pin is cut, and 100 kΩ from D0 to GND |
| D6 | Another 1 kΩ, then the LED's long leg. Its short leg goes to GND |
| Button | D7 and GND |

The radio board uses D1 to D5 and D8 to D10, so leave those free. The BAT pads are under the XIAO, and the radio board covers them. The usual BC337 has its legs in the order collector, base, emitter, seen with the flat side toward you and the legs down. Check your maker's sheet.

### The mains side, for the electrician

| From | To |
|---|---|
| Supply L and N, behind a 30 mA RCCB | Two-pole breaker, 6 A |
| Breaker L out | Relay terminal 11 |
| Relay terminal 14 | Load L. Terminal 12 stays free |
| Breaker N out | Load N |
| Earth | Straight to the load, never switched |
| Coil lead | A1 (+) and A2 (−) |

- **Keep the coil lead apart from every mains wire,** with its own gland and its outer sheath on right up to its terminals. A loose mains wire must not be able to reach it. Clamp both.
- Fix the closed enclosure to the wall by itself. Our unit goes beside it, not on it or in it.
- After a short circuit at the load, have the relay checked or replaced. Its contacts may have welded.
- Local rules come first. Ask for the insulation, earth and RCCB tests that they require.

## Circuit board

The pictures of the board are [at the top of this page](#mains-switch).

The board replaces the wiring of our side above, and the hand wiring stays the other way to build it. **It carries 5 V and less, and no mains wire ever goes near it.** The relay stays in its own enclosure. The radio boards are the same bought ones, and the program does not change.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/mains_switch_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

Everything is in [`hardware/pcb`](hardware/pcb): the KiCad 9 project, the [schematic](hardware/pcb/fabrication/mains_switch_schematic.pdf), the [files for the board maker](hardware/pcb/fabrication/mains_switch_gerbers.zip), the [parts list](hardware/pcb/fabrication/mains_switch_parts_list.csv) and an [assembly drawing](hardware/pcb/fabrication/mains_switch_assembly_drawing.pdf). Order it with 2 layers, 1.6 mm thick, with a lead-free finish. The shop numbers in the parts list are empty, because we could not check them.

What differs from the hand wiring:

- **Do not cut the D0 pin here.** The board itself leaves D0 open at the radio board. Never plug the radio board straight onto an XIAO whose D0 pin is not cut.
- The transistor is a BC817-40 and the diode an M7, the small versions for boards.
- A further transistor (AO3401A) keeps a battery that is plugged in the wrong way round away from the XIAO. Still check the plug with a meter first.

| Plug | For |
|---|---|
| J1 `BATTERY`, JST PH, 2 pins | The wires from the case's contacts, + and − as marked |
| J2 `COIL`, JST XH, 3 pins, the middle one free | The coil lead, `A1` and `A2` |
| J3 `LID`, JST XH, 4 pins | `L+` and `L-` to the light, the two `B` to the button |

The three plugs have different sizes, so that they can't be swapped. The resistor for the light and the 1 kΩ from 5V to GND are on the board.

1. Solder the small parts first, or have the board maker do it, and then the three sockets. C1 and C2 have to be on before the radio board covers them.
2. Solder a short stiff wire to each BAT pad under the XIAO, straight down. Put the XIAO on, its USB socket at the side marked USB, with these wires through the two inner holes. Check that they touch nothing else, solder them and the 14 pins, and cut them to 2 mm or less.
3. Solder two rows of seven pins for the radio board. Plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
4. Check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined. About 1 kΩ between 5V and GND is right: that is resistor R7.
5. Give it power from USB first, without the battery and the coil lead, and load the program. Then unplug USB, check the battery's plus and minus with a meter, and plug it in.
6. Lay the board on the three posts in the case and hold it with three **M2 × 5 mm** screws. Longer ones come through the back.

Then go on with step 5 of [Putting it together](#putting-it-together). In step 6 only the antenna is left to place. **Do the whole table test.**

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Fit the antenna before you power the radio, and keep the coil lead disconnected while you program:** a computer's USB port also gives the 5 V that let the relay switch.

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/mains_switch`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, **so anybody nearby could switch your load.** On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

## Putting it together

![Inside of the unit: the driver board on the left, the radio in the middle and the USB plug on the right, with the battery pack below](docs/images/inside.png)

Finish all soldering before the battery goes in.

1. Cut the XIAO's D0 pin, join the boards and check them with a meter, [as described above](#first-before-the-two-boards-are-joined-cut-the-d0-pin). Build the driver board: transistor, fuse, diode and resistors.
2. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening.
3. Wire the pack: cell red to B+, black to B−, OUT+ and OUT− to the flat half of the contacts. If you change the cell's plug, do one wire at a time, keep the bare ends apart, and do not solder onto the cell itself.
4. **Check with a meter that plus meets plus, and that the magnets attract, before you glue the pack's contacts.** Let this half find its place on the other one, and then glue it. Screw on the pack's cover with its rib toward the inside, behind the latch, and charge the pack through its own USB-C socket until its light shows that it is full.
5. Fit the button and the light into the lid. A drop of glue holds the light.
6. Stick the driver board and the radio down with foam tape, the radio's USB socket toward the slot in the side wall. The driver board lies across the post in the left half, and **has to leave the wall screw beside it free**. Keep the antenna flat along the outer wall, away from the battery.
7. Plug the charger's cable into the XIAO and lay it into the side slot. Lay the coil lead into the top slot and put a tight cable tie round it just inside the wall, so that it cannot be pulled out.
8. Do the table test below. Then screw the lid on. Its two tongues close the slots above the cables.
9. Put the pack's two tabs into the slots, and press the other end down until it clicks.

**Four screws hold it on the wall:** two 4 mm pan head ones behind the pack, and two 3.5 mm countersunk ones at the ends of the electronics bay. All four can be reached with the pack out and the lid off. Use all of them: with the two behind the pack alone, a pull at the lid can crack the floor. Keep the unit indoors, dry, and within reach.

### Table test, with no mains anywhere

Connect the relay module's A1 and A2 on the table. **Nothing is connected to 11, 12 and 14 except a meter that beeps.**

1. Plug in the charger and wait a minute. The green light and the relay's own light stay off, the relay does not click, and the meter is silent between 11 and 14. The receiver shows no fault. If it does, check the D0 pin and the coil lead first.
2. Press the button. Both lights come on, and the meter beeps. Press again: all off.
3. Switch on, and pull the charger. The relay lets go at once. Plug it in again: it must **stay off**.
4. Switch on, and take the XIAO's reset: off, and it stays off.
5. Unplug the coil lead while it is off. After a few seconds the receiver shows a warning, and the button does nothing until you have pulled and replaced the charger. **Do not skip this one: it is the only proof that the warning works.**

Only when all five are right, hand it to the electrician. After the installation, the electrician repeats steps 2 and 3 with the real load.

## Settings on the receiver

The switch has its own card on the [LoRa Receiver](https://github.com/boodskap/lora-receiver)'s web page.

| Name | First value | Meaning |
|---|---|---|
| `switch_on` | 0 | 1 switches on, 0 switches off. It always shows what is true, so it goes back to 0 by itself |
| `max_run_min` | 240 | Switches off after this many minutes. 1 to 1440 |
| `period_s` | 60 | Time between its reports, and so the longest wait for an order |

It reports `switched_on`, `sensor_fault`, `mains_on` (whether the charger has power) and its battery.

**The page says the setting was refused?** The switch has no power, has a fault, or was waiting for old orders to end after a power cut or a press of the button. Wait two minutes and order again.

**Anybody who can open the receiver's page can switch the load.** Keep its password to yourself.

## Using a LoRaWAN gateway

> [!NOTE]
> The switch only hears the gateway just after it has sent something, and free networks allow little sending. So an order takes **minutes, up to about 20 on a weak link**, and the 15 minute limit without an answer does not work here. Set a short `max_run_min`. This part has not been tried with a real gateway.

1. Over USB, with the coil lead disconnected, type `show` in the Arduino IDE's Serial Monitor (line ending "New Line") to see the DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4 (IN865 in India). Then type the following and close the Serial Monitor:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. Send `{"switch_on": 1}` or `{"switch_on": 0}` as a downlink on port 1. `{"link": "receiver"}` goes back to the home receiver.

After a power cut, the first order that was already waiting is refused here too.

## Battery

The charger does the work, and the battery only waits. Without the charger the load is always off, and the battery only keeps the reports going: by our calculation for **about four months** (some 12 mAh a day from about 1500 usable mAh). That is not measured.

The XIAO recharges the pack with about 100 mA. Charging the pack through its own USB-C socket, on any phone charger, is faster. To take it out, press the button at the pack's end toward the pack, and lift that end. To put it back, tabs in first, then press the other end down until it clicks. Keep the pack in place in use: without it, the unit can misread its battery and report seldom.

> [!WARNING]
> - Charge the pack where you can see it, on a hard surface, at room temperature, and never beside a gas cylinder. Its charger board gets warm, so keep the slots open.
> - The pack stays on a charger all the time. Look at it every few months. If it bulges or its cover no longer sits flat, stop using it.
> - Do not use a swollen, dented or unprotected cell.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## More cautions

- **Look before you order.** From the web page you can't see who is at the load. Tell the people in the house that it can switch by itself.
- **The phone charger is part of the safety.** It is what separates the unit you touch from the mains. Use one with a BIS mark, not the cheapest one.
- **Reports can get lost.** `switched_on` is what the unit tells the relay, not proof of what the lamp does.
- **Uploading a new program** has to finish within two minutes, because of the watchdog. Pressing reset twice avoids that.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the mains switch and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 260 x 235 x 75 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

It is meant as a starting point that a company can take further. **It must not be sold or installed for others as it is.**

- **Test first:** everything electrical, in a proper laboratory: insulation between coil and mains with this wiring, heating at full load, thousands of switchings with real LED lamps and motors, contact welding, power dips, and radio interference.
- **See the contacts:** an isolated sensor on the switched side, so that stuck contacts are noticed, and a second relay in series that can still switch off.
- **Switch faster:** let the radio listen all the time, so that an order takes a second. There is enough power for it while the charger is in.
- **One circuit board:** our board carries bought radio boards. A product would have its own certified radio module on it.
- **One closed unit:** a certified power supply, the relay and the radio in one flame-retardant housing, with distances and materials that the standards ask for.
- **Look into:** IS/IEC 60669-2-1 (electronic control devices for household switches) and IS/IEC 60669-2-2 (remote-control switches), WPC equipment type approval for the radio, BIS registration for the cell (IS 16046 Part 2) and the charger, UN 38.3 for shipping the cells, and the rules for electronic waste. Rules change, so ask for the current list.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/mains_switch`](firmware/mains_switch) | The program. `switch_logic.h` decides when the load may be on, and `coil_check.h` finds a broken lead. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model in `source`, and the circuit board in `pcb` |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
