### Maxitoc Universal Remote — TV Setup Code `6021` (LG Standard NEC)

- **Protocol:** Standard 32-bit NEC (LSB first)
- **Address:** `0x04` (Raw 16-bit address word: `0xFB04`)

|  Row | Button Label         | NEC Command (Hex) | Raw 16-Bit Data | `rc_vcode_t` | Notes                           |
| ---: | :------------------- | :---------------: | :-------------: | :----------- | :------------------------------ |
|    1 | `INPUT`              |      `0x0B`       |    `0xF40B`     |              |                                 |
|    2 | `LEFT-ARROW`         |      `0x1A`       |    `0xE51A`     |              |                                 |
|    2 | `EJECT`              |      `0x4C`       |    `0xB34C`     |              | Shares code `0x4C` with `(-)`   |
|    2 | `CIRCLE`             |        `—`        |       `—`       |              | Inactive on code `6021`         |
|    2 | `SQUARE`             |      `0xB1`       |    `0x4EB1`     |              | LG Stop                         |
|    3 | `DOUBLE-LEFT-ARROW`  |      `0x8F`       |    `0x708F`     |              | LG Rewind                       |
|    3 | `RIGHT-ARROW`        |      `0xB0`       |    `0x4FB0`     |              | LG Play                         |
|    3 | `DOUBLE-BAR`         |      `0xBA`       |    `0x45BA`     |              | LG Pause                        |
|    3 | `DOUBLE-RIGHT-ARROW` |      `0x8E`       |    `0x718E`     |              | LG Fast-Forward                 |
|    4 | `YELLOW/A`           |      `0x63`       |    `0x9C63`     |              |                                 |
|    4 | `BLUE/B`             |      `0x61`       |    `0x9E61`     |              |                                 |
|    4 | `RED/C`              |      `0x72`       |    `0x8D72`     |              |                                 |
|    4 | `GREEN/D`            |      `0x71`       |    `0x8E71`     |              |                                 |
|    5 | `MENU`               |      `0x43`       |    `0xBC43`     |              |                                 |
|    5 | `APP`                |        `—`        |       `—`       |              | Inactive on code `6021`         |
|    6 | `UP`                 |      `0x40`       |    `0xBF40`     |              |                                 |
|    7 | `LEFT`               |      `0x07`       |    `0xF807`     |              |                                 |
|    7 | `OK`                 |      `0x44`       |    `0xBB44`     |              |                                 |
|    7 | `RIGHT`              |      `0x06`       |    `0xF906`     |              |                                 |
|    8 | `DOWN`               |      `0x41`       |    `0xBE41`     |              |                                 |
|    9 | `HAMBURGER`          |      `0xAA`       |    `0x55AA`     |              |                                 |
|    9 | `EXIT`               |      `0x28`       |    `0xD728`     |              |                                 |
|   10 | `VOL+`               |      `0x02`       |    `0xFD02`     |              |                                 |
|   10 | `HOME`               |      `0x7C`       |    `0x837C`     |              |                                 |
|   10 | `CH+`                |      `0x00`       |    `0xFF00`     |              |                                 |
|   11 | `VOL-`               |      `0x03`       |    `0xFC03`     |              |                                 |
|   11 | `MUTE`               |      `0x09`       |    `0xF609`     |              |                                 |
|   11 | `CH-`                |      `0x01`       |    `0xFE01`     |              |                                 |
|   12 | `1`                  |      `0x11`       |    `0xEE11`     |              |                                 |
|   12 | `2`                  |      `0x12`       |    `0xED12`     |              |                                 |
|   12 | `3`                  |      `0x13`       |    `0xEC13`     |              |                                 |
|   13 | `4`                  |      `0x14`       |    `0xEB14`     |              |                                 |
|   13 | `5`                  |      `0x15`       |    `0xEA15`     |              |                                 |
|   13 | `6`                  |      `0x16`       |    `0xE916`     |              |                                 |
|   14 | `7`                  |      `0x17`       |    `0xE817`     |              |                                 |
|   14 | `8`                  |      `0x18`       |    `0xE718`     |              |                                 |
|   14 | `9`                  |      `0x19`       |    `0xE619`     |              |                                 |
|   15 | `ENTER`              |      `0xFF`       |    `0x00FF`     |              |                                 |
|   15 | `0`                  |      `0x10`       |    `0xEF10`     |              |                                 |
|   15 | `(-)`                |      `0x4C`       |    `0xB34C`     |              | Shares code `0x4C` with `EJECT` |

