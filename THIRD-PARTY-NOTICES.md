# Kickshin Skateboarding third-party notices

The [game license](LICENSE) covers original game materials. Third-party components retain their own terms. The firmware uses Arduino AVR library code under the GNU Lesser General Public License version 2.1. See the complete [LGPL 2.1](licenses/LGPL-2.1.txt), [GPL 2.0](licenses/GPL-2.0.txt) and [Arduino file notices](licenses/Arduino-AVR-notices.txt). Individual files have additional notices in the library source archive.

* Arduino AVR Boards 1.8.8 supplies the ATmega32U4 core and Leonardo variant. The library source archive includes the EEPROM and SPI libraries. Arduboy2 also accesses SPI hardware directly.
* Arduboy2 6.0.0 supplies hardware initialization, display, buttons, audio and boot logo. [Arduboy2 copyright and license texts](licenses/Arduboy2.txt).
* AVR-Libc 2.0.0 provides startup and runtime support. [Terms](licenses/AVR-Libc.txt) and [file notices](licenses/AVR-Libc-file-notices.txt).
* AVR GCC 7.3.0 supplies runtime routines. See [GPL 3.0](licenses/GPL-3.0.txt) and the [GCC Runtime Library Exception](licenses/GCC-Runtime-Exception.txt) for applicable files.

Keep Kickshin-source.zip, Kickshin-library-sources.zip and Kickshin-notices.zip available with Kickshin.hex. Recipients can modify the combined work for their own use and reverse engineer it to debug those changes. See [rebuild and relink instructions](REBUILD.md).

The standalone browser version uses the game's shared code compiled to WebAssembly using Zig 0.13.0 and the browser's native canvas and audio APIs. The build tools are not included in the downloads. No external music, fonts or emulator are required for play.
