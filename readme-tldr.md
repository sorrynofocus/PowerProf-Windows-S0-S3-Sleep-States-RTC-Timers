# PowerProf: Windows Power States & RTC Wake Project

A compact C++ DLL plus reference test application for scheduling sleeps and timed wakes on Windows using RTC wake timers, with helpers for Wi‑Fi reconnect, sign‑on policy, logging/rotation, and light input simulation.

Back in 2003, I wrote an application that featured scheduling S3/S4 sleeps with RTC wake timers on Windows XP. For example, I'd let the application put the system to sleep when I left home, then it woke up when I returned back to work. I'd have all the applications ready for work and the system in full response at my ready. 

Over the years, I've revisited and refined the code to handle newer Windows versions, power states, and added features. This project packages that functionality into a reusable DLL with a test application. It took me about two months to revamp and document everything properly. So, now I am sharing all this with you. 

_Note:_ 

- This README document was created with the assistance of Chat Gippity 4o and Microsoft Copilot.
- All commenting artifacts are included. I believe a good developer or a person who tinkers with technology leaves breadcrumbs for others to follow.

This readme TL;DR assumes you know a bit about RTC wake timers, Windows power states (S3, S4, Modern Standby), and C++ development with Visual Studio.

---

## Build:
Projects `.\ConverToDLL\powerprof` and `.\ConverToDLL\powerprof-test-app` are the ones that can be built. 

* `.\ConverToDLL\powerprof` - This is the dynamic link library. Building a `release` is used for `production`, `debug` is for `testing`.
* `.\ConverToDLL\powerprof-test-app` - This is the test application that _consumes_ `.\ConverToDLL\powerprof` dynamic link library.


### Building with make

 Install make: 
 1. https://gnuwin32.sourceforge.net/packages/make.htm
 2. Choose complete setup package installer.
 3. Add `C:\Program Files (x86)\GnuWin32\bin` to PATH
 4. Open dev tools prompt `C:\Program Files\Microsoft Visual Studio\2022\Enterprise\Common7\Tools\VsDevCmd.bat`

 Usage examples:
```
   make release			     # Build x64-Release (default)
   make build				  # Build x64-Release (default)
   make debug				# Build x64-Debug
   make clean				  # Remove intermediate & output files for current CONFIG/PLATFORM. For a full clean do:
   make clean CONFIG=Release PLATFORM=x64 && make clean CONFIG=Debug PLATFORM=x64
   make -n delcache     #dry-run clean
```   

#### Versioning
Semantec versioning is defined the following files, in each project: 
`.\ConverToDLL\powerprof\Version\CustomProductVersionInfo.ver`
`.\ConverToDLL\powerprof-test-app\Version\CustomProductVersionInfo.ver`

At the time of this writing, there's no automation in the solution or project to increment the version. This must be done manually. 


---


## PowerProf DLL Documentation

This document details the complete API of the `powerprof` dynamic link library (DLL), including a description, example usage, additional notes, and detailed application flow using the example command:

```
powerprof-test-app.exe --mode=s3 2025-05-24_00:15 2025-05-24_00:20
```

---

### Flow

#### `Typical flow (using example application):`

```
+--------------------------+
|      Application Start        |
+------------+-------------+
             |
             v
+--------------------------+
|       InitLogging()             |
+------------+-------------+
             |
             v
+--------------------------+
|      Argument Parsing      |
|       (ParseModeCmd)      |
+------------+-------------+
             |
             v
+------------------------------+
| GetSupportedPowerStates()|
+------------+----------------+
             |
             v
+----------------------------+
|   Check Power Support      |
| (S3, S4, Modern Standby)  |
+------------+---------------+
             |
             v
+--------------------------+
|   SetWakeTimerStatus()   |
+------------+-------------+
             |
             v
+-----------------------------+
| ScheduleSleepThenWake()  |
+------------+----------------+
             |
             v
+-------------------------------+
|        Sleep (S3)                        |
| (Scheduled by SYSTEMTIME) |
+------------+-----------------+
             |
             v
+--------------------------+
|        Wake Up                   |
+------------+-------------+
             |
             v
+--------------------------+
|      ReconnectWiFi()         |
+------------+-------------+
             |
             v
+--------------------------+
|      Logging Completion  |
|          (LogInfo)                 |
+--------------------------+
             |
             v
+--------------------------+
|        Application              |
|          End                        |
+--------------------------+
```



---

### Initialization Functions

#### `InitLogging`

Initializes the logging system with a specified log file.

```cpp
powerprof::InitLogging(L"logfile.log");
```

#### `SetLogRotationSize`

Sets the maximum log file size before rotation occurs.

```cpp
powerprof::SetLogRotationSize(10); // 10 MB
```

#### `SetMaxArchivedLogs`

Sets the maximum number of archived log files.

```cpp
powerprof::SetMaxArchivedLogs(5);
```

#### `EnableConsole`

Enables or disables logging output to the console.

```cpp
powerprof::Logger::Instance().EnableConsole(false);
```

---

### Power Management Functions

#### `ScheduleSleepThenWake`

Schedules system sleep and wake-up times.

