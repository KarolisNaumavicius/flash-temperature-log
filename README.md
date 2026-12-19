# Flash temperature log

C

Stores temperatures so they survive a reboot, even if the power is lost in the middle of a write. When the memory is full, the newest record replaces the oldest one.

    $ make
    $ ./build/app chip.bin add 21 22 -5
    $ ./build/app chip.bin show
    #1  21 C
    #2  22 C
    #3  -5 C

The file `chip.bin` plays the role of the flash chip.

## One record
| Bytes | What |
|---|---|
| 4 | Number of the record |
| 2 | Temperature |
| 2 | Checksum (CRC-16) |

After a reboot the code reads all the slots and takes the highest number with a correct checksum. If the last write was cut, its checksum is wrong and the record before it is used.

Empty flash is all `0xFF`. A chip full of zeros is also seen as empty, which a simple sum would get wrong.

## On a real chip
Real flash can only be erased in whole pages. To use this on a board, spread the slots over at least two pages and erase a page before writing to it again. That part is not here.

## Tests
    make test

## About
Built with AI help. I'm using it to learn and extend it.

Licence: [MIT](LICENSE)
