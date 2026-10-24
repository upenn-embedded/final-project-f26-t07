# EMG Sky Defender

**ESE 5190 Smart Devices — Fall 2026 Final Project**  
**Team Number:** 07  
**Team Name:** TBD

| Team Member | Email |
| --- | --- |
| TBD | TBD |
| TBD | TBD |
| TBD | TBD |

**Repository:** https://github.com/upenn-embedded/final-project-f26-t07  
**GitHub Pages:** To be added for the final report.

## Final Project Proposal

### 1. Abstract

We plan to build a standalone airplane shooting game controlled by forearm muscle activity. Two analog electromyography (EMG) sensors measure left and right forearm activation. An ATmega328PB Xplained Mini moves the aircraft left when the left forearm contracts and right when the right forearm contracts. The game appears on a small color LCD, with a buzzer for sound effects and a button for menu controls. All gameplay runs on the microcontroller without a computer.

### 2. Motivation

We want to explore an alternative to a conventional game controller by using muscle activity as an input. The main challenge is making a noisy, user-dependent signal control the aircraft smoothly while the device updates the game and sound. This project combines analog sensing, signal processing, and embedded game development in an interactive demonstration.

**Gameplay:** each forearm is calibrated separately. Left-only activation moves the aircraft left at a fixed speed; right-only activation moves it right. When both arms are relaxed or both are active, the aircraft stops at its current position. The aircraft fires automatically. Players earn points by hitting enemies and lose lives on collision. A button starts, pauses, and restarts the game; a long press requests recalibration. Each channel uses its own threshold and filtering to reduce unintended movement.

### 3. System Block Diagram

~~~mermaid
flowchart TD
    P["Protected power bank and regulated supply"] --> M["ATmega328PB: signal processing and game"]
    P --> L["Left forearm EMG sensor"]
    P --> R["Right forearm EMG sensor"]
    L -->|ADC channel A| M
    R -->|ADC channel B| M
    B["Pushbutton"] -->|GPIO| M
    M -->|SPI| D["Adafruit 1.8-inch ST7735R LCD"]
    M -->|Timer PWM| S["Buzzer"]
    P --> D
    P --> S
~~~

The MCU alternately samples the two conditioned analog envelopes, filters each signal, and determines the movement direction. Timers and interrupts coordinate sensing, gameplay, and audio. Two independent EMG channels are required; each module uses its specified measurement and reference electrodes.

We will reuse the Lab 4 **ATmega328PB Xplained Mini** and **Adafruit 1.8-inch 128 × 160 TFT LCD with an ST7735R controller**, connected over SPI. Two analog EMG modules will be added; their exact models remain subject to compatibility and budget checks. A protected power bank supplies the required regulated rails. We will use simple graphics and redraw only changed areas. Timer0 is used for LCD backlight PWM in the Lab 4 setup, so other timing functions must avoid conflicts.

The design covers **noise filtering, timers, and interrupts**, plus ADC acquisition and the required SPI peripheral. The two EMG sensors and button provide three input devices; the LCD and buzzer provide two outputs. Firmware will use bare-metal, register-level C.

### 4. Design Sketches

![Preliminary console design sketches](docs/design-sketch.svg)

The device will be a small tabletop console with a portrait display, a button below it, and a buzzer inside. One EMG sensor attaches to each forearm, with both cables secured at the enclosure entrance. The screen shows score and lives at the top, enemies above, and the player's aircraft at the bottom.

The sketch shows a preliminary console layout; the EMG input area will accommodate two sensor connections. It proposes a 150 × 120 × 60 mm enclosure. Dimensions and display cutouts will be checked against the actual parts. A simple secured prototype enclosure is sufficient; 3D printing or laser cutting may be used if time permits.

### 5. Software Requirements Specification (SRS)

EMG = electromyography; ADC = analog-to-digital converter; FPS = frames per second. These are proposed targets, to be validated during development.

| ID | Requirement | Validation |
| --- | --- | --- |
| SRS-01 | The system shall sample each EMG envelope at 1,000 samples/s ±5% during gameplay. | Measure per-channel sampling timing with a logic analyzer. |
| SRS-02 | Calibration shall record 3 seconds relaxed and 3 seconds comfortable contraction for each arm and reject insufficient signal separation. | Test both channels separately and an invalid calibration. |
| SRS-03 | Left-only or right-only activation shall produce movement in the corresponding direction within 150 ms; neither or both active shall stop movement within 150 ms. | Test all four input combinations with synthetic analog signals and timing capture. |
| SRS-04 | The game shall display moving objects at at least 20 FPS during normal play. | Measure frame-update timing. |
| SRS-05 | The game shall support automatic firing, enemy collisions, score, lives, and a game-over state. | Demonstrate each event and check the resulting score/state. |
| SRS-06 | The button shall support start, pause/resume, restart, and recalibration; the game shall run for 10 minutes without an unexpected reset. | Run an interaction checklist and a timed gameplay test. |

### 6. Hardware Requirements Specification (HRS)

SPI = serial peripheral interface; TFT LCD = color display; PWM = pulse-width modulation.

