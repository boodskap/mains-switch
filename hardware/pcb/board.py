"""Mains switch board for the 5 V control unit. x and y are the case's own (as in case.part.txt).
It has only the low-voltage side. The relay and all mains wires stay in their own bought enclosure."""
from boardkit import Board, run
b = Board("mains_switch", "Mains switch board, 5 V side only", version="0.2",
          outline=[(-32.0, 44.2), (-25.2, 44.2), (-25.2, 41.7, .5), (32.4, 41.7), (32.4, 48.6), (9.6, 48.6),
                   (9.6, 60.5), (12.0, 60.5), (12.0, 82.2), (-13.0, 82.2), (-13.0, 78.2), (-32.0, 78.2)],
          radius=0.6, holes=[(29.6, 43.9, 2.2), (-21.0, 43.9, 2.2), (-20.2, 59.6, 2.2)],
          texts=[("5 V ONLY, NO MAINS", 19.0, 45.2, {"size": 1.0})],
          notes=["Pins as in mains_switch.ino: D0 coil sense, D6 coil and light (HIGH = on), D7 button.",
                 "The relay is a bought module in its own rated enclosure. Its coil gets 5 V from the USB charger only, never from the battery."])
# The XIAO's USB socket looks to the right-hand wall, where the charger's cable comes in
b.core(xiao=(-1.0, 54.0), wio=(-1.0, 72.6), rot=-90, d0="SENSE", d6="COIL_ON", d7="BUTTON")
b.battery(plug=(-29.2, 48.0), fet=(-21.6, 50.2), res=(-21.6, 54.0))
b.radio_caps(c10u=(-4.0, 72.6), c100n=(2.0, 72.6))
B = "Relay coil, 5 V from the charger"
b.add("F1", "Device:Polyfuse", "Fuse:Fuse_1206_3216Metric", "200mA hold", {1: "+5V", 2: "COIL_PWR"}, (-15.6, 76.0), 0, "1206L020", "Resettable fuse, 200 mA hold, 1206", B)
# Drains an idle charger, so that a power cut is noticed quickly
b.res("R7", "1k", {1: "+5V", 2: "GND"}, (-14.0, 50.4), 90, block=B)
b.jst("J2", "XH", 3, "COIL", {1: "COIL_PWR", 2: None, 3: "COIL_LOW"}, (-28.9, 74.6), 0, {1: "A1", 3: "A2"}, B)
b.add("D1", "Diode:1N4007", "Diode_SMD:D_SMA", "M7", {1: "COIL_PWR", 2: "COIL_LOW"}, (-15.4, 72.4), 0, "M7 (1N4007)", "Diode 1 A, SMA, takes the relay coil's kick", B)
b.add("Q2", "Transistor_BJT:BC817", "Package_TO_SOT_SMD:SOT-23", "BC817-40", {1: "BASE", 2: "GND", 3: "COIL_LOW"}, (-14.8, 68.6), 0, "BC817-40", "NPN transistor 500 mA, SOT-23, pins 1 B, 2 E, 3 C", B)
b.res("R2", "1k", {1: "COIL_ON", 2: "BASE"}, (-15.6, 65.4), 0, block=B)
b.res("R3", "10k", {1: "BASE", 2: "GND"}, (-15.6, 62.8), 0, block=B)
B = "Coil check"
b.res("R4", "47k", {1: "COIL_LOW", 2: "SENSE"}, (-28.4, 58.3), 0, block=B, ref_at=(3.2, 0))
b.res("R5", "100k", {1: "SENSE", 2: "GND"}, (-28.4, 55.7), 0, block=B, ref_at=(3.2, 0))
B = "Button and light in the lid"
b.jst("J3", "XH", 4, "LID", {1: "LED+", 2: "GND", 3: "BUTTON", 4: "GND"}, (-29.0, 66.4), 0, {1: "L+", 2: "L-", 3: "B", 4: "B"}, B)
b.res("R6", "1k", {1: "COIL_ON", 2: "LED+"}, (-28.4, 53.1), 0, block=B, ref_at=(3.2, 0))
run(b)
