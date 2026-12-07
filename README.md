# Final Project

**Team Number:** 7

**Team Name:** Muscle Memory

| Team Member Name | Email Address       |
|------------------|---------------------|
| Fengyuan Chen    | cfengyu@engineering.upenn.edu |
| Xianwei Xu       | xianwei@engineering.upenn.edu |
| Haiyue Zhuang    | zhuang2@engineering.upenn.edu |

**GitHub Repository URL:** [upenn-embedded/final-project-f26-t07](https://github.com/upenn-embedded/final-project-f26-t07)

**GitHub Pages Website URL:** [Team 7 Muscle Memory website](https://upenn-embedded.github.io/final-project-f26-t07/)

## Final Project Proposal

### 1. Abstract

We plan to build an airplane shooting game controlled by EMG signals from both forearms. Each arm has a MyoWare 2.0 module; we use its RAW output and build the rest of the analog signal conditioning (filtering, rectification and envelope detection) ourselves. An ATmega328PB microcontroller reads both signals and controls the airplane: contracting the left arm moves it left, and contracting the right arm moves it right. The game runs on a small color LCD that shows the score. A buzzer sounds when the player loses health and when the game ends. A short button press pauses or resumes play, and a long press changes the difficulty. The device runs from a USB power bank without a computer.

### 2. Motivation

This project explores how muscle activity can provide an intuitive way to control a game. Players use their arms to move the airplane instead of using a joystick. The main challenge is turning noisy EMG signals into stable and responsive controls while keeping the game running smoothly. By combining muscle sensing with embedded game development, the project demonstrates how biological signals can support interactive devices.

**Gameplay.** EMG signals from both arms control the airplane’s movement. Contracting the muscles in the left arm moves the airplane left, while contracting the muscles in the right arm moves it right. The airplane stays in place when both arms are relaxed. The airplane automatically fires upward at descending enemies throughout gameplay. A scoring system tracks the player’s progress, and the game ends when the player reaches the target score or loses all lives. A short button press pauses or resumes play, and a long press changes the difficulty.

### 3. System Block Diagram

![](3.png)

### 4. Design Sketches

![](4.png)

### 5. Software Requirements Specification (SRS)

sEMG = surface electromyography; ADC = analog-to-digital converter; FPS = frames per second.

| ID | Requirement | Validation |
| --- | --- | --- |
| SRS-01 | The program shall sample each EMG envelope channel at 1000 samples/s ±5% during gameplay. | Measure the sampling interval for each channel. |
| SRS-02 | The program shall smooth each sampled envelope to reduce short-term fluctuations and update the processed value at least 10 times per second. | Apply a repeatable test signal and compare fluctuations before and after smoothing. |
| SRS-03 | The program shall calibrate each arm separately at start-up using relaxed and contracted readings to set an independent activation threshold. | Confirm that each threshold distinguishes relaxed and contracted inputs for its arm. |
| SRS-04 | The game shall update moving objects at 20 FPS or more during normal play. | Count game-frame updates over timed windows and report the measured FPS over UART. |
| SRS-05 | The game shall support automatic firing, enemy collisions, lives and score tracking on the LCD. It shall show a win state at the target score and a game-over state when all lives are lost. | Test each game event and confirm the displayed score, lives and end state. |
| SRS-06 | A short button press shall pause or resume the game. A long press shall change the difficulty level. | Test each button action in the relevant game states. |

### 6. Hardware Requirements Specification (HRS)

SPI = serial peripheral interface; I2C = inter-integrated circuit; PWM = pulse-width modulation.

| ID | Requirement | Validation |
| --- | --- | --- |
| HRS-01 | The device shall use two MyoWare 2.0 modules to collect EMG signals from the left and right arms independently. | Test each channel separately and confirm its response to muscle contraction. |
| HRS-02 | Each RAW output shall pass through filter and rectifier circuits to produce an envelope signal before reaching a separate MCU ADC input. The conditioned signals shall stay within the ADC’s operating input range. | Measure the envelope outputs and check their voltage range. |
| HRS-03 | The device shall include a physical pushbutton connected to a GPIO input on the MCU. | Confirm that pressing and releasing the button changes the input state. |
| HRS-04 | The device shall display the game on an Adafruit 1.8-inch 128 × 160 ST7735R LCD over SPI. | Demonstrate the game graphics on the LCD. |
| HRS-05 | The piezo buzzer shall sound when the player loses health and when the game ends. | Trigger damage and game over and check for an audible cue at each event. |

### 7. Bill of Materials (BOM)

| Part role | Component | Interface / pins | Distributor | Cost (USD) |
| --- | --- | --- | --- | ---: |
| Processor | ATmega328PB Xplained Mini | - | Course kit | 0 |
| Sensor (input) | MyoWare 2.0 Muscle Sensor, left forearm (RAW pin) | Analog, PC0 (ADC0) | Adafruit 6423 | 43.50 |
| Sensor (input) | MyoWare 2.0 Muscle Sensor, right forearm (RAW pin) | Analog, PC1 (ADC1) | Adafruit 6423 | 43.50 |
| Sensor consumable | Disposable Ag/AgCl snap electrodes, 24 mm, 4 packs of 6 | - | Adafruit 2773 | 23.80 |
| Signal conditioning | Op-amps (TL072 / LM358), 1N4148 diodes, resistors, capacitors | Analog, between RAW and the ADC | Detkin lab stock | 0 |
| Input | Tactile pushbutton | GPIO, PD2 (INT0) | Detkin inventory | 0 |
| Actuator (output) | 1.8-inch TFT LCD, ST7735R | SPI, PB2/PB3/PB5 + PB0/PB1 | Course kit (Lab 4) | 0 |
| Actuator (output) | Passive piezo buzzer | PWM, PD3 (OC2B) | Detkin lab stock | 0 |
| Power | USB power bank (protected cells) and cable | - | Team-owned | 0 |
| Mechanical | Baseplate, M3 standoffs, cable anchors | - | Lab scrap and stock | 0 |
| **Total** | | | | **110.80** |

[ESE5190 F26 Final Project BOM - t07 Muscle Memory](https://docs.google.com/spreadsheets/d/1JgwIcQRr_E9OqjIS_sP6G0-o9DP68DThLmwJhobmcfU/edit?usp=sharing)

### 8. Final Demo Goals

The demo runs at a tabletop station from a USB power bank. A visitor wears fresh electrodes on both forearms, runs a 30-second calibration and plays. We will show left and right movement, the stop behaviour, automatic firing, enemy hits, score, lives, the buzzer cues for damage and game over, pausing and resuming, and difficulty selection, together with scope captures of the RAW signal and each conditioning stage.

Constraints: the station needs a table and about one metre of space, each visitor needs about a minute for electrode placement and calibration, and no mains-powered equipment may be connected while electrodes are worn. The main risk is EMG noise; the MyoWare ENV output is our fallback if our own envelope stage underperforms.

### 9. Sprint Planning

| Milestone | Goal | Division of work |
| --- | --- | --- |
| Preparation - by Nov 6 | Confirm the hardware and prepare the required components. | All members |
| Sprint #1 - Nov 13 | Acquire and condition one EMG signal, read it through the MCU ADC, and demonstrate airplane movement on the LCD. | Fengyuan: signal conditioning circuit. Xianwei: LCD display. Haiyue: ADC sampling and signal processing. |
| Sprint #2 - Nov 20 | Use both arms to control airplane movement and implement automatic shooting, enemies, scoring, and button controls. | Fengyuan: second EMG channel and signal tuning. Xianwei: game logic. Haiyue: system integration, LCD score display, and buzzer. |
| Final demo - date TBD | Improve control stability, complete hardware assembly, and test the system against the requirements. | All members |
| Final report - date TBD | Document the final design, demonstration, test results, and conclusions. | All members |

## Sprint Review #1

### Last week's progress

The MyoWare sensors we ordered on October 29 had not arrived by November 11, so we tested the circuit with a function generator in place of the RAW output.

**HRS-02, signal conditioning circuit.** We built both channels of the envelope circuit on a breadboard, one for each arm, with TLV2462 op-amps on a single 5 V supply. Both channels use the same circuit, shown below. It has an inverting band-pass stage with a gain of about 2.2, a precision rectifier and a 3.4 Hz envelope filter, all referenced to a 2.0 V virtual ground.

![Envelope circuit](docs/sprint1/circuitlab_schematic.png)

![Both channels on the breadboard](docs/sprint1/breadboard.jpg)

With a 100 Hz sine input at a 2.5 V offset, the left-arm output rises with the input amplitude and stays well inside the 0 to 5 V ADC range.

| Input | Expected output | Measured output |
| --- | --- | --- |
| Off | 2.00 V | 1.99 V |
| 200 mVpp | 2.14 V | 2.10 V |
| 600 mVpp | 2.42 V | 2.36 V |
| 1.0 Vpp | 2.70 V | 2.64 V |

| Off | 200 mVpp | 600 mVpp | 1.0 Vpp |
| --- | --- | --- | --- |
| ![](docs/sprint1/out_input_off.jpg) | ![](docs/sprint1/out_200mVpp.jpg) | ![](docs/sprint1/out_600mVpp.jpg) | ![](docs/sprint1/out_1Vpp.jpg) |

While debugging we found two problems. The output first sat at the wrong level because the 2.0 V reference was not connected to the op-amp inputs. The function generator also had to be set to High Z, because at 50 Ω the real output was twice the displayed value.

**SRS-02, smoothing.** Timer1 interrupts every 1 ms and the firmware averages every 50 samples, so the smoothed value updates 20 times per second. We used a test signal that switches between 410 and 600 counts with up to 40 counts of noise. The standard deviation dropped from about 23 counts to about 3 counts, a reduction of more than 85%.

![SRS-02 result](docs/sprint1/srs02_plot.png)

Code: [commit 25ac121](https://github.com/upenn-embedded/final-project-f26-t07/commit/25ac121957ac1c0fe32dc2a79152e62f85e79420)

### Current state of project

- Both conditioning channels are built and work with a simulated input.
- The firmware samples, smooths and prints data over UART. It still uses a test signal in place of the ADC reading.
- Hardware status: the op-amps, diodes and passive parts come from Detkin. Two MyoWare sensors and electrodes are ordered from DigiKey and have not arrived. We plan to add our own IMU as a second input.

### Next week's plan

| Task | Owner | Estimated time |
| --- | --- | --- |
| Connect the MyoWare sensors when they arrive | Fengyuan | 2 h |
| Read both channels with the ADC at 1 kHz, SRS-01 | Haiyue | 3 h |
| Calibrate each arm separately, SRS-03 | Haiyue | 3 h |
| Move the airplane on the LCD with the two channels | Xianwei | 4 h |

## Sprint Review #2

### Last week's progress

![Test setup](docs/sprint2/setup.jpg)

**HRS-01 and HRS-02, real EMG signal.** The two MyoWare 2.0 sensors arrived this week. We soldered header pins to VIN, GND and RAW and connected the left-arm sensor to the conditioning circuit. With the arm relaxed the output stays at about 2.0 V, and a contraction raises it to a maximum of 2.35 V, well inside the 0 to 5 V ADC range. To make the contraction response larger we changed R6 from 10 kΩ to 22 kΩ and C3 from 4.7 µF to 2.2 µF, which raises the envelope gain by 2.2 times and keeps the same 3.4 Hz cutoff.

![Left arm, relaxed then contracted](docs/sprint2/emg_left_scope.jpg)

While testing we found that the output picked up a large 60 Hz signal when the sensor touched metal or when the circuit was powered from the laptop USB. We now power the circuit from the bench supply and only share ground with the MCU.

**SRS-01, sampling rate.** Timer1 interrupts every 1 ms and reads ADC0 and ADC1 in the interrupt. PD4 goes high during each sample. The oscilloscope measures 999.74 Hz on PD4, so both channels are sampled 1000 times per second. Reading both channels takes about 0.22 ms of each 1 ms period.

![PD4 at 1 kHz](docs/sprint2/srs01_pd4_1khz.jpg)

**SRS-03, calibration.** After a button press the program asks for each arm to relax and then contract, counts down 3, 2, 1 and averages 2 s of smoothed readings. With both MyoWare sensors on the arms, the left arm read 411 relaxed and 458 contracted, and the right arm read 413 relaxed and 503 contracted. In this run each threshold was the midpoint, 434 for the left arm and 458 for the right arm. Because this needed a strong contraction, we then moved the threshold to one third of the way from the relaxed value to the contracted value, so a lighter contraction still counts.

![Calibration of both arms over UART](docs/sprint2/srs03_calibration_both.png)


**Game implementation.** We implemented an airplane shooting game on the ST7735 LCD using the ATmega328PB microcontroller. A joystick currently controls the airplane's left and right movement, while the airplane fires automatically. The game offers three difficulty levels for players to choose from. Three types of enemies have different health, movement patterns, and attack abilities. Four boss battles appear as the score increases, each introducing stronger attacks and additional challenges. Players start with six HP and can obtain shield and rapid-fire upgrades, as well as an ultimate laser attack. Defeating a boss restores the player's health and permanently increases the firing rate. Two buttons are used to pause the game, change difficulty levels, and activate the ultimate attack.

![Game hardware setup](docs/sprint2/0cd66e30a91beedc12a52972b514ada1.jpg)

Requirements covered by the game firmware in gamedesign/main.c:

HRS-04: The game runs on the ST7735 LCD over SPI.

HRS-03: Two pushbuttons on PC1 and PC2 are used as GPIO inputs with debouncing.

SRS-04: The game uses a 40 ms update interval, targeting 25 FPS.

**Frame-rate test (SRS-04).** The [FPS test firmware](FPS_Test) counted frame updates over approximately 5-second windows and reported the frame count, elapsed time and calculated FPS over UART. The terminal log shows 124–125 frames per window and a measured rate of **24.7–24.8 FPS**, above the 20 FPS requirement.

![UART terminal showing frame-rate measurements of 24.7–24.8 FPS](docs/mvp/srs04_fps.png)

SRS-05: The main game features, including enemies, bosses, scoring, buffs, and the ultimate laser, are implemented. The score is displayed on the LCD.

SRS-06: A short press on PC1 pauses or resumes the game, while a long press changes the difficulty level. PC2 activates the ultimate laser when available.

**Next steps, EMG integration.** The EMG side already works on its own: the ATmega328PB reads both channels through ADC0 and ADC1, calibrates each arm and decides left, right or stop. The next step is to replace the joystick input in the game with this decision. Contracting the left forearm will move the airplane left and contracting the right forearm will move it right. When neither or both muscles are active, the airplane will stay in place. Before merging the two programs, the game buttons need to move off PC1, because PC0 and PC1 are now used by the two EMG channels. After that we will test how stable the control is during gameplay.


### Current state of project

1. The full chain works for both arms: MyoWare, conditioning circuit, ADC sampling at 1 kHz, smoothing, calibration and the left, right or stop decision.
2. The airplane shooting game runs on the LCD with joystick and button controls, and the overall game design is complete.
3. The EMG decision is not connected to the LCD game yet.
4. Hardware status: both MyoWare sensors and the electrodes have arrived. All other parts come from Detkin.

### Next week's plan

| Task | Owner | Estimated time |
| --- | --- | --- |
| Control the airplane on the LCD with the left, right or stop result | Haiyue, Xianwei | 4 h |
| Add buzzer cues for damage and game over, HRS-05 | Haiyue | 3 h |
| Move the game buttons off PC1 so both EMG channels can use ADC0 and ADC1 | Xianwei | 1 h |
| Measure the frame rate, SRS-04 | Xianwei | 2 h |
| MVP slides and demo video for November 25 | All | 2 h |

## MVP Demo
**Slide:** [EMG Sky Defender MVP Demo](https://docs.google.com/presentation/d/1b3ydUyvCLjcVwmvxEubzZ16bW3_em0lZ7Cvflk6axo4/edit?usp=sharing)

![Playing the game with both forearms](docs/mvp/emg_play.jpg)

### 1. System block diagram and hardware

![System block diagram](3.png)

Each forearm has its own chain: a MyoWare 2.0 sensor, our envelope circuit, then one ADC input of the ATmega328PB. The circuit uses TLV2462 op-amps on a single 5 V supply with a 2.0 V reference. It band-passes the RAW signal at 16 to 480 Hz, rectifies it and smooths it at 3.4 Hz. The output is about 2.0 V when relaxed and rises with effort. Everything runs from a USB power bank.

| Part | Pins |
| --- | --- |
| Left and right envelopes | PC0, PC1 |
| LCD over SPI, backlight | PB0 to PB5, PD6 |
| Pause, laser, calibration buttons | PC3, PC2, SW0 |

### 2. Firmware
The EMG code and the game run as one program, game_emg.X.
1. A 1 ms Timer1 interrupt reads both channels and keeps the game clock.
2. Every 50 samples gives one smoothed value per arm.
3. At start-up the LCD guides each arm through relax and contract. An arm turns on at a quarter of its range and off below an eighth.
4. One arm on moves the jet that way. Both or neither stops it.
5. The game reads this direction every 40 ms and redraws the LCD.

We wrote the ADC, Timer1 and button code and the game, on top of the Lab 4 ST7735 driver.

### 3. Demo
 Put fresh electrodes on both forearms and power everything from the power bank.
 Calibrate both arms on the LCD.
 Show both envelopes on the oscilloscope in Roll mode, each rising only with its own arm.
 Play the game with both arms: the jet follows each arm and stops when both are relaxed, then pause and the ultimate laser.

### 4. Software requirements
| ID | Status | How we measured, result |
| --- | --- | --- |
| SRS-01 | Met | Oscilloscope on PD4, which goes high while the ISR reads both channels: 999.74 Hz. |
| SRS-02 | Met | Repeatable test signal: 20 updated values per second, and the noise standard deviation dropped from 23 to 3 counts. |
| SRS-03 | Met | Each arm gets its own threshold. In a live test over UART the left arm read 409 relaxed and 458 contracted, and the right arm 408 and 451. A held arm keeps its direction. |
| SRS-04 | Met | The UART frame-rate test reported 24.7–24.8 FPS in approximately 5-second windows, above the 20 FPS requirement. |
| SRS-05 | Met | Firing, collisions, lives, score and both end states work on the LCD. |
| SRS-06 | Met | A short press pauses or resumes play. A long press changes the difficulty level. |

### 5. Hardware requirements
| ID | Status | How we measured, result |
| --- | --- | --- |
| HRS-01 | Met | Oscilloscope on each output: each one rises only with its own arm. |
| HRS-02 | Met | The envelope sits at 2.0 V relaxed and peaks at 2.35 V, inside the 0 to 5 V ADC range. |
| HRS-03 | Met | The PC3 pause button and the PC2 laser button change state when pressed. |
| HRS-04 | Met | The full game runs on the ST7735R LCD over SPI. |
| HRS-05 | Met | The piezo buzzer sounds when the player loses health and when the game ends. |

### 6. Remaining work
| Task | Owner |
| --- | --- |
| Cardboard enclosure with windows for the LCD and the buttons | Fengyuan |

### 7. Riskiest part
The riskiest part is the EMG signal itself. It is small and changes from day to day. The left arm went from 409 relaxed to 458 contracted, only 49 counts or about 0.24 V apart. Old electrodes gave a clear response one day and almost none the next, and the lab environment can add 60 Hz pickup.

How we plan to de-risk it:
1. New electrodes and an alcohol wipe for every session.
2. Calibrate every player, with separate on and off levels for each arm.
3. Run only from the power bank, away from mains equipment.
4. If the signal is still too small, double the envelope gain with R6 47 kΩ and C3 1 µF.
5. As a last fallback, use the MyoWare ENV output instead of our envelope stage.

### 8. Questions for the teaching team
1. Is a cardboard enclosure with cut-outs enough for the casework requirement?
2. Can we get more electrode pads from Detkin for testing and Demo Day?

## Final Report

### 1. Video

<video controls playsinline preload="metadata" width="960" style="max-width: 100%; height: auto" src="https://upenn-embedded.github.io/final-project-f26-t07/docs/mvp/final-demo-1080p.mp4"></video>

[Open the final demonstration video](https://upenn-embedded.github.io/final-project-f26-t07/docs/mvp/final-demo-1080p.mp4)

### 2. Images

![Dual-arm EMG setup with a MyoWare sensor on each arm.](docs/mvp/1f4ac6dd181495316e576f22b1a77a12.jpg)

*Dual-arm EMG setup with a MyoWare sensor on each arm.*

![Inside the enclosure: breadboard circuitry, LCD calibration screen and USB power bank.](docs/mvp/c09359324feec879a6b1bfd5d1874607.jpg)

*Inside the enclosure: breadboard circuitry, LCD calibration screen and USB power bank.*

![Front view of the Team 7 cardboard enclosure with the lid propped open.](docs/mvp/0675b8469649ac41aa115ff5da957801.jpg)

*Front view of the Team 7 cardboard enclosure with the lid propped open.*

![Side view of the enclosure showing the sensor leads routed through the wall.](docs/mvp/43e51db85e908541caa85e14763e409e.jpg)

*Side view of the enclosure showing the sensor leads routed through the wall.*

### 3. Results

#### 3.1 Software Requirements Specification (SRS) Results

| ID | Test and result | Status |
| --- | --- | --- |
| SRS-01 — EMG sampling | We probed PD4, which goes high while the Timer1 ISR reads both ADC channels. The scope measured 999.74 Hz, within the 1,000 samples/s ±5% requirement for each channel. | Met |
| SRS-02 — Smoothing | We applied a repeatable test signal and compared the input and smoothed output. Averaging 50 samples produced 20 updates/s against a 10 updates/s minimum, and the reported noise standard deviation fell from about 23 to 3 ADC counts. | Met |
| SRS-03 — Per-arm calibration | Each arm is calibrated separately on the LCD. In our test the left arm read 411 relaxed and 458 contracted, and the right arm read 413 and 503. An arm turns on at one quarter of its range and off below one eighth. | Met |
| SRS-04 — Frame rate | The UART test measured 24.7–24.8 FPS against a minimum of 20 FPS. | Met |
| SRS-05 — Gameplay | The gameplay check covered automatic fire, collisions, lives, score on the LCD, and the win and game-over states. | Met |
| SRS-06 — Button controls | A short press paused or resumed play, and a long press changed the difficulty. | Met |

[PD4 oscilloscope trace (SRS-01)](docs/sprint2/srs01_pd4_1khz.jpg) · [Smoothing test plot (SRS-02)](docs/sprint1/srs02_plot.png) · [Calibration UART capture (SRS-03)](docs/sprint2/srs03_calibration_both.png) · [Frame-rate UART capture (SRS-04)](docs/mvp/srs04_fps.png)

#### 3.2 Hardware Requirements Specification (HRS) Results

| ID | Test and result | Status |
| --- | --- | --- |
| HRS-01 — Independent EMG channels | During MVP testing, each channel's envelope rose when its corresponding arm contracted. The dual-arm calibration log records separate relaxed and contracted readings for both channels. | Met |
| HRS-02 — Analog conditioning and ADC range | On the left channel, the oscilloscope measured about 2.0 V at rest and up to 2.35 V during contraction. Both measurements were inside the ADC's 0–5 V input range. | Met |
| HRS-03 — GPIO button inputs | The MVP hardware check showed the PC3 pause and PC2 laser GPIO inputs changing state when pressed. | Met |
| HRS-04 — SPI LCD | We ran the integrated game on the 128 × 160 ST7735R LCD over SPI and observed the airplane, enemies and game status during play. | Met |
| HRS-05 — Buzzer feedback | Timer2 drives the piezo buzzer on PD3 through a MOSFET. When the player loses health it gives a short beep at about 2 kHz for 100 ms, and when the game ends it plays a long beep at about 1 kHz for 600 ms. Both cues can be heard in the final video. | Met |

[Dual-arm UART capture (HRS-01)](docs/sprint2/srs03_calibration_both.png) · [Left-channel oscilloscope capture (HRS-02)](docs/sprint2/emg_left_scope.jpg) · [MVP LCD demonstration (HRS-04)](docs/mvp/emg_play.jpg)

### 4. Conclusion

We integrated two arm EMG channels with a standalone airplane game. The player can steer with either arm while the ATmega328PB samples both channels, processes the signals and updates the LCD. The UART test measured 24.7–24.8 FPS against the 20 FPS target.

The main challenge was getting a repeatable control signal from a small, variable EMG envelope. We increased the envelope-stage gain while keeping the same cutoff, calibrated each arm separately and used different activation and release thresholds to make steering more stable. Electrode condition and 60 Hz pickup affected the signal during development. If we repeated the project, we would test electrode placement, calibration repeatability and control stability across more players earlier in the schedule.

## References

ESE 5190 Fall 2026 Final Project Manual.