| ID | Requirement | Validation |
| --- | --- | --- |
| HRS-01 | The device shall include two independent analog EMG sensors on separate ADC inputs and one pushbutton. | Demonstrate both inputs. |
| HRS-02 | Both sensor outputs shall stay within the MCU's recommended ADC input range in the tested operating conditions. | Check documentation and measure the interface before connecting it to the MCU. |
| HRS-03 | The device shall use the Lab 4 Adafruit 1.8-inch 128 × 160 ST7735R LCD over SPI. | Inspect the module and demonstrate the game display. |
| HRS-04 | A separate buzzer shall produce distinguishable hit and game-over sounds. | Demonstrate both sounds and measure the drive signal. |
| HRS-05 | The device shall run from a protected power bank for at least 30 minutes with supply rails within component specifications. | Measure the rails and perform a timed power test. |
| HRS-06 | The electronics shall be secured in an enclosure with covered conductors and strain-relieved cables for both sensors. | Inspect the assembly and cable retention. |

During body-connected operation, the device will use standalone battery power with no computer, charger, programmer, or mains-connected instrument attached. Instrumented electrical tests will use synthetic input with the person disconnected. We will review the setup with the teaching team before live testing.

### 7. Bill of Materials (BOM)

Amounts below are planning allowances, not supplier quotes. Confirm exact parts and lab stock before ordering.

| Component | Qty | Candidate / purpose | Allowance (USD) |
| --- | --- | --- | ---: |
| MCU board | 1 | ATmega328PB Xplained Mini from Lab 4 | 0 — existing |
| Analog EMG modules | 2 | Independent left/right envelope outputs; exact models TBD | 90 |
| Electrodes and accessories | 2 sets | Manufacturer-specified electrode setup for both forearms | 40 |
| SPI TFT LCD | 1 | Adafruit 1.8-inch 128 × 160 ST7735R from Lab 4 | 0 — existing |
| Buzzer and driver parts | 1 set | Audio feedback | 5 |
| Button and passives | 1 set | Menu input and supporting components | 3 |
| Power bank and cable | 1 | Standalone power | 15 |
| Wiring and connectors | 1 set | Electrical assembly | 10 |
| Enclosure | 1 | Secured console | 10 |
| Contingency | — | Price changes / additional parts | 15 |
| **Total** | | **Reuses Lab 4 MCU/LCD; excludes unquoted shipping/tax** | **188** |

**Course BOM spreadsheet:** TBD — add the completed course-provided Google Sheet link before submission. The provisional $188 total exceeds the course's approximately $150 budget. Check lab stock and compatible sensor options, or request additional budget through the teaching team before ordering. No purchases have been made.

### 8. Final Demo Goals

At a tabletop station, we will demonstrate separate left/right calibration, left-arm/left and right-arm/right movement, stop behavior for both relaxed or both active, automatic firing, enemy hits, score/lives, sound effects, pause, and restart. The device will operate independently from a power bank. We will also present measurements showing how the SRS and HRS targets were evaluated.

The MVP will include a complete basic game with both EMG channels, LCD, button, and buzzer functioning together. The final version will improve control stability and packaging. The main risks are noisy muscle signals and slow display updates; we will test sensing early and keep the graphics simple. Wireless communication and variable-speed muscle control are outside the core scope.

### 9. Sprint Planning

| Milestone | Goal | Proposed division of work |
| --- | --- | --- |
| Concept / parts meeting — by Nov 6 | Confirm components, power setup, and orders. | All members |
| Sprint #1 — Nov 13 | Test both EMG channels, display, button, and buzzer individually; begin integration. | A: dual-channel sensing; B: display; C: timing and audio |
| Sprint #2 / MVP — Nov 20 | Combine calibrated muscle control with a playable game. | A: left/right control tuning; B: game mechanics; C: integration |
| Final demo — course date TBD | Complete enclosure, improve reliability, and validate requirements. | All members |
| Final report — course date TBD | Prepare video, photos, results, and reflection. | All members |

Named assignments will be agreed by the team. Each sprint will record progress, next tasks, and evidence for at least one hardware and one software requirement. Confirm dates against the live course schedule; the manual's parts-order cutoff is Nov 16.

**Before submission:** fill in team details, confirm component choices, and add the course BOM spreadsheet link.

## Sprint Review #1

### Last week's progress
TBD.

### Current state of project
Proposal stage; performance has not yet been tested.

### Next week's plan
TBD — record owners, estimated effort, and completion criteria.

## Sprint Review #2

### Last week's progress
TBD.

### Current state of project
TBD.

### Next week's plan
TBD — record owners, estimated effort, and completion criteria.

## MVP Demo

To be updated with the integrated demo, requirement status, and remaining work.

## Final Report

### 1. Video
TBD — final demo video, at most 5 minutes.

### 2. Images
TBD — photographs of the completed device and internal assembly.

### 3. Results

#### 3.1 Software Requirements Specification (SRS) Results
To be updated with measured results and evidence; no targets have been verified yet.

#### 3.2 Hardware Requirements Specification (HRS) Results
To be updated with measured results and evidence; no targets have been verified yet.

### 4. Conclusion
To be completed after development and testing.

## References

- ESE5190 Fall 2026 Final Project Manual.
- ESE5190 Fall 2026 Lab 4: Pong manual — MCU, LCD, and existing display setup.
- [Official project template](https://github.com/upenn-embedded/final-project-skeleton).
- Development tools: MPLAB X IDE and the Lab 4 AVR C toolchain. Display support: course-provided ST7735 driver and team-written Lab 4 graphics functions.
- EMG module datasheets and any additional library references will be added after selection.

Firmware will be written and understood by the team, following the course's AI and external-library rules. This proposal describes planned behavior, not completed implementation.
