# Neko the Stub Operating System

eh

i just deleted some shit we cool

## Prologue

prologue

## So... what does it actually do?

It loads an operating system.

the shit it does

## Getting Started



### Prerequisites

- heartrate >0

### Building


building

### Running

running

### Debugging

debugging

### Cleanup

cleanup

### So... what's tools?

Some host-side C programs so I don't have to do it by hand:

- IDTBuilder.c: for when you can't be fucked to write 256 IDT handlers by hand
- MemMapReader.c: deprecated memory map reader when SBL was simpler
- SBLReader.c: the pristine Arc-C hardware map reader which works all the time except when it didn't
  and made me wanna shit myself violently at Five Points.

Compiled with gcc. The normal one. Please. Use the normal one.

### Usage Example

uhhhhhh

lol

check youtube maybe

## Roadmap

- [ ] Writing a kernel
- [ ] long mode
- [ ] working on a webserver (more terrifying than talking to women)
- [ ] testing the most recent version on hardware
- [ ] ATA PIO


what is there to say about it? It's a bad bootloader

## References

- [OSDev Wiki](https://wiki.osdev.org) from which half this code was pilfered from.
- [The IA-32 Intel Architecture Software Developer's Manual](https://www.cs.cmu.edu/~410/doc/intel-sys.pdf)
- [15-410 Project 4](https://www.cs.cmu.edu/~410-s07/p4/p4-boot.pdf) which this has massively diverged from
- Wikipedia
- Ralf Brown's Interrupt List

## Repository layout

Who do you think I am? Claude?

## License

This project is licensed under the [MIT License](LICENSE) but frankly why would you want to use this shit?

## Acknowledgements

this is bad and ahh and shid and crap and dookie.