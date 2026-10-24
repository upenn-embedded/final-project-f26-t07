# EMG Sky Defender

**ESE 5190 Smart Devices — Fall 2026 Final Project**

**Team Number:** 07  
**Team Name:** TBD (working project title: EMG Sky Defender)

| Team Member | Email | Proposed responsibility |
| --- | --- | --- |
| TBD — Member A | TBD | EMG acquisition, calibration, signal validation |
| TBD — Member B | TBD | SPI display, graphics, game mechanics |
| TBD — Member C | TBD | Scheduler, button/audio, integration and enclosure |

Responsibilities are planning roles, not confirmed assignments. All three members will review and understand the complete firmware.

**GitHub Repository:** https://github.com/upenn-embedded/final-project-f26-t07  
**GitHub Pages:** To be configured for the final report.

> Proposal status: design plan; hardware selection and targets require bench validation. No performance results are claimed. Before submission, fill in team identities, confirm the board and EMG module with the teaching team, review the preliminary dimensioned design sketch, and add the completed course BOM spreadsheet link.

## Final Project Proposal

### 1. Abstract

EMG Sky Defender is a standalone arcade game controlled by forearm muscle activity. A surface electromyography (EMG) sensor produces an analog muscle-activation envelope, which a microcontroller samples, filters, and converts into the horizontal position of a player aircraft. Relaxing moves the aircraft toward the left; increasing contraction moves it toward the right. The aircraft fires automatically while the player avoids enemies and earns points. A small SPI color TFT LCD displays the game, and a passive buzzer provides event feedback. A physical button starts, pauses, restarts, and requests calibration. All sensing, control, rendering, and gameplay execute on the embedded device without a computer during play.

The project will use bare-metal, register-level C and demonstrate signal conditioning, timer-based scheduling, interrupts, ADC acquisition, and SPI communication. The initial implementation prioritizes reliable single-channel control and a complete playable game over complex gesture recognition.

### 2. Motivation

A conventional controller converts finger movements into game actions. This project explores whether an inexpensive analog muscle-activity signal can provide an understandable and responsive game input. The challenge is to turn a noisy, user-dependent signal into stable movement while continuously updating a display and producing sound.

The intended product is an educational human–machine interface and interactive game demonstration. It is not a medical device or a validated accessibility aid. Our engineering goals are repeatable calibration, predictable control, concurrent peripheral operation, and a compact physical assembly.

**Core gameplay and interaction**

| Situation | Behavior |
| --- | --- |
| Power on | Show title and prompt for calibration |
| Calibration | Record 3 seconds relaxed, then 3 seconds of comfortable contraction |
| Normal play | Muscle activation sets horizontal aircraft position; firing is automatic |
| Brief button press | Start from ready, pause/resume during play, or restart after game over |
| Hold button for 2 seconds | Pause and enter recalibration; return to ready afterward |
| Collision | Lose one life, play a tone, and briefly prevent repeat hits |
| Zero remaining lives | Show game over and final score |

One EMG channel measures activation intensity, not independent left/right intent. Absolute position mapping makes that limitation explicit and avoids relying on two muscles being independently distinguishable. Two-channel directional control is a stretch goal only.

**Course requirements coverage**

| Requirement | Planned implementation |
| --- | --- |
| At least three technical topics | Digital noise filtering; hardware timers for acquisition/scheduling and buzzer PWM; ADC/button/timer interrupts |
| At least two inputs | Analog EMG sensor and physical pushbutton |
| At least two outputs | SPI TFT LCD and passive buzzer |
| Analog input through ADC | Conditioned analog envelope from EMG module |
| At least one SPI/I2C peripheral | TFT controller connected over SPI |
| Bare-metal register-level C | Team-written peripheral drivers and application; no Arduino application framework |
| Complexity beyond Theremin lab | Calibration, continuous analog control, state machine, collision/score logic, graphics, and concurrent timing |

SPI is listed separately and is not used to inflate the three-topic count. Use of a packaged EMG board alone is not claimed as our signal-processing contribution; we will implement and evaluate the digital filtering and calibration stages.

### 3. System Block Diagram

