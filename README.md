# Sum-Counter 


<img width="1920" height="616" alt="Render" src="https://github.com/user-attachments/assets/e3edb770-9bf9-4e39-8c90-79d8418562e2" />

--- 
--- 


**Sum-Counter** is a not a typical desk clock and alarm. It is made to keep a track of how many sums i do in a day of each subject. It has a MENU and contain the typical modes like Clock, Timer, Stopwatch etc.
Runs on a custom made board based on RP2040. It has a RTC, which allows it to keep track of time without loss. 
Has a USB-C port for programming and active power. 

List Of Device Features- 
1) Timer
2) StopWatch
3) Desk Clock
4) Sum Counter

All time keeping, is done by a RTC which minimises any time drifts to around 2ppm or roughly 1-2 minute every year and will work till the year 2100. 

Works on a custom RP2040 board, and 8MB of flash memory.

--- 


## PCB & Schematic

I made my own PCB for the project- 

<img width="463" height="278" alt="Screenshot 2026-12-02 153807" src="https://github.com/user-attachments/assets/62bc5901-21be-42f2-947a-b5e43e2fefb6" /> 

<img width="439" height="176" alt="Screenshot 2026-12-01 130644" src="https://github.com/user-attachments/assets/f1e8bbc9-e4ce-4665-8e07-63642bd9ad56" /> 

The oscillator Circuit- 

<img width="492" height="241" alt="Screenshot 2026-11-29 195138" src="https://github.com/user-attachments/assets/46767095-719c-4489-b8b4-014ef6f6e406" /> 


<img width="529" height="365" alt="Screenshot 2026-11-29 194251" src="https://github.com/user-attachments/assets/7d9c862f-fbdd-41e8-aaca-2a305ad82e3c" />

--- 

## CAD

Everything is enclosed in a custom made 3D printed case. Can be printed with either PETG or PLA. Features a magnetic lid for the case. Also features a pen stand for the desk:- 


<img width="421" height="243" alt="Screenshot 2026-12-04 100037" src="https://github.com/user-attachments/assets/e15a0336-d268-4e1d-8317-68e23cf613a4" /> 

---


## Wiring

Adhere to the given schematics. 

---

## Firmware and Uploading

Compile the given files using any program (I m using arduino ide with rp2040 extension). 
Then on the PCB, press the tactile switch down, and plug in the usb cable in the computer.

Upload the compiled file (.uf2) into the device that showed up as a memory stick.
Then replug the USB into a power source. 


## BOM 

## Bill of Materials

Unit prices in USD. Conversion used: **1 USD = 93 INR**.