```cpp
SYSTEMTIME sleepTime, wakeTime; // Initialize these with valid times.
bool success = powerprof::ScheduleSleepThenWake(sleepTime, wakeTime);
```

#### `EnsureHibernateEnabled`

Enables or disables hibernate.

```cpp
powerprof::EnsureHibernateEnabled(true);
```

#### `GetSupportedPowerStates`

Retrieves supported power states.

```cpp
auto states = powerprof::GetSupportedPowerStates();
```

#### `CheckHibernateSupport`

Checks if hibernate mode (S4) is supported.

```cpp
bool supported = powerprof::CheckHibernateSupport();
```

---

### Sign-On Management Functions

#### `SetSignOnOption`

Configures whether the system requires sign-on after waking.

```cpp
powerprof::SetSignOnOption(true, 1); // Enable for AC (plugged-in)
```

#### `GetSignOnOption`

Retrieves the current sign-on configuration.

```cpp
int state = powerprof::GetSignOnOption(2); // Check both AC and DC
```

---

### Wi-Fi Management Functions

#### `GetCurrentWiFiSSID`

Retrieves the current connected Wi-Fi SSID.

```cpp
auto [ssid, connected] = powerprof::GetCurrentWiFiSSID();
```

#### `ReconnectWiFi`

Reconnects to a previously authenticated Wi-Fi network.

```cpp
powerprof::ReconnectWiFi(ssid);
```

---

### Wake Timer Functions

#### `SetWakeTimerStatus`

Configures wake timer settings for the system.

```cpp
powerprof::SetWakeTimerStatus(1, 0); // Enable wake timers for AC
```

#### `GetWakeTimerStatus`

Displays current wake timer settings.

```cpp
powerprof::GetWakeTimerStatus();
```

---

### Logging and Error Handling Functions

#### `LogInfo`, `LogWarn`, `LogError`, `LogDebug`

Logs messages with varying severity levels.

```cpp
powerprof::LogInfo(L"Informational message");
powerprof::LogWarn(L"Warning message");
powerprof::LogError(L"Error message");
powerprof::LogDebug(L"Debug message");
```

#### `LogLastError`

Logs the last system error with context.

```cpp
powerprof::LogLastError(L"During wake timer setup");
```

---

### Utility Functions

#### `JiggleMouse`

Simulates mouse movement.

```cpp
powerprof::JiggleMouse(3, true, 10);
```

#### `SendKeyString`

Simulates keyboard input.

```cpp
powerprof::SendKeyString("password", true, true);
```

---

### Additional Notes on Power Management

- Modern standby code is not explicitly implemented; functionality relies solely on Windows APIs.
- Hibernate requires enabling hibernate, presence of the hiberfile, and activation of "important wake timers only".
- System compatibility varies: some systems support modern standby only, some support only S3 and S4, or various combinations. Use the command `powerprof-test-app.exe --dump` to verify supported states.
- Wi-Fi detection requires a previous connection. If disconnected, the Wi-Fi functions can re-establish a connection.
- Sign-on settings might be restricted on systems with strict security policies.
- User interaction (keyboard or mouse) during sleep can interrupt the sleep state.
- Wake timers set to "disabled" or "important wake timers only" may prevent sleep states from functioning correctly.

Example system dump:

```
Detected: modern=No, s3=Yes, s4=Yes, rtcWake=No
Wake Timer Status:
 - Plugged in: Enabled (Hibernate CAN work with wake timers)
 - On battery: Disabled (Hibernate will NOT work with wake timers)

Plugged-in : Enabled
Battery    : Enabled
```

---

### PowerProf DLL Usage Flow

1. **Initialization:**
   - Initialize logging and configure log parameters.
2. **System Capabilities Check:**
   - Retrieve supported power states and hibernate support.
3. **System Behavior Configuration:**
   - Configure hibernate, wake timers, and sign-on options.
4. **Schedule Actions:**
   - Schedule sleep and wake-up events.
5. **Optional Wi-Fi Handling:**
   - Retrieve current Wi-Fi SSID and reconnect if needed.
6. **Activity Simulation:**
   - Optionally simulate user input for system activity.
7. **Logging and Error Management:**
   - Log system information and handle errors explicitly.

---

### `powerprof_test_app` Application Flow (Example Command: `--mode=s3 2025-05-24_00:15 2025-05-24_00:20`)

1. **Startup (**``**):**
   - Initialize logging with rotation and archive settings.
2. **Argument Parsing:**
   - Parse command-line arguments (`ParseModeCmd`) to select `SleepMode::S3`.
3. **System Capability Check (**``**):**
   - Validate system supports selected power state.
4. **Wake Timer Management (**``**):**
   - Ensure wake timers are enabled for the selected power state.
5. **Schedule Sleep and Wake (**``**):**
   - Schedule system to sleep at `2025-05-24_00:15` and wake at `2025-05-24_00:20`.
6. **Post-Wake Actions (**``**):**
   - Reconnect to Wi-Fi upon system wake.
7. **Logging Completion (**``**):**
   - Finalize and log the successful execution of the operation.

---
