# FreeRTOS Sensor Monitoring and Control Prototype

A FreeRTOS-based sensor monitoring and control prototype developed on Ubuntu using the POSIX/Linux port of FreeRTOS.

This project was built to demonstrate embedded software structure and RTOS concepts in a simulated environment before porting to real hardware. It includes periodic sensor acquisition, queue-based inter-task communication, mutex-protected logging, semaphore-based event handling, software timer diagnostics, and health monitoring with fault detection.

## Project Goal

The goal of this project is to implement a small but structured real-time application that reflects common embedded and RTOS design patterns.

The system simulates a sensor-driven monitoring pipeline with:
- periodic signal generation
- signal filtering
- threshold-based state classification
- event-driven control behavior
- task liveness supervision

## Current Features

- FreeRTOS task scheduling
- periodic sensor acquisition
- queue-based communication between tasks
- mutex-protected shared logging
- binary semaphore for simulated external events
- software timer for periodic diagnostics
- health-monitor task with heartbeat checks
- system states:
  - `NORMAL`
  - `WARNING`
  - `ALERT`
  - `FAULT`

## System Architecture

The application is organized into the following modules:

- `main.c`  
  Starts the application and scheduler

- `hooks.c`  
  Contains required FreeRTOS hook functions

- `app_config.h`  
  Contains configuration constants such as task periods, queue length, and thresholds

- `app_tasks.c`  
  Contains the RTOS tasks and their interactions

- `app_logging.c` / `app_logging.h`  
  Provides mutex-protected logging

- `app_state.c` / `app_state.h`  
  Stores and manages the global system state

## Tasks

### SensorTask
Generates simulated sensor values periodically and sends them to a queue.

### ProcessTask
Receives sensor data from the queue, applies simple filtering, and classifies the signal into system states.

### LoggerTask
Prints periodic system status including tick count, current state, and diagnostic timer count.

### EventTask
Simulates an external event and signals the control task using a binary semaphore.

### ControlTask
Waits for external events and reacts based on the current system state.

### HealthTask
Monitors heartbeat counters from the other tasks and the timer. If a monitored component stops updating, the system enters `FAULT`.

## RTOS Objects Used

### Queue
Used to transfer sensor data from `SensorTask` to `ProcessTask`.

### Mutex
Used to protect the shared logging interface so that multiple tasks do not write to the console at the same time.

### Binary Semaphore
Used to signal simulated external events from `EventTask` to `ControlTask`.

### Software Timer
Used for periodic diagnostic activity and timer heartbeat tracking.

## State Logic

The filtered sensor value determines the current system state:

- filtered value `< WARNING_THRESHOLD` → `NORMAL`
- filtered value `< ALERT_THRESHOLD` → `WARNING`
- filtered value `>= ALERT_THRESHOLD` → `ALERT`

If the health monitor detects that a task or timer stopped updating, the state changes to:

- `FAULT`

## Build Instructions

### Requirements
- Ubuntu Linux
- GCC
- Make
- FreeRTOS source tree available locally

### Build
From the project folder:

```bash
make clean
make
