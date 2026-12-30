# SmartCube Tab5 - Bluetooth Rubik's cube on the M5Stack Tab5

![SmartCube Tab5](docs/cover.png)

🇮🇹 [Leggi in italiano](README.it.md)

**SmartCube Tab5** connects a Bluetooth smart cube to an M5Stack **Tab5** and follows every move:
guided scrambles, automatic timing, step-by-step lessons and OLL / PLL practice. No phone, no PC.

by **IU1OLR** - YouTube [@iu1olr](https://youtube.com/@iu1olr)

> ### ⚠️ BETA - testers wanted
> The Bluetooth link works on a real **GAN 356 i Carry**. **Rubik's Connected / GoCube and the other GAN
> cubes are still to be tested.** Please send reports (working or not!) to **iu1oscarlimaradio@gmail.com** or open an
> [issue](https://github.com/PaoloIU1OLR/Smart-Cube-Tab5/issues), with your cube model and a photo of the screen.

![Home](docs/home.png)

*Screenshots come from the simulator.*

## Cubes

| Cube | Status |
|---|---|
| GAN 356 i Carry | **tested, works** |
| Rubik's Connected, GoCube | supported, to be tested |
| Other GAN "Gen2": i Carry S, 356 i3, 12 ui, Mini ui, Monster Go 3Ai | supported, to be tested |
| GAN Gen3 / Gen4: i Carry 2, 12 ui Maglev, 14 ui | not yet |
| No smart cube | scrambles, manual timer and lessons on a virtual cube |

## Features

- **Guided connection** for each type of cube, with on-screen steps and hints if it is not found
- **Scramble followed move by move**: random state, from the cube as it is now; if you make a mistake it tells you how to go back
- **Automatic timer**: 15 s inspection, starts at your first move, stops when solved
- **Statistics**: best, average of 5 and 12, moves per second, cross / F2L / OLL / PLL times; full log in `/smartcube_tempi.csv` on the SD card
- **Lessons on your own cube**: move letters, layer by layer (white cross and corners on top, then flip), CFOP. The app reads the cube and gives the next step. Roux: the stages explained, and the finished ones ticked
- **Trainer** for all 57 OLL and 21 PLL cases, with recognition and execution times
- Cartoon-style 3D cube with a white arrow showing which way to turn (two heads: half turn), landscape and portrait with automatic rotation, Italian / English
- Optional Tab5 Keyboard
- Works on its own or as an **OLR OS** app: a little house at the top left takes you back to the OLR OS

| | |
|---|---|
| ![Choose the cube](docs/connect_choose.png) | ![Check the cube](docs/connect_check.png) |
| ![Scramble](docs/timer_scramble.png) | ![Solve finished](docs/timer_done.png) |
| ![Lessons](docs/lessons.png) | ![Layer method](docs/layers.png) |
| ![Flip the cube](docs/flip.png) | ![Last corners](docs/last_corners.png) |
| ![CFOP](docs/cfop_oll.png) | ![Cases](docs/cases.png) |
| ![My times](docs/stats.png) | <img src="docs/portrait.png" width="260" alt="Portrait"> |

## Install

Easiest way: the [IU1OLR web flasher](https://paoloiu1olr.github.io/iu1olr-firmware/).

| File in [`bin/`](bin) | Use |
|---|---|
| `SmartCubeTab5_v0.5.bin` | app only - install with **M5Launcher** from the SD card |
| `SmartCubeTab5_v0.5_merged.bin` | full image - write at address **0x0** (web flasher / esptool / M5Burner) |

## First start

1. Close the cube's app on your phone, or turn the phone's Bluetooth off: the cube talks to one device at a time.
2. Choose your cube and wake it up by turning a face.
3. Hold it with **white on top and green in front** and check that the drawing matches. If it does not, solve the cube once and touch **Reset**.

**"Bluetooth does not answer"?** It is not the cube: the Tab5's radio is a separate chip (ESP32-C6) with its
own firmware, and some versions do not get along with this app. The screen shows the version numbers: please
send a photo. The app never updates or modifies the C6.

## Keyboard

Arrows + ENTER: buttons. ESC: menu. SPACE: timer, or next move on the virtual cube.
Without a cube connected, `u r f d l b` turn the faces, capitals turn them counter-clockwise.

## Changes

- **v0.5** - new cube drawing in the style of the startup image, with smooth edges; white arrow that moves with the face to turn.
- **v0.4.1** - layer method: white on top for the cross and the white corners, then white at the bottom, and white on top again to
  twist the last four corners, with a clear "flip the cube" message. OLR OS house button on every screen. More reliable SD card reading.
- **v0.2** - works as an OLR OS app
- **v0.1** - first version

## Build

Sources in [`src/SmartCubeTab5`](src/SmartCubeTab5). Arduino IDE, board **M5Tab5** (M5Stack core 3.3.x), PSRAM
**Enabled**, partition **Huge APP (3MB No OTA/1MB SPIFFS)**, USB Mode **Hardware CDC and JTAG**.
Libraries: M5Unified, M5GFX and, for the keyboard, M5Unit-KEYBOARD.

## Credits and notes

- GAN protocol from [gan-web-bluetooth](https://github.com/afedotov/gan-web-bluetooth) by Andy Fedotov; GoCube protocol from
  [gocube-protocol](https://github.com/oddpetersson/gocube-protocol) by oddpetersson. Details in [THIRD_PARTY.md](THIRD_PARTY.md).
- Unofficial project, not affiliated with Rubik's, GoCube, GAN or M5Stack.

## License

Non-commercial use only: [PolyForm Noncommercial License 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0/)
with additional conditions - see [LICENSE](LICENSE).

If you like the project, a donation is welcome: [paypal.me/PaoloRendano](https://paypal.me/PaoloRendano)

73 de IU1OLR
