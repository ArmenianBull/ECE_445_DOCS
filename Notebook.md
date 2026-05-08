Areg Gevorgyan - ECE 445 Lab Notebook

[[TOC]]

# Week of 2/23: Project Handoff & Architecture Redesign

Date: 2026-02-20 to 2026-02-27

Objectives: Receive project handoff, identify flaws in the previous prototype, and draft the formal Design Document outlining new power, control, and lighting architectures.

Record of Work

Project Handoff (2/20): Met with Prof. John Hart and the previous semester's group. Reviewed their cylindrical root camera. Identified two critical bottlenecks: resolution is capped at an unusable 150 DPI, and the current LED setup causes severe reflective glare on the conical mirror.

Control System Overhaul: Decided to eliminate the bulky Raspberry Pi from the previous design. We will transition to a single STM32N6 microcontroller to handle motor PWM, control logic, and image data. The STM32N6 was selected for its integrated USB 2.0 interface and 4.2 MB RAM, allowing on-chip image processing.

Power Subsystem Design: Mapped out the step-down logic for a portable 12V 7AH Li-ion battery supply:

12V -> 5V: Implemented a switching regulator (LM2596) to handle the higher current draw of the 5MP camera, encoder, and LED ring efficiently.

5V -> 3.3V: Implemented a linear regulator (LM1117 LDO) to supply the STM32, as the voltage drop and current requirements are minimal.

![](power_subsystem_schematic.png)

Lighting & Glare Mitigation: Investigated lighting hardware to resolve mirror glare. Selected a diffused LED ring. Designed a physical glare mitigation cone (baffle) to sit between the LED ring and the mirror to block the direct light path into the camera lens.

Image to cite: Screenshot Figure 5: Schematic view of glare mitigation setup from the Design Document.

![](glare_mitigation_diagram.png)

Debugging & Analysis

Problem: Previous design left the PCB, battery, and motor exposed to soil and moisture, making it unviable for actual agricultural use.

Analysis: Field environments require IP-rated enclosures.

Proposed Solution: Drafted plans for a weatherproof "endcap." This stationary housing will contain the STM32, regulators, and battery, ensuring sensitive electronics remain protected while the shuttle translates down the tube.

Next Steps

Submit the Design Document, finalize the parts order, and acquire the STM32N6 development board to begin testing the USB 2.0 camera interface.

# Week of 3/2: Design Review & Breadboard Prototyping

Date: 2026-03-02 to 2026-03-09

Objectives: Complete the Design Review with our TA, establish requirements for the upcoming breadboard demo, and verify bidirectional, variable-speed motor control using an STM32 development board.

Record of Work

Design Review (3/2): Met with our TA to go over the Design Document. Established that our primary goal for next week's breadboard demo is to demonstrate the STM32 successfully driving a motor with speed and direction control.

Hardware Pivot (MCU): While our final design specifies the STM32N6 series, we needed a platform for immediate prototyping. I sourced an STM32H753ZI Nucleo development board that I had laying around the lab to serve as our testbench.

Motor Control Setup: Found a standard 2-wire DC motor to use as a stand-in for our final planetary gear motor. I breadboarded the motor with an L298N H-bridge motor driver, wiring the STM32's GPIO and timer pins to the L298N's logic inputs.

Programming & PWM Generation: * Configured the STM32 hardware timers to generate a Pulse Width Modulation (PWM) signal.

Routed the PWM output to the L298N's EN (Enable) pin to control the motor's speed.

Configured two standard GPIO pins to output high/low signals to the L298N's IN1 and IN2 pins to control the motor's rotational direction.
![](/CODE/init_motor_test.c)

![](/CODE/init_motor_test_helper.c)


![](motor.MOV)

Debugging & Analysis

Problem: Before connecting the inductive load (the motor), I needed to verify that the STM32's PWM output was stable and correctly mapped to the intended duty cycles to prevent stuttering or H-bridge damage.

Analysis: I hooked the designated PWM output pin on the Nucleo board to an oscilloscope. I ran a test script varying the duty cycle from ~5% to 100%.

