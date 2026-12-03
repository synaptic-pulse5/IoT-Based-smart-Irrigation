# IoT-Based-smart-Irrigation
This is my first repository where we made a hardware model for my first hackathon OVERCLOCK26 organized by AWS Student Builder Group at RIT. In this model we build a automated pump which is deciding by itself to turn off when soil is wet to some extent and to turn on when its dry to some extent with real time dashboard in Blynk IoT also some sensor
<br>
Author-PRATYUSH PRATAP

<br>
#  IoT Based Smart Irrigation 
A low-cost, solar-ready smart irrigation system built on an **ESP32**. It reads the soil, the weather 
and the light, waters a plant **only when it is needed**, skips watering when it **rains**, and reports 
everything live to a phone through the **Blynk IoT** cloud. 
> Built by first-year ECE students at Roorkee Institute of Technology for the hackathon. --- 
## The problem 
Manual irrigation follows habit, not need. Water is wasted by over-watering, by watering at the wrong 
time of day, and by watering during just after rain. 
## Our solution 
A small node that measures the field and decides for itself: 
1. Soil is dry and it is not raining: the pump runs for a short, fixed time. 
2. It is raining: the pump stays oA. 
3. After each run a cooldown timer lets the water soak in, so the plant is not over-watered. 
4. Everything is shown live on a phone dashboard, and the pump can be switched by hand. 
## Features - Automatic, rain-aware watering with cooldown protection - Live temperature, humidity, light, soil moisture and rain status - Blynk web and mobile dashboard with a manual pump switch - Alerts for a sensor fault, very dry soil or an out-of-range temperature 
## How it works 
SENSORS BRAIN OUTPUTS --------- ----- ------- 
Soil moisture --\ 
DHT22 (T, RH) ---\ 
LDR (light) -----> ESP32 DevKit V1 ----> Relay -> Water pump 
Rain sensor ---/ (reads, decides, ---->sends to cloud) <---> Blynk cloud -> Phone 
## Watering rule 
| Condition | Result | 
|---|---| 
| Soil dry, no rain, cooldown over | Pump runs for the set time, then stops | 
| Soil dry, rain detected | Pump stays oA | 
| Soil wet | Pump stays oA | 
| Pump just stopped | Waits for the cooldown before the next run | 
| Manual switch on Blynk | Pump follows the switch (with a safety time limit) | 
## Hardware 
| Part | Used for | 
|---|---| 
| ESP32 DevKit V1 (38-pin, ESP32-WROOM-32e) | Controller and Wi-Fi | 
| DHT22 | Temperature and humidity | 
| Capacitive soil moisture sensor | Soil wetness| 
| LDR module | Light level | 
| Rain sensor module (with AO pin) | Rain detection | 
| 5 V relay module, 1 channel | Switches the pump | 
| 3-6 V mini submersible pump and tube | Watering | 
| Breadboard , jumper wires | Assembly | 
## Pin connections 
| Component | Component pin | Connects to | 
|---|---|---| 
| DHT22 | VCC / DATA / GND | 3V3 / GPIO 4 / GND | 
| Soil moisture sensor | VCC / AOUT / GND | 3V3 / GPIO 34 (ADC1) / GND | 
| LDR module | VCC / AO / GND | 3V3 / GPIO 32 (ADC1) / GND | 
| Rain sensor | VCC / AO / GND | 3V3 / GPIO 35 (ADC1) / GND | 
| Relay module | VCC / IN / GND | 3V3/5 V rail / GPIO 23 / GND | 
Rules that keep the hardware safe: - ESP32 pins are **3.3 V only**. Power the sensors from 3V3. - Analog sensors use **ADC1 pins** (GPIO 32, 34, 35), because ADC2 does not work while Wi-Fi is on. - **Never drive the pump from a GPIO pin.** The relay switches it. - Join all grounds together. - Wire with the power oA, then check before you connect USB. 
## Software - Language: C++ (Arduino framework), Arduino IDE 2, board **ESP32 Dev Module** - Libraries:DHT sensor library (Adafruit), Adafruit Unified Sensor, Blynk (Volodymyr Shymanskyy) - Cloud: Blynk IoT 
Firmware file: `smart_irrigation.ino` 
## Quick start 
1. **Install:** Arduino IDE 2, then add the ESP32 board package from Espressif. 
2. **Libraries:** install the libraries listed above. 
3. **Blynk setup:** 
1. Create a template (hardware ESP32, connection Wi-Fi). 
2. Add virtual-pin datastreams: V0 temperature, V1 humidity, V2 light, V3 soil moisture, V4 pump 
switch, V5 rain status. 
3. Build the dashboard: gauges for V0 to V3, a rain indicator on V5, a switch on V4. 
4. Create a device from the template and copy the template ID, template name and auth token. 
4. **Configure the firmware:** put your Blynk values and Wi-Fi name and password in 
`smart_irrigation.ino`. Use a 2.4 GHz network. **Never publish your token or password.** 
5. **Upload:** select the board and port, then upload. Open the Serial Monitor at 115200 baud. 
6.**Calibrate:** read the soil sensor in air and in water and set `DRY_THRESHOLD` between them. 
Do the same for `RAIN_THRESHOLD` with a dry and a wet rain plate. 
## Test plan 
| Test | Expected result | Passed | 
|---|---|---|---| 
| 1 | Soil dry, no rain | Pump runs for the set time, then stops | [ ] | 
| 2 | Soil dry, rain detected | Pump stays oA | [ ] | 
| 3 | Soil wet | Pump stays oA | [ ] | 
| 4 | DHT22 disconnected | Fault shown and alert raised | [ ] | 
| 5 | Manual switch on Blynk | Pump follows the switch | [ ] | 
## Project status - Circuit and firmware designed and run in the Wokwi simulator. - Hardware build and field testing in progress. 
- Measured results: *to be added after testing.* 
## Limitations - Thresholds are fixed and are not adapted to a crop or soil type. - One soil sensor represents one point in the field. - The rain sensor detects rain only at the node. - The system does not detect an empty water tank yet. 
## Future work - Water-level sensor for tank monitoring - Deep-sleep power saving - Weather-forecast integration - Adaptive thresholds by crop type - Multiple soil sensors and zones - A custom PCB 
## Safety - Keep the pump fully underwater and never run it dry. - Keep water away from the electronics.. - Set the 5 V boost output with a multimeter before connecting the ESP32. - This is a low-voltage project. Do not connect anything to mains. 
## Team 
1. Pratyush Pratap 
2. Siddharth Tiwari 
3. Nitin Kumar 
4. Nitesh Kumar Yadav  
## Acknowledgment 
Thanks to the Electronics and Communication Department, RIT, the AWS Student Builder Group, and 
the hackathon organisers for their guidance, support and the opportunity to represent. 
## References 
1. Espressif Systems, ESP32 Series Datasheet: 
https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf 
2. Aosong, DHT22 (AM2302) datasheet: https://cdn.sparkfun.com/assets/f/7/d/9/c/DHT22.pdf 
3. Capacitive Soil Moisture Sensor (SEN0193): https://wiki.dfrobot.com/SEN0193 
4. Blynk IoT, getting started: https://blynk.io/getting-started
