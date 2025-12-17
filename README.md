# Portable Record Manager with Dynamic Locking Modules

## Overview

**By Maleyha Fatima**

This project implements a **portable record-based database manager** written in **C**, designed to explore **dynamic libraries**, **platform portability**, and **file locking strategies**. Developed for **CIS*3050 – Systems Programming**, the system supports both **whole-file locking** and **record (region) based locking**, selectable at runtime via dynamically loaded shared libraries.

By separating locking behavior into loadable modules, multiple instances of the program can use different synchronization strategies simultaneously, allowing direct comparison of locking granularity and behavior across platforms.

The system is fully portable and designed to compile and run on:
- **Linux**
- **macOS**

---

## Key Concepts Demonstrated

- Dynamic loading of shared libraries at runtime
- Platform-independent design using OS abstraction
- File-level vs region-level locking
- Safe concurrent access to a record-based database
- Cross-platform build systems and symbol management
- Clean resource management and graceful shutdown

---

## Features

- Runtime selection of locking strategy via shared libraries
- Support for both:
  - **Whole-file locking**
  - **Record (region) based locking**
- Safe concurrent access from multiple processes
- Portable implementation across Linux, and macOS
- Modular design with clear separation of concerns
- Interactive command-driven database interface

---

---

## Building the Project

### Linux / macOS

Build each lock module from its directory:

```
bash
cd srcLockRegion
make
cd ../srcLockFile
make
```
This will produce shared libraries in the lib/ directory.

Then build the main program:
`make Makefile.Linux`
or 
`make Makefile.Darwin`

## Running the Program

To run the record manager, provide:

* The locking module to load

* The database filename

* The sleep duration (in seconds) after acquiring each lock

Example
`./recordManager lib/libLockRegion.so mydata.db 3`


This command:

* Loads the region-based locking module

* Uses (or creates) mydata.db

* Sleeps for 3 seconds after each lock to allow concurrent testing

To use file-based locking:

`./recordManager lib/libLockFile.so mydata.db 3`