```mermaid
flowchart TD
    BAT["Protected USB power bank"] --> PWR["Board power input and regulated rails"]
    ELEC["Surface electrodes on forearm"] --> EMG["EMG module: amplification, filtering, envelope"]
    PWR --> EMG
    PWR --> MCU["Microcontroller: ADC, filtering, control, game"]
    EMG -->|Analog envelope| MCU
    BTN["Pushbutton"] -->|GPIO / interrupt| MCU
    MCU -->|SPI plus CS, DC, RESET| LCD["Color TFT LCD"]
    MCU -->|Timer PWM through driver| BUZ["Passive buzzer"]
    PWR --> LCD
    PWR --> BUZ
```

**Proposed hardware baseline**

- **MCU:** STM32F411RE development board, subject to teaching-team approval and lab availability. It provides headroom for simultaneous graphics and signal handling. If another board is required, first revise the rendering strategy and memory budget rather than assuming a full-screen buffer will fit.
- **Display:** approximately 1.8-inch, 128 × 160 color TFT module using an ST7735-family controller and SPI. Select the exact documented module before ordering; module supply, logic levels, backlight requirements, and initialization sequence must be checked.
- **Sensor:** one documented surface-EMG module with a conditioned analog envelope output; a MyoWare 2.0-class module is the candidate. Confirm the exact board, necessary electrode accessories, supply requirements, output range, and price before selection. We will sample its envelope output, not assume it is a raw bipolar EMG waveform.
- **Power:** protected USB power bank connected to the board's intended input. Use regulated rails appropriate to each component. Prefer a sensor configuration compatible with the ADC domain; add conditioning/attenuation only after checking the actual module documentation. Do not connect a nominally 5 V analog output directly to a 3.3 V ADC.
- **Audio:** passive piezo buzzer with a transistor driver where required; choose resistor values and drive topology from the component specifications.

**Electrical integration plan**

| Interface | Signals | Integration rule |
| --- | --- | --- |
| EMG to MCU | Envelope, ground, supply | Verify signal range before ADC connection; route away from display and buzzer switching |
| LCD to MCU | SCK, MOSI, CS, DC, RESET, supply, ground | Use a supported SPI pin mapping and compatible logic levels |
| Button to MCU | GPIO and ground | Pull-up and software debounce; detect press/release separately |
| Buzzer to MCU | Timer output and driver | Keep buzzer switching current out of the analog return path |
| Power | Board input and regulated branches | Measure startup and gameplay load; provide local decoupling |

Exact pin assignments will be committed after selecting the board and checking alternate-function conflicts. SPI, ADC, debug, timer, and button pins must coexist in a single pin-allocation table.

**Acquisition and control pipeline**

1. Timer-paced ADC conversion at a target of 1,000 samples/second captures the conditioned envelope.
2. An ADC completion interrupt stores the sample in a bounded ring buffer. Interrupt handlers remain short; no display drawing or blocking sound playback occurs inside them.
3. The foreground processing task applies a short low-pass filter or moving average, then calculates activation relative to the current user's relaxed and comfortable-contraction references.
4. Normalize using activation = clamp((filtered envelope - relaxed reference) / (contraction reference - relaxed reference), 0, 1). Reject calibration if the reference separation is too small relative to measured baseline noise.
5. Apply a small dead band and position smoothing, then map activation to the usable horizontal screen range. Cap movement per game step to reduce jumps.
6. A 50 Hz game task updates positions, bullet/enemy arrays, collisions, lives, and score. Display updates target 25 Hz. Audio timing and button handling remain nonblocking.

The filter window and smoothing constants will be selected using measured noise and response delay. The 1 kHz rate applies to the module's envelope output; raw EMG acquisition would require a separately justified analog bandwidth and sampling design.

**Firmware architecture and rendering**

The planned modules are board/power initialization, GPIO/button, timer scheduler, ADC acquisition, EMG processing, SPI/TFT driver, sprite rendering, game state, and buzzer events. The main loop services periodic work using timer flags and bounded tasks. Shared ISR data will use appropriate volatile declarations and atomic access where needed.