| # | Item | Description | Qty | Unit Price (USD) | Total (USD) | Link |
|---:|---|---|---:|---:|---:|---|
| 1 | 2.0in 240x320 TFT Display | -- | 1 | 8.5914 | 8.59 | [Robu](https://robu.in/product/goldenmorning-st7789v-7p-240x320-spi-2-0-inch-tft-display-module/) |
| 2 | RP2040 MCU | -- | 1 | 0.6882 | 0.69 | [Robu](https://robu.in/product/raspberry-pi-rp2040/) |
| 3 | 3.3V LDO DPAK-3 | -- | 1 | 0.9247 | 0.92 | [Robu](https://robu.in/product/lf33cdt-tr-stmicroelectronics-ic-v-reg-ldo-3-3v-smd-dpak-3/) |
| 4 | 8Mbit SPI NOR Flash SOIC-8 | -- | 1 | 1.4409 | 1.44 | [Robu](https://robu.in/product/w25q80dvsnig-tr-winbond-elec-8mbit-spi-104mhz-soic-8-nor-flash-rohs/) |
| 5 | 12MHz SMD Crystal | -- | 1 | 0.1613 | 0.16 | [Robu](https://robu.in/product/cm4012m00008001-huaxindianzi/) |
| 6 | BC557 PNP TO-92 | –large QTY due to MOQ | 3 | 0.0497 | 0.15 | [Robu](https://robu.in/product/bc557-tarange420-800-jcet-50v-625mw-4202ma5v-100ma-pnp-to-92-3-bipolar-bjt-rohs/) |
| 7 | 0.1uF 0603 Cap | –large QTY due to MOQ | 22 | 0.0051 | 0.11 | [Robu](https://robu.in/product/0-1uf-capacitor-smdc-0603/) |
| 8 | 1uF 0603 Cap | –large QTY due to MOQ | 10 | 0.0131 | 0.13 | [Robu](https://robu.in/product/0603b105k250nt-fh-25v-1uf-x7r%c2%b110-0603-multilayer-ceramic-capacitors-mlcc-smd-smt-rohs/) |
| 9 | 10uF 0805 Cap | –large QTY due to MOQ | 4 | 0.0494 | 0.20 | [Robu](https://robu.in/product/0805x106k250nt-fh-25v-10uf-x5r%c2%b110-0805-multilayer-ceramic-capacitors-mlcc-smd-smt-rohs/) |
| 10 | 9pF 0402 Cap | –large QTY due to MOQ | 9 | 0.0120 | 0.11 | [Robu](https://robu.in/product/gjm1555c1h9r0cb01d-murata-electronics-50v-9pf-c0g-0402-multilayer-ceramic-capacitors-mlcc-smd-smt-rohs/) |
| 11 | 5.1K 0.1% 0603 Res | –large QTY due to MOQ | 5 | 0.0233 | 0.12 | [Robu](https://robu.in/product/rt0603brd075k1l-yageo-res-thin-film-0603-5-1k-ohm-0-1-0-1w1-10w-%c2%b125ppm-c-pad-smd-t-r/) |
| 12 | 27Ω 0603 Res | –large QTY due to MOQ | 4 | 0.0330 | 0.13 | [Robu](https://robu.in/product/crcw060327r0fkeahp-vishay-smd-chip-resistor-27-ohm-%c2%b1-1-333-3-mw-0603-1608-metric-thick-film/) |
| 13 | 10K 0603 Res | –large QTY due to MOQ | 44 | 0.0025 | 0.11 | [Robu](https://robu.in/product/rc0603jr-0710kl-yageo-res-10k-5-0-25w-0603-thick-film-pack-of-10/) |
| 14 | 1K 0805 Res | –large QTY due to MOQ | 20 | 0.0061 | 0.12 | [Robu](https://robu.in/product/ac0805fr-071kl-yageo-res-thick-film-0805-1k-ohm-1-0-125w1-8w-%c2%b1100ppm-c-pad-smd-t-r-automotive-aec-q200/) |
| 15 | 6x6x5 Tactile Switch (10pk) | -- | 1 | 0.2043 | 0.20 | [Robu](https://robu.in/product/6x6x5-tactile-push-button-switch/) |
| 16 | USB-C Breakout (Horizontal) | -- | 1 | 0.3656 | 0.37 | [Robu](https://robu.in/product/smartelex-usb-c-breakout-horizontal-module/) |
| 17 | DS1302 RTC Module | -- | 1 | 0.8495 | 0.85 | [Robu](https://robu.in/product/ds1302-rtc-real-time-clock-module-with-battery/) |
| 18 | Key Switches | –Large QTY due to being in PACK | 20 | 0.2916 | 5.83 | [Amazon](https://www.amazon.in/Buildcon-Mechanical-Keyboard-Universal-Keyboards/dp/B0GCCQLQBV/) |
| 19 | Rotary Encoder Module | -- | 1 | 0.7204 | 0.72 | [Robu](https://robu.in/product/green-rotary-encoder-module-for-arduino-without-demo-code/) |
| 20 | Printing Legion | -- | 1 | 5.0000 | 5.00 | -- |
| 21 | Total Shipping costs | -- | 1 | 5.0000 | 5.00 | -- |
| | **Total** | | | | **30.95** | |


