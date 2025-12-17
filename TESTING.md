# Testing Framework

This testing framework verifies correct operation of the **recordManager** system on **Linux, and macOS**.  
It tests:

- Dynamic library loading (`dlopen`)  
- Correct whole-file and region-level locking  
- Data consistency across competing processes  
- Ability to read, write, and exit in interactive mode  
- Correct sleep delays  
- Protection against race conditions  
---
**Note:** The `//` in the expected output code-blocks is to specify user entered commands.
Also feel free to use different sleep timings as I am using a default of 8 seconds in most tests.

---

## 1. Test Environment Setup

For either system, run the following command in your terminal:
```
// for linux
make -f Makefile.Linux
// or (for mac)
make -f Makefile.Darwin
```
Ensure the corresponding compilation finishes and library files are in the `lib` folder (either `.so` or `.dylib`).

---
## 2. Basic Load Tests
**Purpose:** Verify `dlopen()` loads the correct lock module.
**Terminal:** 
```
./recordManager lib/libLockRegion.so mydata.db 1
W 1 hello
X
```
**Expected Output:** 
```
Sleep time: 1
Enter commands, one per line
// W 1 hello
...sleeping for 1 seconds
Wrote record 1 : 'hello^@^@^@^@^@^@^@'
// X
```
**Repeat with:** 
```
./recordManager lib/libLockFile.so mydata.db 1
R 1
X
```
**Expected Output:** 
```
Sleep time: 1
Enter commands, one per line
// R 1
...sleeping for 1 seconds
Read  record 1 : 'hello^@^@^@^@^@^@^@'
// X
```

---

## 3. Single-Process Write/Read Tests

**Terminal Input:**
```
./recordManager lib/libLockFile.so mydata.db 1
W 5 HelloWorld
R 5
X
```
**Expected Output:**
```
Sleep time: 1
Enter commands, one per line
// W 5 HelloWorld
...sleeping for 1 seconds
Wrote record 5 : 'HelloWorld^@^@'
// R 5
...sleeping for 1 seconds
Read  record 5 : 'HelloWorld^@^@'
// X
```
--- 
## 4. Multi-Process Region-Locking Test (`libLockRegion.so`)
**Goal:** Ensure overlapping record locks block other processes.

**Terminal A:**
```
./recordManager lib/libLockRegion.so mydata.db 8
W 3 FIRSTWRITE
```

**Terminal B (simultaneous):**
```
./recordManager lib/libLockRegion.so mydata.db 1
W 3 SECONDWRITE 
```
**Expected Behavior:**
- Terminal B blocks until Terminal A releases record 3.
- Demonstrates proper POSIX byte-range locking.

---
## 5. Simultaneous Region Locks (Two Processes)
**Goal:** Tests that two processes using region locks can operate on different records simultaneously.

**Terminal A:**
```
./recordManager lib/libLockRegion.so mydata.db 8
W 0 AAAAAA
```
**Terminal B (Simontaniously):**
```
./recordManager lib/libLockRegion.so mydata.db 3
W 1 BBBBBB
```
**Expected Behavior:** 
- Terminal A locks record 0 only.
- Terminal B locks record 1 only.
- Both writes succeed without waiting.
- Database ends with correct values.

---
## 6. Multi-Process Whole-File Lock Test (`libLockFile.so`)

**Goal:** Verify whole-file locks block all other operations.

**Terminal A:**
```
./recordManager lib/libLockFile.so mydata.db 8
W 7 LOCKTESTA
```
**Terminal B (simultaneous):**
```
./recordManager lib/libLockFile.so mydata.db 1
R 7
```

**Expected Behavior:**

- Terminal B waits until Terminal A unlocks the file.
- Confirms exclusive whole-file lock behavior.

---
## 7. Whole-File Lock Blocks Region Locks

**Goal:** Tests cross-library interaction: whole-file lock must override region locks.

**Terminal A: (whole-file lock)** 
```
./recordManager lib/libLockFile.so mydata.db 8
W 0 WF-A
```
**Terminal B: (region lock)**
```
./recordManager lib/libLockRegion.so mydata.db 3
W 1 RL-B
```
**Expected Behavior:**
- Terminal A obtains flock(LOCK_EX) → entire file locked.
- Terminal B (using fcntl() region lock) blocks and waits.
- Terminal B's operation executes only after Terminal A’s lock releases.
- Ensures system behaves correctly under mixed locking strategies.

---

## 8. Cross-Library Interference Test
**Goal:** Tests cross-library interaction: when region lock goes first, it causes whole-file lock to wait as it whole-file requests the entire file.

**Terminal A (region lock):**
```
./recordManager lib/libLockRegion.so mydata.db 8
W 2 REGVAL
```
**Terminal B (whole-file lock):**
```
./recordManager lib/libLockFile.so mydata.db 1
R 2
```

**Expected Behavior:**

- Terminal B blocks until Terminal A releases the region lock.
- Demonstrates correct interaction between region and whole-file locking.

---

## 9. Race Condition & Consistency Test
Use either library.

**Terminal A:** `W 1 AAA`

**Terminal B (starts during Terminal A sleep):** `W 1 BBB`


**Expected Behavior:**

- Writes are serialized: first `AAA`, then `BBB`.
- No interleaving or corrupted data.

---
## 10. Switching Libraries with Same Database (Sequential)

**Goal:** Tests dynamic loading and API compatibility.
**Terminal A:**
```
./recordManager lib/libLockRegion.so mydata.db 1
W 0 REGION
X
```
**Terminal A (Restart with whole-file lock):**
```
./recordManager lib/libLockFile.so mydata.db 1
R 0
```
**Expected Behavior:**
- Data previously written using region-lock library is still readable.
- Confirms both libraries share correct record layout and API signatures.

---

## 11. Exit and Cleanup Test

**Terminal Input:** `X`
**Expected Behavior:** Program closes and returns to terminal.

---

## 12. Platform Coverage

**Linux:**

- `.so` modules (automatically appended by wrapper).
- `fcntl()` for region locks.
- `flock()` for whole-file locks.

**macOS:**

- `.dylib` modules (automatically appended by wrapper).  
- `fcntl()` for region locks.
- `flock()` for whole-file locks.  