States are TITLE, CALIBRATION, READY, PLAYING, PAUSED, and GAME_OVER. Game objects use fixed-size arrays; dynamic allocation is unnecessary. Proposed limits are one aircraft, eight enemies, and sixteen bullets. Bounds will be checked before inserting objects.

A 128 × 160 RGB565 full frame is 40,960 bytes. Two full frames would require 81,920 bytes before stack, data, and other buffers. We will therefore start with direct rectangular updates or a small tile buffer, static background, and compact sprites. At 25 full frames/second, pixel payload alone is 8.192 Mbit/second, before command and software overhead. Actual SPI speed and update strategy will be selected from module limits and timing measurements. Reduced redraw area protects ADC and control timing.

### 4. Design Sketches

**Physical concept:** a small tabletop console with a portrait TFT centered on the top face, a clearly labeled start/pause button below the display, and a buzzer opening on the side. The sensor attaches to the forearm using its intended electrode arrangement; its cable enters through a strain-relieved connector. The MCU, buzzer driver, and power wiring are secured inside the enclosure. The power bank sits in a rear compartment or next to the console.

**Game screen layout:** a narrow score/lives strip at the top; enemies enter below that strip; the aircraft moves along the bottom; bullets travel upward. Calibration uses the same screen with a progress indicator and activation bar. Text and sprites remain simple enough for the small resolution.

![Preliminary console design sketches](docs/design-sketch.svg)

The drawing shows a proposed 150 × 120 × 60 mm console, front/top control layout, side cable entry, and internal component placement. Dimensions are preliminary design targets; measure the purchased display and board before fabrication. The display cutout and mounting holes will be updated from the exact module drawing.

**Construction:** first use a secured prototype plate or simple enclosure. A laser-cut panel or 3D-printed enclosure is optional if fabrication training and turnaround permit. No custom PCB is required for the MVP. Provide standoffs, insulated connections, accessible power removal, and cable strain relief.

### 5. Software Requirements Specification (SRS)

**5.1 Definitions:** EMG = electromyography; ADC = analog-to-digital converter; ISR = interrupt service routine; SPI = serial peripheral interface; FPS = frames per second; MVP = minimum viable product. All numerical values below are proposed acceptance targets.

**5.2 Functionality and validation**

| ID | Requirement | Validation method |
| --- | --- | --- |
| SRS-01 | The firmware shall acquire the EMG envelope at a mean rate of 1,000 samples/s ±1% over 10 seconds while the game and audio are active, with no acquisition-buffer overflow. | Probe a sample-completion marker using a logic analyzer; compare sample counts and overflow counters. |
| SRS-02 | Calibration shall collect 3 seconds relaxed and 3 seconds comfortable contraction, store both references, and reject an insufficient separation using a documented noise-based criterion. | Apply separated and near-equal synthetic levels; confirm valid/invalid outcomes and the on-screen instructions. |
| SRS-03 | For 20 representative step changes at the analog input, at least 19 shall produce the corresponding visible movement within 150 ms, including filtering and display delay. | Use a safe synthetic envelope source and synchronized input/frame markers or video; retain the latency measurements. |
| SRS-04 | During a 60-second relaxed-user trial after calibration, the aircraft position shall remain within ±5% of screen width around its relaxed position for at least 95% of recorded updates. | Record normalized activation and commanded position locally during characterization; calculate the proportion and document electrode setup. |
| SRS-05 | The game shall execute logic at 50 Hz ±5% and refresh visible moving objects at at least 20 FPS during a 60-second test with eight enemies, sixteen bullets, and audio events. | Measure game/frame markers and deadline counters under the defined load. |
| SRS-06 | A shot shall increase score only after hitting an enemy; a player collision shall remove one life and grant 1 second of invulnerability; zero lives shall enter GAME_OVER. | Run scripted collision cases, including repeated overlap and restart; record expected and observed states. |
| SRS-07 | A debounced short press shall generate one start/pause/resume/restart action within 100 ms of release; a hold of at least 2 seconds shall request calibration without also generating a short-press action. | Test 20 presses, contact bounce, and 10 long holds; inspect state transitions. |
| SRS-08 | The integrated device shall run a 10-minute session without reset, memory corruption, or acquisition-buffer overflow; hit and game-over tones shall begin within 100 ms of their events without stopping acquisition. | Perform a recorded soak test with event and error counters and simultaneous timing capture. |

