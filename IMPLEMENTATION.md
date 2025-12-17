# Implementation 
By Maleyha Fatima

This document describes the design decisions, API layout, and implementation strategies used in my two shared libraries for record-based locking and whole-file locking. Both implementations expose the same public API, allowing the main program (recordManager) to dynamically load either library at runtime without needing any compile-time changes.

### API Design Strategy

##### Choosing API Functions
| Function Name                                        | Purpose                                                         |
| ---------------------------------------------------- | --------------------------------------------------------------- |
| `rmOpenDb(RecordManager *db, char *name)`            | Open a database file and initialize the `RecordManager` struct. |
| `rmCloseDb(RecordManager *db)`                       | Close the database and clean up stored state.                   |
| `rmLockRecord(RecordManager *db, int recordIndex)`   | Acquire a lock (region or whole file).                          |
| `rmUnlockRecord(RecordManager *db, int recordIndex)` | Release the lock.                                               |

These match the function-pointer types provided in `recordManager.h`:

```typedef int  OS_C_DECL (*openRecordManagerFN)(RecordManager*, const char*);
typedef void OS_C_DECL (*closeRecordManagerFN)(RecordManager*);
typedef int  OS_C_DECL (*lockRecordFn)(RecordManager*, int);
typedef int  OS_C_DECL (*unlockRecordFn)(RecordManager*, int);
```

##### Why is this API design strong?
1. Uniform API across implementations
Both the “region-based” and “whole-file” locking strategies export the same functions with the same parameters.
This makes dynamic loading simple and predictable, avoiding special-case handling in the main program.

2. Compatible with dynamic linking requirements
An API with only four functions minimizes the number of symbols that need exporting and reduces room for error when resolving names via `dlsym()`.

3. Record index parameter is optional for whole-file locking
Even though whole-file locking does not use recordIndex, having identical function signatures simplifies the design and keeps the modules interchangeable.

4. Encapsulation of OS-level lock operations
Locking details (`fcntl()` vs `flock()`) are hidden from the rest of the system.
The main program only sees a “lock a record” abstraction, not the underlying mechanism.

### Region-Based Locking Implementation
This library uses POSIX `fcntl()` advisory record locks, which support fine-grained region locking.

##### Key design details

- Each record has a fixed length (`RECORD_DATA_LEN` = 12 bytes).

- A helper function `setupFlock()` configures the struct flock used in `fcntl()`.

- A record lock is converted to a byte offset:
```
offset = recordIndex * RECORD_DATA_LEN
```
- Locks are exclusive (`F_WRLCK`) because the assignment requires exclusive locking on Mac/Linux.

##### Locking strategy

- `rmLockRecord()`
Uses `fcntl(F_SETLKW)` to block until the lock becomes available.

- `rmUnlockRecord()`
Uses `fcntl(F_SETLK)` with `F_UNLCK` to release the same region.

##### Why this design is strong

- Correct use of POSIX record locking
`fcntl()` is the standard way to lock byte ranges.

- Granular locking allows concurrent operations on different records.

- The helper function eliminates repetitive setup logic and makes the code more readable.

### Whole-File Locking Implementation
This implementation uses `flock()`, which locks the entire file and is simpler than region locking.

##### Key design  details
- `recordIndex` is ignored intentionally; the signature remains unchanged for compatibility.

- The whole file is locked using:
```
flock(db->dataFD, LOCK_EX)
```

- Released using:
```
flock(db->dataFD, LOCK_UN)
```

#### Why `flock()` was chosen
- It is conceptually simpler and requires no struct flock.

- It is widely supported on Linux and macOS.

- It fits naturally with a whole-file locking strategy because flock() does not support region locking anyway.

##### Why this design is strong
- Very simple implementation with minimal system calls.

- Matches assignment requirement: Windows only supports exclusive locks, and while not implementing Windows here, the exclusive lock behavior remains consistent.

### Lock Wrapper Layer (Dynamic Module Loader)
This layer allows `recordManager` to load a locking library at runtime instead of compile-time.
This wrapper is responsible for:
- Locating the correct shared library (`.so` on Linux, `.dylib` on macOS).

- Loading it using `dlopen()`.

- Extracting each required function using `dlsym()`.

- Exposing simple wrapper functions to the rest of the program.

#### Module loading strategy
The wrapper checks whether the provided module name already has an extension:
```
const char *suffix = strrchr(lockModuleName, '.');
```
If not, it automatically appends the correct extension based on OS:
| OS Macro    | Extension |
| ----------- | --------- |
| `OS_LINUX`  | `.so`     |
| `OS_DARWIN` | `.dylib`  |

This makes the user interface very friendly:
```
./recordManager LockRegion database.db
```
will correctly load:
- `lib/libLockRegion.so` (Linux)
- `lib/libLockRegion.dylib` (macOS)

##### Strengths of this design
- Portable: Works correctly across Linux and macOS without changing program arguments.
- Flexible: User can specify the full file name (with suffix) or a base name.
- Safe: Errors from `dlopen()` include `dlerror()` messages for easy debugging.

#### Wrapper Functions
These functions hide the dynamic-loading details from the rest of the program:
| Wrapper Function  | Purpose                            |
| ----------------- | ---------------------------------- |
| `rmOpenDatabase`  | Load `rmOpenDb` and call it.       |
| `rmCloseDatabase` | Load `rmCloseDb` and call it.      |
| `rmRequestLock`   | Load `rmLockRecord` and call it.   |
| `rmReleaseLock`   | Load `rmUnlockRecord` and call it. |
These wrappers provide:
- Error checking (missing symbols).
- Uniform entry points for the application.
- A clean separation between the UI/logic and locking behavior.

### Shared Implementation Choices Between Both Libraries

##### Opening and closing the database

Both libraries implement identical logic:
- Open with: `open(name, O_RDWR | O_CREAT)`.
- Store both file descriptors and filename in the RecordManager struct.
- Always free duplicated strings and close file descriptors.

This provides consistent behavior regardless of which module is loaded.

##### Error Handling
Each system checks for failure and prints descriptive error message with `strerror(errno)`. This makes debugging significantly easier.

### Summary of Strengths in Overall Design
- Modular and interchangable locking libraries.

- Consistent interface keeps main program logic simple.
Correct system-level primitives (`fcntl` vs `flock`) chosen for the appropriate locking strategy.

- Clean separation of concerns:

- Main program manages records and commands.

- Libraries manage locking behavior.

- High maintainability:
Adding new locking strategies (Windows, read-locks, etc.) requires only creating another shared library with the same four exported functions.
