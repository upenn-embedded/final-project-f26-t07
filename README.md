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

We plan to build a standalone airplane shooting game controlled by forearm muscle activity. An analog electromyography (EMG) sensor measures muscle activation, and a microcontroller converts the signal into the aircraft's horizontal position. The game appears on a small color LCD, with a buzzer for sound effects and a button for menu controls. All gameplay runs on the microcontroller without a computer.

### 2. Motivation

We want to explore an alternative to a conventional game controller by using muscle activity as an input. The main challenge is making a noisy, user-dependent signal control the aircraft smoothly while the device updates the game and sound. This project combines analog sensing, signal processing, and embedded game development in an interactive demonstration.

**Gameplay:** after a short relaxed/contraction calibration, relaxing moves the aircraft toward the left and stronger contraction moves it toward the right. The aircraft fires automatically. Players earn points by hitting enemies and lose lives when their aircraft collides with an enemy. A button starts, pauses, and restarts the game; a long press requests recalibration. This uses activation strength from one sensor, rather than recognizing separate left/right gestures.

### 3. System Block Diagram

~~~mermaid
flowchart TD
    P["Protected power bank and regulated supply"] --> M["MCU: signal processing and game"]
    P --> E["Analog EMG sensor"]
    E -->|ADC| M
    B["Pushbutton"] -->|GPIO| M
    M -->|SPI| D["Color TFT LCD"]
    M -->|Timer PWM| S["Buzzer"]
    P --> D
    P --> S
~~~

The MCU samples the sensor's conditioned analog envelope, filters fluctuations, and maps the calibrated activation level to aircraft position. Timers and interrupts coordinate sensing, gameplay, and audio.

The proposed hardware is an STM32F411RE board, an analog EMG module, and an approximately 1.8-inch SPI TFT LCD. Exact components depend on lab availability, budget, and teaching-team approval. The power bank supplies the board and the regulated rails required by the selected modules.

The design covers **noise filtering, timers, and interrupts**, plus ADC acquisition and the required SPI peripheral. The EMG sensor and button provide two inputs; the LCD and buzzer provide two outputs. Firmware will use bare-metal, register-level C.

### 4. Design Sketches

![Preliminary console design sketches](docs/design-sketch.svg)

The device will be a small tabletop console with a portrait display, a button below it, and a buzzer inside. The EMG sensor attaches to the forearm, with its cable secured at the enclosure entrance. The screen shows score and lives at the top, enemies above, and the player's aircraft at the bottom.

The sketch proposes a 150 × 120 × 60 mm enclosure. Dimensions and display cutouts will be checked against the actual parts. A simple secured prototype enclosure is sufficient; 3D printing or laser cutting may be used if time permits.

### 5. Software Requirements Specification (SRS)

EMG = electromyography; ADC = analog-to-digital converter; FPS = frames per second. These are proposed targets, to be validated during development.

| ID | Requirement | Validation |
| --- | --- | --- |
| SRS-01 | The system shall sample the EMG envelope at 1,000 samples/s ±5% during gameplay. | Measure sampling timing with a logic analyzer. |
| SRS-02 | Calibration shall record 3 seconds of relaxation and 3 seconds of comfortable contraction, and reject insufficient signal separation. | Test relaxed/contraction inputs and an invalid calibration. |
| SRS-03 | A change in input activation shall produce visible aircraft movement within 150 ms. | Measure response using a synthetic analog input and video/timing capture. |
| SRS-04 | The game shall display moving objects at at least 20 FPS during normal play. | Measure frame-update timing. |
| SRS-05 | The game shall support automatic firing, enemy collisions, score, lives, and a game-over state. | Demonstrate each event and check the resulting score/state. |
| SRS-06 | The button shall support start, pause/resume, restart, and recalibration; the game shall run for 10 minutes without an unexpected reset. | Run an interaction checklist and a timed gameplay test. |