**Test approach:** develop sensor-independent game tests using fixed activation values first, then synthetic analog input, then live muscle input. A button-based debug mode may help integration, but the demonstrated control must use EMG. A rail-stuck signal or sustained clipping will trigger a warning and pause; a disconnected electrode cannot always be identified reliably from the envelope alone and will not be claimed as a diagnostic capability.

### 6. Hardware Requirements Specification (HRS)

**6.1 Definitions:** TFT = thin-film-transistor LCD; GPIO = general-purpose input/output; PWM = pulse-width modulation; regulated rails = the supply voltages required by the selected modules.

**6.2 Functionality and validation**

| ID | Requirement | Validation method |
| --- | --- | --- |
| HRS-01 | One analog surface-EMG module and one physical pushbutton shall provide two independent input devices. The sensor shall expose a conditioned envelope suitable for the selected ADC. | Inspect wiring and module documentation; demonstrate independent button operation and relaxed/contraction envelope changes. |
| HRS-02 | The EMG-to-ADC interface shall remain within the selected MCU's recommended analog input range during the tested startup, relaxed, contraction, and clipping conditions. | With no person connected, scope the sensor/interface output and verify any attenuation/protection against component documentation before connection. |
| HRS-03 | A color TFT of at least 128 × 160 pixels shall be driven through a physical SPI peripheral and display the aircraft, enemies, bullets, score, and remaining lives. | Verify controller/module identity, capture SPI transactions, and photograph a full gameplay scene. |
| HRS-04 | A separate buzzer shall generate at least two distinguishable event tones with measured frequencies within ±5% of their configured values. | Scope timer/driver output and demonstrate hit and game-over sounds. |
| HRS-05 | Each regulated rail shall remain within all connected devices' specified operating ranges during startup and the maximum tested display/audio load, with no brownout reset. | Measure DC level and switching excursions; record peak load and supply ratings. |
| HRS-06 | During body-connected operation the entire assembly shall use a standalone protected power bank with no charger, computer USB, grounded scope, programmer, or other mains-connected conductive link attached. | Review the complete wiring and perform a pre-demo connection check; conduct instrumented electrical tests using synthetic input with the person disconnected. |
| HRS-07 | The secured console shall fit within a target 200 × 150 × 100 mm envelope, cover exposed conductors, and provide strain relief so a gentle cable pull does not disconnect the sensor or board. | Measure the assembly, visually inspect insulation, and perform a documented gentle pull check. |
| HRS-08 | The complete device shall operate from its selected power bank for at least 30 minutes without loss of power, including at low gameplay current. | Run a timed session and verify that any power-bank automatic shutoff does not interrupt operation. |

The body-contact design will be reviewed with the teaching team before live testing. Only documented surface electrodes and the sensor's intended placement will be used. Battery operation is an integration constraint, not a claim of medical electrical certification. No raw-cell Li-ion/LiPo battery is planned.

### 7. Bill of Materials (BOM)

The following is a procurement plan. Prices are **planning allowances, not supplier quotes**. Confirm lab stock first, then exact SKUs, module documentation, compatibility, shipping, and the course ordering process. Do not purchase until the project and order are approved.

| Component | Qty | Candidate / selection criteria | Purpose | Allowance (USD) |
| --- | --- | --- | --- | ---: |
| MCU development board | 1 | STM32F411RE board; teaching-team approval and lab availability required | Acquisition and complete game execution | 0 if supplied; otherwise re-budget |
| Analog EMG module | 1 | MyoWare 2.0-class envelope-output sensor; exact SKU TBD | Muscle activity input | 45 |
| Electrodes and required sensor accessories | 1 set | Compatible disposable surface electrodes and any required cable/adapter | Reliable skin interface | 20 |
| SPI color TFT LCD | 1 | Approximately 1.8-inch, 128 × 160, ST7735-family; documented logic/supply compatibility | Main game output | 20 |
| Passive buzzer and driver parts | 1 set | Piezo, transistor and resistors as required | Audio output | 5 |
| Pushbutton and passives | 1 set | Momentary switch, pull-up/decoupling parts | Menu and calibration input | 3 |
| Protected USB power bank and cable | 1 | Existing unit preferred; verify low-load behavior | Standalone power | 15 |
| Prototype board, connectors and wire | 1 set | Lab stock preferred | Secure electrical assembly | 10 |
| Enclosure and strain relief | 1 set | Prototype plate or fabricated case | Mechanical integration | 10 |
| Contingency | — | Price/accessory changes | Procurement reserve | 15 |
| **Planning total** | | **Assumes lab-supplied MCU board; excludes unquoted shipping/tax** | | **143** |