Results & Solution: The oscilloscope verified the max/min voltages, rise times, and signal stability across the full duty cycle range (This successfully fulfills Requirement 5 of our R&V table). After verifying the clean signal, I connected the L298N and motor. The motor successfully spun in both directions at variable speeds without issue.

Next Steps

For next week's session, I plan to swap the standard DC motor with our actual 12 RPM Planetary Gear Motor and begin interfacing with its rotary encoder to test position tracking.

# Week of 3/9: USB Camera Interface & Architecture Pivot

Date: 2026-03-09 to 2026-03-16

Objectives: Interface a USB 2.0 camera directly with the STM32H753ZI Nucleo board to capture and buffer image data on-chip.

Record of Work

USB Host Configuration: Wired a USB breakout to the Nucleo board's USB OTG FS pins. Configured the STM32 hardware in STM32CubeIDE to act as a USB Host.

CherryUSB Integration: The standard STM32 HAL USB host libraries do not have native or robust support for UVC (USB Video Class) devices. To bypass this, I attempted to integrate CherryUSB, a lightweight, bare-metal USB host/device stack designed for embedded systems.

Implementation Attempt: Ported the CherryUSB stack into our STM32CubeIDE project. Configured the USB host controller driver (HCD) and attempted to initialize the camera to read standard UVC descriptors and set up an isochronous transfer endpoint for video streaming.

