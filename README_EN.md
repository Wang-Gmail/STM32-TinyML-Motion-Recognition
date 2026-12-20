# STM32 TinyML Motion Recognition

[中文主页](README.md) · [Keil project](firmware/MDK-ARM/STM32G431RBT6_Project.uvprojx) · [Demo](media/inference.mp4)

The STM32G431RBT6 classifies four movements on the board using a six-axis MPU6050 and NanoEdge AI. The LCD alternates between waveforms and classification. Local Flash stores sensor snapshots. Optional OneNET telemetry uses an ESP8266 on USART3.

![Board demonstration](media/demo.gif)

## Offline build and checks

Open the Keil project with ARM Compiler 5.06 update 7 and STM32G4xx_DFP 2.1.0. Keep the bundled HAL, CMSIS, model headers and MDK-ARM/libneai.a in place. The last 2 KiB of Flash are reserved for snapshots. The private checkout defaults to offline operation.

Run `python tools/verify.py` from the repository root to check file references, model dimensions, data hashes and numeric shapes. The archive was compiled and linked with the ARM command-line tools. Hardware behavior, inference accuracy and cloud delivery were not retested.

## Signals

Each whitespace-delimited line contains 128 consecutive readings of Ax, Ay, Az, Gx, Gy and Gz. Class IDs 1–4 map to wave, static, rotate and clap. The [manifest](data/manifest.csv) covers 2,162 labelled windows and 131 unlabelled windows. The two original folders describe collection batches. No independent test split is implied.

See [hardware notes](docs/hardware.md), [archive notes](docs/archive.md) and the [development timeline](history/stages.csv). Historical reports include earlier design choices. Confirm redistribution terms before publishing model libraries, third-party code or footage.