**Course BOM Google Sheet:** TBD — copy and complete the course-provided BOM sheet and insert its shareable link before submission. This repository table does not replace that requirement. If the documented sensor/accessory combination or board cost exceeds the allowance, revise the BOM with the Account Manager before ordering.

### 8. Final Demo Goals

The device will be demonstrated at a tabletop station. A participant wears the sensor on the forearm and performs comfortable contractions. No outdoor space, network connection, or computer display is required during play.

**Demo sequence**

1. Show the completed enclosure and explain the analog input, SPI display, button, and buzzer.
2. Confirm standalone power and disconnect all computer/debug/instrument connections before electrode attachment.
3. Calibrate relaxed and comfortable-contraction references using on-screen prompts.
4. Move the aircraft across the screen using muscle activation; demonstrate automatic firing, enemy hits, score, lives, and sound.
5. Demonstrate pause/resume, game over, restart, and recalibration.
6. Present previously recorded timing captures and requirement-validation results separately from the body-connected demo.

**MVP scope:** calibrated EMG movement, a moving enemy, automatic bullet generation, collision and score/life handling, functional button, LCD and buzzer on one integrated firmware image. **Final scope:** stable full game, repeatable calibration, secured enclosure, validation evidence, and a documented demonstration video.

**Risks and fallback decisions**

| Risk | Mitigation / decision |
| --- | --- |
| Electrode motion, user variability, or noisy envelope | Characterize early; secure the sensor/cable; recalibrate per user; tune smoothing using measured delay. |
| Display traffic disrupts sampling | Keep rendering outside ISRs; use small dirty rectangles/tile buffers; measure deadlines; simplify art before lowering acquisition quality. |
| Single-channel control feels tiring | Use comfortable reference contraction, bounded movement, and breaks; tune position mapping rather than requiring maximum force. |
| Sensor or display unavailable/over budget | Review lab inventory and documented substitutes before ordering; update the pin map, BOM, and requirements when changing hardware. |
| Power bank turns off at light load | Test the actual unit early and choose a suitable protected unit if necessary. |
| Scope expansion | Keep wireless, machine learning, multiplayer, custom PCB, and a second EMG channel outside the core deliverable. |

### 9. Sprint Planning

Dates below follow the supplied Fall 2026 manual; check the live course schedule for changes. Final demo/report dates are not specified here because they must be taken from that schedule.

| Milestone | Planned work and effort | Ownership | Definition of done / evidence |
| --- | --- | --- | --- |
| Proposal presentation materials — Oct 25, 2026, 11:59 PM EDT | Confirm scope, complete identities, physical drawings, BOM sheet, and presentation; approximately 3–4 hours/member | All | All nine proposal sections reviewed; slides prepared; unresolved selections clearly labeled. |
| Concept/parts meeting — before Nov 6, 2026, 11:59 PM EST | Approve board and body-connected power setup; inspect stock and exact parts; approximately 3–5 hours/member | A: sensor; B: display; C: power/mechanics | Compatible parts selected, pin map drafted, ordering plan approved. |
| Sprint #1 — Nov 13, 2026, 11:59 PM EST | A: acquisition/calibration (6–8 h); B: SPI driver and sprite prototype (6–8 h); C: scheduler/button/buzzer (6–8 h) | A/B/C; cross-review together | Separate peripherals run and first integration works; verify HRS-02 with synthetic input and SRS-01 with timing evidence. |
| Procurement cutoff — Nov 16, 2026 | Confirm missing parts and backups before course cutoff; approximately 1 h/member | All | No critical unplaced orders; document substitutions. |
| Sprint #2 / MVP — Nov 20, 2026 | A: tune filter and collect response data (6–8 h); B: enemies/bullets/collision/score (6–8 h); C: integrate power/enclosure/audio (6–8 h) | All, led by respective owners | One firmware image supports complete basic gameplay with live EMG; verify at least HRS-03 and SRS-03 and retain MVP evidence. |
| Final integration — course date TBD | Stress tests, enclosure, control refinement, requirement evaluation; approximately 6–8 h/member | All | Complete core features; at least three SRS and three HRS validated with evidence; disclose any missed targets. |
| Final demo/report — course date TBD | Record video of at most 5 minutes, photos, results, references and reflection; approximately 3–5 h/member | All | Demonstrable standalone product and complete README/GitHub Pages report. |

