
# Bike Speedometer

A DIY bicycle speedometer and odometer built in one week using spare parts, $0 budget. The device measures and displays real-time speed and total distance traveled on a handlebar-mounted LCD. I used it for fun on my commute to/from school.

https://github.com/user-attachments/assets/9f33ce52-cf62-464b-aeda-6d9e4e679419

## How It Works

A Hall-effect sensor mounted near the rear wheel detects a magnet attached to a spoke. The Arduino measures the time between successive pulses to calculate speed and counts total wheel rotations to calculate distance traveled, using the wheel's circumference.

## Hardware

- **Microcontroller:** Arduino
- **Sensor:** Hall-effect sensor and spoke-mounted magnet
- **Display:** 16×2 character LCD
- **Sensor Housing:** Custom 3D-printed mount
- **Enclosure:** Laser-cut, handlebar-mounted case
- **Wiring:** Repurposed USB cable carrying sensor power and signal

<p align="center">
  <img src="media/bike-speedo-internals.png" width="48%" alt="Internal wiring">
  <img src="media/bike-speedo-sensor-and-magnet.png" width="48%" alt="Hall-effect sensor and spoke-mounted magnet">
</p>
