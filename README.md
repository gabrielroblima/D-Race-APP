# Joystick UDP Client for ESP32 Car Control

## Tools / Dependencies

Make sure the following are installed on your PC before building:

-SDL2 (for joystick handling)    
-gcc or another C compiler   
-POSIX socket libraries (standard on Linux)    
-Wireshark (optional, for debugging UDP packets)

On Ubuntu/Debian you can install SDL2 with:
~~~{bash}
sudo apt-get install libsdl2-dev
~~~

## Description

This program captures data from a game controller (joystick) connected to a PC (via USB or Bluetooth) using SDL2, and sends it over UDP to an ESP32 board. It is part of a larger project where an ESP32 and STM32 are used to remotely control a car via WiFi. Debugging and packet inspection during development were performed using Wireshark.

## Main Features

-SDL2 joystick interface: initializes joystick, reads button states and analog axes ( `SDL_JoystickGetButton` , `SDL_JoystickGetAxis` ).   
-UDP client: creates a socket, sends `dataFrame` packets containing joystick state, and receives `telemetryFrame` from the ESP32.     
-Real-time data exchange: sends control values (joysticks, triggers, buttons) and receives feedback (accelerometer data) from the ESP32.    
-WiFi-based communication: joystick data is forwarded via UDP to the ESP32, which relays commands to the STM32 controlling the car.

## Important Functions

- `SDL_Init` / `SDL_JoystickOpen`: initialize and access the controller.
- `SDL_JoystickGetButton` / `SDL_JoystickGetAxis`: read button presses and analog stick values.
- `sendto`: send joystick data frames via UDP.
- `recvfrom`: receive telemetry frames from the ESP32.
- `snprint`: format joystick data for debugging output.

## Usage

1. Connect joystick via USB or Bluetooth.

2. Compile the code with SDL2 and networking libraries:
~~~{bash}
gcc main.c -o controller -lSDL2
~~~

3. Run the client (default server IP 192.168.4.1, port 3333):
~~~{bash}
./controller
~~~

## Improvements

-Implement **error handling** for dropped or corrupted UDP packets.   
-Add **smoothing/normalization** to joystick axis values.    
-Support **multiple controllers** or flexible mapping for different gamepads.     
-Integrate **encryption** or checksums for secure and reliable data transfer.     
-Replace busy `SDL_PollEvent` with event-driven handling for better performance.