Each sprint review will preserve the previous plan, record actual time and changes, link commits/photos/captures, validate at least one hardware and one software requirement, and list next tasks with an owner, estimated effort, and definition of done. Named assignments will replace A/B/C after the team agrees.

**Proposal completion items**

- [ ] Team confirms project title/name and fills in all three member identities.
- [ ] Teaching team confirms MCU selection and body-connected power/testing plan.
- [ ] Team checks the preliminary dimensioned sketch against actual module dimensions before fabrication.
- [ ] Exact sensor/display/accessory SKUs, stock, and quoted total are confirmed.
- [ ] Completed course BOM spreadsheet is linked.
- [ ] Team reviews acceptance targets and presentation/submission requirements.

## Sprint Review #1

### Last week's progress

Not yet reported. Add dated commits, photos, measurements, and actual effort.

### Current state of project

Proposal-stage design. Hardware and firmware performance remain unverified.

### Next week's plan

Use the agreed Sprint #1 tasks above, replacing role labels with team member names. Preserve the reviewed plan and record subsequent changes separately.

## Sprint Review #2

### Last week's progress

To be completed at the sprint review; include at least one HRS and one SRS validation.

### Current state of project

To be reported from actual integration results.

### Next week's plan

To be agreed at the review, with task owners, estimates, and definitions of done.

## MVP Demo

To be completed with the actual hardware block diagram, firmware explanation, demo evidence, SRS/HRS status, remaining risks, and questions for the teaching team. No completed MVP is claimed at proposal stage.

## Final Report

### 1. Video

TBD — accessible final demonstration video, at most 5 minutes.

### 2. Images

TBD — exterior, interior, sensor placement, and working game photographs.

### 3. Results

#### 3.1 Software Requirements Specification (SRS) Results

| IDs | Status | Required evidence |
| --- | --- | --- |
| SRS-01–SRS-08 | Not tested | Timing captures, calibration/control trials, collision cases, and soak-test logs; expand to one row per requirement in the final report. |

#### 3.2 Hardware Requirements Specification (HRS) Results

| IDs | Status | Required evidence |
| --- | --- | --- |
| HRS-01–HRS-08 | Not tested | Wiring photos, interface/rail measurements, SPI/audio captures, enclosure and power tests; expand to one row per requirement in the final report. |

### 4. Conclusion

TBD — reflect on the measured results, individual contributions, integration challenges, design changes, and future work. Explain any missed requirement rather than presenting targets as achieved.

## References and Development Practice

- ESE5190 Fall 2026 Final Project Manual, supplied course PDF: project requirements, proposal structure, restrictions, deliverables, dates, and budget.
- Official template: https://github.com/upenn-embedded/final-project-skeleton
- Course resources: https://github.com/upenn-embedded/bare-metal-resources
- Add the exact MCU reference manual, EMG module documentation, TFT controller/module datasheets, and any reused course-library references once components are selected.

The course manual requires team-written firmware and states that AI tools must not write final-project firmware. This change is proposal/design documentation only. Team members will write and understand the firmware themselves and review this proposed design against actual hardware. Any external library used will be cited and explained in the final report appendix as required by the manual.
