# MouseHID — Custom STM32 USB-C Mouse

A fully custom USB HID mouse built completely from scratch. Custom 2-layer 
PCB designed in KiCad, manufactured at JLCPCB, and hand soldered. Firmware 
written in C using STM32 HAL. Every single part of this was designed, 
built, and debugged by me.

![KiCad Layout](KiCAD%20PCB.png)
![Physical Board](Physical%20Board.jpg)

## Overview

I wanted to build a mouse from the ground up, not use a dev board, not 
follow a tutorial, just design the whole thing myself and see if it works. 
That means schematic capture, PCB layout, ordering parts, soldering, and 
writing firmware from scratch. One of the most challenging and fun projects 
I have worked on.

The hardest part honestly was the firmware. Coming from hardware, writing 
a USB HID descriptor and SPI driver from scratch was a real jump. The 
schematic design was also a challenge since you never really know if 
everything is right until the board shows up at your door. That feeling of 
uncertainty before the PCB arrives is something else.

## Hardware

| Component | Part |
|---|---|
| MCU | STM32F072R8T6 |
| Optical Sensor | PMW3389 |
| Regulator | TLV75719 LDO (3.3V + 1.9V) |
| Connector | USB-C Receptacle |
| Buttons | D2F-01F Microswitches |
| Scroll Wheel | EC11B Rotary Encoder |

## PCB Design

Designed a 2-layer board in KiCad. One of the trickier parts was the USB 
D+/D- differential pair routing which needs controlled impedance to meet 
USB spec. On a 2-layer board with limited stackup control this took some 
careful planning. The board also integrates two separate LDO voltage rails, 
3.3V for the MCU and 1.9V for the optical sensor, along with decoupling 
caps throughout. Test points were added across all key signals to make 
debugging easier once the board arrived.

Manufactured at JLCPCB. Most SMD components were hand soldered after 
delivery.

## Firmware

The firmware was written in C using STM32 HAL in STM32CubeIDE. Getting 
the USB HID stack working was one of the bigger challenges. I wrote a 
custom HID report descriptor to define the mouse report format, set up the 
USB peripheral for full speed operation, and got it polling at 1000Hz.

For the optical sensor, I implemented a 2MHz SPI driver to communicate 
with the PMW3389, reading 16-bit motion delta registers to get X and Y 
cursor movement. Button inputs and the scroll wheel encoder are handled 
via GPIO interrupts.

## Features

- 2-layer KiCad PCB with controlled impedance USB D+/D- routing
- Custom USB HID report descriptor running at 1000Hz polling
- 2MHz SPI driver for PMW3389 optical sensor
- GPIO interrupt handling for 3 microswitches and EC11B rotary encoder
- Dual LDO power regulation, 3.3V and 1.9V rails
- Test points on all key signals for debugging

## Repo Structure
```
Core/          Application code, main firmware logic, interrupt handlers
Drivers/       STM32 HAL drivers
USB_DEVICE/    USB HID middleware, descriptors, and endpoint config
Middlewares/   ST middleware stack
```

## Building and Flashing

1. Open project in STM32CubeIDE
2. Build with Ctrl+B
3. Flash via ST-Link debugger

## Author

Safiullah Nasim
[LinkedIn](https://www.linkedin.com/in/safiullah-nasim-4a40a32a9/) | 
[Portfolio](https://safnasim.ca)