### 6. Hardware Requirements Specification (HRS)

SPI = serial peripheral interface; TFT LCD = color display; PWM = pulse-width modulation.

| ID | Requirement | Validation |
| --- | --- | --- |
| HRS-01 | The device shall include one analog EMG sensor and one independent pushbutton input. | Demonstrate both inputs. |
| HRS-02 | The sensor output shall stay within the MCU's recommended ADC input range in the tested operating conditions. | Check documentation and measure the interface before connecting it to the MCU. |
| HRS-03 | The device shall use an SPI color LCD with at least 128 × 160 pixels. | Inspect the module and demonstrate the game display. |
| HRS-04 | A separate buzzer shall produce distinguishable hit and game-over sounds. | Demonstrate both sounds and measure the drive signal. |
| HRS-05 | The device shall run from a protected power bank for at least 30 minutes with supply rails within component specifications. | Measure the rails and perform a timed power test. |
| HRS-06 | The electronics shall be secured in an enclosure with covered conductors and a strain-relieved sensor cable. | Inspect the assembly and cable retention. |

During body-connected operation, the device will use standalone battery power with no computer, charger, programmer, or mains-connected instrument attached. Instrumented electrical tests will use synthetic input with the person disconnected. We will review the setup with the teaching team before live testing.

### 7. Bill of Materials (BOM)

Amounts below are planning allowances, not supplier quotes. Confirm exact parts and lab stock before ordering.

| Component | Qty | Candidate / purpose | Allowance (USD) |
| --- | --- | --- | ---: |
| MCU board | 1 | STM32F411RE; subject to approval and lab availability | 0 if lab supplied |
| Analog EMG module | 1 | MyoWare 2.0-class envelope-output sensor; exact model TBD | 45 |
| Electrodes and accessories | 1 set | Compatible sensor connections | 20 |
| SPI TFT LCD | 1 | Approximately 1.8-inch, 128 × 160; exact module TBD | 20 |
| Buzzer and driver parts | 1 set | Audio feedback | 5 |
| Button and passives | 1 set | Menu input and supporting components | 3 |
| Power bank and cable | 1 | Standalone power | 15 |
| Wiring and connectors | 1 set | Electrical assembly | 10 |
| Enclosure | 1 | Secured console | 10 |
| Contingency | — | Price changes / additional parts | 15 |
| **Total** | | **Assumes a lab-supplied MCU; excludes unquoted shipping/tax** | **143** |

**Course BOM spreadsheet:** TBD — add the completed course-provided Google Sheet link before submission. Revisit the budget if the board is not supplied or quoted parts exceed these allowances.

### 8. Final Demo Goals

At a tabletop station, we will demonstrate calibration, muscle-controlled movement, automatic firing, enemy hits, score/lives, sound effects, pause, and restart. The device will operate independently from a power bank. We will also present measurements showing how the SRS and HRS targets were evaluated.

The MVP will include a complete basic game with functioning EMG, LCD, button, and buzzer. The final version will improve control stability and packaging. The main risks are noisy muscle signals and slow display updates; we will test sensing early and keep the graphics simple. Extra features such as wireless communication and two-channel control are outside the core scope.

### 9. Sprint Planning

| Milestone | Goal | Proposed division of work |
| --- | --- | --- |
| Concept / parts meeting — by Nov 6 | Confirm components, power setup, and orders. | All members |
| Sprint #1 — Nov 13 | Test EMG acquisition, display, button, and buzzer individually; begin integration. | A: sensing; B: display; C: timing and audio |
| Sprint #2 / MVP — Nov 20 | Combine calibrated muscle control with a playable game. | A: control tuning; B: game mechanics; C: integration |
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
- [Official project template](https://github.com/upenn-embedded/final-project-skeleton).
- Component datasheets and any library references will be added after selection.

Firmware will be written and understood by the team, following the course's AI and external-library rules. This proposal describes planned behavior, not completed implementation.