[link](https://github.com/cherry-embedded/CherryUSB)

Debugging & Analysis

Problem: Failed to establish a functional video stream. The MCU could detect the USB device connection, but native UVC host drivers are not available for STM32.

Analysis: Spent the week debugging USB enumeration and descriptor parsing. A webcam requires a full UVC host driver to negotiate frame sizes and stream MJPEG or YUYV frames. Writing a custom UVC driver from scratch or heavily modifying CherryUSB to support continuous video streaming exceeds our time constraints and memory bandwidth limits.

Proposed Solution : Native UVC on the STM32 is a dead end for our timeline. We are pivoting the architecture. We will reintroduce a Raspberry Pi Zero to act strictly as a translation layer. The Pi Zero has native Linux UVC drivers and can easily handle the camera interface and image stitching. The STM32 will remain the primary control unit, handling the deterministic motor control, encoder feedback, and signaling the Pi when to capture an image.

Next Steps

Update the system block diagram to include the Raspberry Pi Zero as the imaging translation layer. Test basic UVC image capture on the Pi Zero and establish a GPIO communication protocol between the STM32 and the Pi.

# Week of 3/23: Alternative Hardware Research (UART Camera & Diffused LED)

Date: 2026-03-23 to 2026-03-30

Objectives: Research alternative camera and lighting hardware to potentially eliminate the need for the Raspberry Pi Zero workaround and resolve mirror glare.

Record of Work

Alternative Camera Research: Investigated alternatives to UVC webcams that would natively interface with the STM32. Discovered the Spinel SC30MPA UART Camera. This module outputs pre-compressed JPEG frames directly over a standard serial UART connection. Ordered the module for testing.

[link](https://www.spinelelectronics.com/product/sc30mpa/)

Lighting Hardware Sourcing: Researched commercial off-the-shelf continuous lighting options that fit within the 2-inch diameter constraints of our acrylic tube. Ordered a 60mm "Cotton Light" LED Halo Ring originally intended for automotive headlights. The "cotton" designation indicates a continuous, thick phosphor/silicone diffuser over the LEDs, which is exactly what we need to minimize sharp point-light reflections on the conical mirror.

[link](https://www.amazon.com/EverBright-Cotton-Lights-Circle-Headlight/dp/B07WHY1DWM/ref=sr_1_3?crid=3LQ9219R6GD4D&dib=eyJ2IjoiMSJ9.RD-h8OQu0rK-r4pXfC86jIFmUEmZNMSms3x3obi-JcvedIIMYY_DtmfPi4W6KoluWKLyS_r7cc4-0EZJAOmzrYM7eVTTpJ_N6o60JljISc3m40CQjLrcvw0sST4sZAzu9vT_asUrEmVkJTtQCe-HCTdOa_bYsHCMZSE_L8l571rfceLCoTSY4B9rOZg8sX2lEJtAMhkWEJ_9P-SLkPrfYcIlTXBMpPatXXsM_O4jiy0NPOjAGBq9p70_yMkFzCSksWWDjnbhpdvcd_P59uBOjEOkxheVfNTKKP9SU2TUJvA.yWlp3VgdRvQlQJ-yAnD3oz83urmG4mzZ73wxsu3sjKI&dib_tag=se&keywords=round%2Bled%2B60mm%2Bcar&qid=1778176252&sprefix=round%2Bled%2B60mm%2Bca%2Caps%2C182&sr=8-3&th=1)

Debugging & Analysis

Problem: While adding the Raspberry Pi Zero solves the USB driver issue, it introduces significant power overhead, increases boot time, and complicates the system architecture.

Analysis: If we use a UART camera, we can completely bypass the STM32 USB host bottleneck. 

Proposed Solution: Once the Spinel SC30MPA arrives, evaluate its image quality against our 300+ DPI requirement. If the JPEG compression artifacts are minimal and the UART transfer speed is sufficient, we will discard the Raspberry Pi Zero plan and revert to the single-MCU architecture outlined in our original Design Document.

Next Steps

Wait for the Spinel UART camera and the 60mm LED ring to arrive. Begin calculating the required baud rates to transmit 3MP/5MP JPEG frames over UART within our target descent time (under 4 minutes).

# Week of 3/30: Progress Demo Preparation & Imaging Pipeline

Date: 2026-03-30 to 2026-04-06

Objectives: Prepare the progress demo for our TA. Demonstrate the full imaging and communication pipeline: capturing an image with a USB camera via the Raspberry Pi Zero, transmitting it over UART to the STM32, and relaying it from the STM32 to a laptop.

Record of Work

Raspberry Pi Zero Setup: Configured the Pi Zero to interface with the standard USB webcam (UVC) we plan to use as our fallback. Wrote a Python script utilizing subprocess and fswebcam to capture an image at 640x480 resolution, compress it to a JPEG at 50% quality, and output it.

UART Data Serialization: Configured the Pi's hardware UART (/dev/serial0) to operate at 115200 baud. Wrote logic to send an 8-byte synchronization header (IMGSTART) followed by a 4-byte integer representing the total image size. The script then chunks the compressed JPEG data into 1024-byte packets and writes them to the UART port.

![](/CODE/pi->stm.py)

STM32 UART Configuration: Set up the STM32 Nucleo board using STM32CubeIDE.

Configured the STM32 UART to receive the incoming byte stream from the Pi Zero at 115200 baud.

Wired the Pi's UART TX/RX pins to the corresponding STM32 pins (shared common ground). Both operate at 3.3V logic levels.

USB Passthrough to Laptop: Configured the STM32 to act as a USB Virtual COM port (CDC class) so it could pass the received UART payload directly to my laptop over the connected USB cable.

![](pi->stm->pc.MOV)

Debugging & Analysis

Problem: During initial testing, the laptop received corrupted image data. The image reconstruction failed.

Analysis: Standard polling or interrupt-based UART reception on the STM32 was too slow to handle the continuous stream of 1024-byte chunks of JPEG bytes coming from the Pi Zero at 115200 baud. The CPU was getting bottlenecked, leading to buffer overruns and dropped packets.

Proposed Solution: Implemented UART with DMA (Direct Memory Access) on the STM32. DMA handles the high-speed data transfer from the UART peripheral directly to the memory buffer without CPU intervention. After implementing DMA and verifying that the IMGSTART sync word was being properly caught by the STM32, the UART connection worked perfectly. The STM32 reliably relayed the full image payload to the laptop, and the JPEG opened successfully.

Next Steps

Complete the progress demo for the TA. Following the demo, focus on integrating the motor encoder feedback so we can trigger the Raspberry Pi to take photos at precise distance intervals.
# Week of 4/13: Mock Demo & Final Architecture Pivot

Date: 2026-04-13 to 2026-04-20

Objectives: Execute the mock demo testing the UART camera pipeline and motor control simultaneously. Evaluate Spinel SC30MPA image quality and overall system stability.

Record of Work

Progress Demo Completion: Started the week by successfully completing our progress demo, verifying the Pi-to-STM32 SPI relay.

UART Camera Integration: Received the Spinel SC30MPA UART camera. Wired it to the STM32 and configured the STM32 UART with DMA to request and receive the pre-compressed JPEG frames.

Mock Demo Preparation: Set up the full hardware assembly in the lab. The goal was to run the STM32 autonomously—driving the motor via the H-bridge, reading encoder feedback to track distance, and requesting images from the UART camera at specific intervals.

Debugging & Analysis

Problem: During the mock demo, the system proved highly unstable. The STM32 struggled to juggle the UART DMA transfers from the camera while simultaneously running the motor, and I think that ownt improve when we have encoder values it has to track also. This bottleneck led to dropped bytes and corrupted image files.

Problem: When a JPEG frame did successfully transmit, the visual quality was bad. The Spinel SC30MPA's onboard hardware compression heavily degraded high-frequency details.

Proposed Solution: The mock demo confirmed that the single-MCU architecture with a UART camera is unviable. We are officially pivoting back to a split, dual-board architecture. A Raspberry Pi will be used to host a high-quality USB webcam, handling all image capture, processing, and local storage natively. The PCB with the STM32 will be completely decoupled from imaging data as it will be managing the H-bridge and tracking encoder distance.

Next Steps

Decouple the image logic from the STM32 codebase. Establish a simple 1-wire GPIO trigger between the STM32 and the Raspberry Pi so the STM32 can signal the Pi exactly when to snap an image based on the motor's position.

# Week of 4/20: Final Hardware Integration & Remote Data Pipeline

Date: 2026-04-20 to 2026-04-28

Objectives: Integrate the finalized dual-board architecture with the mechanical assembly at the soybean lab. Verify motor encoder tracking, GPIO synchronization between the STM32 and Raspberry Pi, and the remote data retrieval pipeline.

Record of Work

Physical Assembly Integration: Relocated testing to the soybean lab to deploy our control system onto the actual mechanical hardware (the tube, rack and pinion, and motor assembly).

GPIO Handshake Implementation: Implemented a two-way GPIO handshake to synchronize the split architecture.

Start Sequence: The Pi kicks off the entire process by asserting a designated GPIO pin high, signaling the STM32 to wake up and begin driving the motor downwards.

Capture Trigger: As the STM32 drives the motor, it continuously counts the quadrature pulses from the motor's rotary encoder to calculate the shuttle's physical depth. Every time a specific pulse threshold is reached (corresponding to our desired image overlap interval), the STM32 pulses a return GPIO line back to the Pi.

Image Processing: Upon receiving the interrupt pulse, the Pi triggers the UVC camera to snap an image and caches it locally. Theb when its odne taking lal the pictures it stiches them together and outputs as one image.

Remote Retrieval Pipeline: To make the device truly field-ready without needing to physically extract the SD card, I configured a Tailscale VPN instance on the Pi. I can now SSH into the system remotely from my laptop. Once the Pi finishes its processing run, I use a simple scp command to pull the images over the Tailscale network.

![](Final_vid.mp4)

![](/CODE/final_motor_code.c)

![](/CODE/final_pi_code.py)


Debugging & Analysis

Problem: One day before our demo we accidently bridged 2 pins on the pi (5v supply and ground) which destroyed our 5V regulator and sent 10V to the pi which then sent 10V to our camera, instantly destroying it.

Solution & Result: We remade our PCB night before and did the demo with no camera because we had videos of it working previously.

Next Steps

Project complete. Finalize documentation for the final paper and prepare for the final presentation.