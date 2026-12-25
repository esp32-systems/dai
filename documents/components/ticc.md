# TICC

`source/components/ticc`

The TMS5501 : five timers, the interrupts, the keyboard's rows and columns, and the serial port, of which there is only "nothing received, ready to send".

## Usage

`TICCTick()` once a line (64us), which is what its timers count. `TICCSetIN7()` is the blanking signal, and `TICCInterrupt()` the external interrupt. `TICCRead()` and `TICCWrite()` are its 16 addresses, and `TICCAcknowledge()` gives the `rst` for the interrupt being taken. It calls `CPUSetINT()`.

`development/hardware.md` has its registers.
