# KFC Firmware - changelog

Every change to the firmware, the WebUI, the tools and the docs, newest first, under the day it
was made; a release gets its version as the heading. Each entry says what a user or a developer
sees: a new feature under Added, a different behavior under Changed, a repaired one under Fixed,
and what is gone under Removed. Releases up to 0.0.8 have no dates.

## Unreleased (0.0.9)

### 2026-12-13

Added

* Test option for the `millis()`/`micros()` overflow: `-D KFC_TEST_MILLIS_OFFSET=<value>` starts
  `millis()` at the value (e.g. 5 minutes before 2^31 or 2^32), `KFC_TEST_MICROS_OFFSET` the same
  for `micros()`. The build adds the linker option `-Wl,--wrap=millis`/`micros`

Fixed

* MQTT: after 24.8 days of uptime the client stopped sending. Publishes, subscriptions and the
  `online` message stayed in the queue while the connection was kept alive, Home Assistant showed
  frozen values and after a reconnect the device as unavailable. The retry delay for a message the
  library refused for lack of memory was also checked when no retry was pending
* Timers that did not survive the `millis()` overflow after 49.7 days or a timestamp older than
  24.8 days: the brightness fade of the clock and the motor timeout of the blinds controller
  (`MillisTimer` compares the elapsed time now), the HLW8012 voltage/current switching and its
  locked output mode, the HLW8012 "no pulse" timeout, the LD2450 targets update and the LD2410C
  engineering mode read after the module restarted, the screen rotation of the touch display after
  it was off for 24.8 days, the output of the WebSocket serial console and the release of the
  configuration memory
* Remote control: the auto sleep, max. awake and system menu timeouts compared absolute times, after
  the `millis()` overflow (49.7 days on the charger) the remote did not go to sleep or slept at once.
  `+RCDSLP=0` starts the max. awake time when the command is sent, it put a remote that had been
  awake longer than the max. awake time to sleep at once
* MPU6050: the serial debug output (`+MPU6050=<interval>`) printed nothing when it was enabled after
  24.8 days of uptime, a rotation or tilt change that was pending for 24.8 days was blocked
* Touch display: the screenshot lock of an aborted request blocked the next screenshot when it came
  24.8 days later
* MQTT: a broker address that was resolved more than 24.8 days after the client was set up delayed
  the connection by up to 24.8 days
* A plugin that was set up while `millis()` was 0 counted as not set up
* NTP: the startup delay of the first request underflowed when the plugin was set up later than
  the delay (10-15 s after the boot) and moved the request 49.7 days ahead

### 2026-11-18

Added

* HLK-LD2410C radar presence sensor (`IOT_SENSOR_HAVE_LD2410C`, ESP8266) on the UART pins of the
  other HLK radars, its presence output OUT on `IOT_SENSOR_LD2410C_OUT_PIN`. The card on the sensor
  configuration page has the max. moving/still gate and the nobody duration, the new page
  `/ld2410c.html` (button Gate Sensitivity) the move/still value of the 9 gates (0-100): the module
  reports a target only when its energy is above the value, a higher value makes a gate less
  sensitive, 100 ignores it. OUT is read every 250 ms and published as occupancy: the WebUI tile
  shows Detected or Clear like Home Assistant, MQTT a binary sensor with the device class occupancy
  (auto discovery). The AT command `+LD2410C` reads and writes the configuration the module keeps in
  its own flash (0x0061/0x0060/0x0064), prints the reported presence and distances and the state of
  the output pin, a saved form is written as soon as the module is idle
* HLK-LD2410C live view on `/ld2410c.html`: the moving and still energy of every gate as a bar below
  its values, with the peak since the page was opened. A red bar is above its value. "Raise values
  to peak + 10" sets the gates whose peak reached their value in the form, Save Changes writes them.
  The firmware pushes the frames over the WebSocket `/ld2410c-live`. A read switches the module to
  engineering mode (command 0x0062), its frames carry the energy of every gate until it restarts,
  the live view reads it again when a frame has no gates. `+LD2410C=mon,<seconds>,gates` prints the
  energy of every gate, the light value and OUT below each frame, a `*` marks a gate above its value
* HLK-LD2450 presence (`IOT_SENSOR_LD2450_PRESENCE=1`): the firmware reads the target frames all the
  time and publishes the presence and the number of targets. The WebUI tile shows Detected (with the
  number of targets), Clear or Unknown, MQTT has a binary sensor with the device class occupancy and
  a Targets sensor (auto discovery). A target switches the presence on at once, the presence timeout
  on `/sensor.html` (default 5 s) clears it. Only targets inside the area of the module count
  (x -3..+3 m, y 0..6 m), a target outside it is a false detection, `+LD2450=mon` marks it. The USB
  serial console is paused after the boot read, the AT commands go over the WebSocket console
* WebUI: the Utilities menu links the live views of the HLK radars, LD2450 Live View
  (`/ld2450-radar.html`) and LD2410C Live View (`/ld2410c.html`), in builds with that radar
* `+LD2450=tx`, `+LD2410C=tx` and `+LD2420=tx` write a continuous pattern to the TX pin for 1-30
  seconds, a multimeter on the pin shows a mid level while the UART drives it. The `timeout` lines
  print how many bytes the UART accepted, so a dead module or a missing TX wire can be told from a
  garbled reply
* HLK LD24xx radars: the log has the result of every command the firmware sends by itself (boot
  read, saved form, baud rate change) with the bytes and receive errors of the last attempt
* `docs/datasheets/HLK-LD24xx-radar.md`: wiring of an LD2410C on a D1 mini (GPIO and D names of the
  pins), the baud rate, the factory reset, the paused serial console, how to check the wiring, the
  mounting orientation of the LD2410C and the LD2450 from their manuals (LD2450 upright, LD2410C
  with the pins at the top), why the radars cannot be mixed on one board, the presence of the
  LD2450 and that Bluetooth has to be off on the LD2450: with it on, it stops reporting about 150 s
  after its start

Changed

* HLK-LD2450 and LD2410C: the firmware switches Bluetooth off (`IOT_SENSOR_LD24XX_BLUETOOTH_OFF`,
  default 1): with Bluetooth on, the LD2450 switched its radar off about 150 s after its start and
  only a power cycle brought it back. A read that finds Bluetooth on sends command 0x00A4 and
  restarts the module, which only applies it after a restart, once per boot. The LD2410C read has
  the Bluetooth MAC address, the module reports 08:05:04:03:02:01 while Bluetooth is off.
  `+LD2450=bluetooth,<on|off>` is removed: it sent the command without the restart and changed
  nothing
* HLK LD2410C, LD2420 and LD2450: one base class `LD24xxSensor`
  (`src/plugins/sensor/LD24xxSensor.h`) runs the commands, the retries, the baud rate search, the
  monitor, the TX test, the boot read and the saved forms of all three, `LD24xxSensorT<Params>`
  keeps the configuration and the form values. A sensor implements its read and write steps, the
  decoding of its replies and data frames, its forms and AT subcommands. The monitors of the three
  print a change every 500ms at most (the LD2420 every 250ms before)
* HLK LD24xx radars: a build has one radar (LD2420, LD2410C or LD2450), more than one is a compile
  error: GPIO13 is the only RX pin, and two 24 GHz radars close to each other disturb each other
* HLK-LD2450 live view: a command and the monitor no longer answer `ERROR - busy` while a live view
  page is open, they pause the stream and it resumes afterwards
* MQTT client rewritten (`src/plugins/mqtt/`), about 15 KB less flash. The auto discovery is
  published after every connect, after a random delay within the start window (MQTT page, 30 s by
  default) and one message at a time: each waits for its acknowledgment and is followed by a pause
  of 250 ms, so devices that connect at the same time (access point or server restarted) do not
  flood the network. Before publishing, it collects the retained auto discovery of the device and
  removes the entities that no longer exist from Home Assistant. A sleeping device (remote control)
  publishes it only when requested
* MQTT: the client runs in the main loop, the callbacks of plugins (`onConnect()`, `onMessage()`,
  `onDisconnect()`) are no longer called inside the TCP callbacks. One outbox (4 KB on ESP8266, 16
  KB on ESP32) hands the MQTT library one packet at a time, a retained message replaces a queued one
  to the same topic. Reconnects and the first connect after WiFi is up wait a random time, the
  connection is closed if the server does not acknowledge a packet within 30 s
* MQTT: the auto discovery and the online status use QoS 1 instead of 2
* `+MQTT?` shows the outbox, the discarded messages and the last auto discovery with its memory
  usage per phase. `+MQTT=auto` publishes the auto discovery after 2 s, `+MQTT=list[,full]` lists
  it without publishing

Fixed

* HLK-LD2450: `factory` restarts the module after the factory reset command, the factory values only
  take effect after a restart. The module answered the command and stayed in the configuration
  mode, it did not report until the next power cycle
* HLK-LD2450: a module that was set to another baud rate never answered and the live view showed no
  targets, only 256000 and 115200 baud were tried. The first command is now sent on every rate the
  modules support (9600 to 460800), a module found on another rate is set back to its default
  (`IOT_SENSOR_LD2450_BAUD`, `IOT_SENSOR_LD2410C_BAUD`) with command 0x00A1 and a restart. A boot
  read that gets no reply is repeated up to 3 times
* HLK-LD2450: a failed command leaves the configuration mode at every baud rate it tried, also when
  the first command got no reply. A module in it stops reporting targets
* `+LD2450=area` and `+LD2420=gate` reject an index out of range or a non-numeric one, it was
  limited to the range (or read as 0) and changed another area or gate
* HLK-LD2450 live view: on a large screen the radar was taller than the window and the sensor at the
  bottom of the fan was cut off. The canvas has the aspect of the fan, follows the width of its
  column and the height of the window, and is drawn at the pixel ratio of the screen
* HLK-LD2450 live view: the radar was drawn with a 6 m range, a target farther away was drawn
  outside the canvas. The view covers a fixed 7 m with the area of the module (x -3..+3 m, y 0..6 m)
  shaded, a target outside the area is a grey hollow dot, at the edge if it is farther than 7 m
* HLK LD24xx radars: a saved form that changed nothing on the module closed the serial port of the
  live view, the live view stopped until the page was opened again
* MQTT auto discovery: the entity id that Home Assistant gives a new entity is sent as
  `default_entity_id` (`<component>.<id>`), Home Assistant 2026.4 dropped `object_id` and named new
  entities after their display name. Existing entities keep their id
* MQTT auto discovery: every entity had two `name` keys, the default name and the one of the plugin
* MQTT: a message was passed to a component whose subscription was longer than the topic (`a/b/c`
  received `a/b`)

Removed

* MQTT: the auto discovery rebroadcast interval and the retained `auto_discovery/state` topic (the
  auto discovery is published after every connect), the unused fields Auto Discovery Name and Group
  Topic, the TLS code (no build enabled it) and last will mode 0. The stored MQTT settings keep their
  layout

### 2026-11-14

Added

* HLK-LD2450 live view `/ld2450-radar.html` (button Live View on the sensor card) draws the targets like the vendor
  tool: the sensor at the bottom center, the fan of 60 degrees to either side, range rings in meters and up to three
  targets with distance, angle and speed. The firmware pushes them over the WebSocket `/ld2450-live` (10 frames per
  second, plus the zone areas when a page connects) instead of one request per frame; the serial port is open and the
  status page says `live view running` while a page is connected, the stream stops when the last page closes and the
  serial console gets the port back. A command during the stream answers `ERROR - busy, live view running`. The
  installation notes of the module are on the page and in `docs/AtModeHelp.md`, which documents the messages of the
  WebSocket as well

### 2026-11-13

Added

* HLK-LD2450 radar tracking sensor (`IOT_SENSOR_HAVE_LD2450`, ESP8266): it uses the serial port of the
  LD2420 (`LD24xxSerial`), same pins and 256000 baud. The AT command `+LD2450` reads the firmware
  version, the MAC address, the target tracking mode and the three zone areas, writes the tracking
  mode, the zones and Bluetooth, restarts the sensor and prints the reported targets (position in mm,
  speed, distance and resolution) with `mon`. The sensor has no presence output, the status page shows
  firmware, tracking mode and zone type
* HLK-LD2450 WebUI: the sensor configuration page has a card for the target tracking mode and the zone
  type, the new page `/ld2450.html` (button Zone Areas) the three zone areas in mm, both with help
  texts. Saving writes only the changed values to the sensor once it is idle and reads them back

Changed

* `LD24xxSerial`: the command data limit is 26 bytes (`kMaxCommandData`), the zone areas of the LD2450
  are one command, and the serial port is enabled by either radar (`IOT_SENSOR_HAVE_LD24XX`)

### 2026-11-10

Added

* HLK-LD2420 WebUI: the sensor configuration page has a card for the detection range and the
  presence timeout, the new page `/ld2420.html` (button Gate Thresholds) the move/still thresholds
  of the 16 gates, both with help texts. Saving writes only the changed values to the sensor once
  it is idle (after a running monitor or command) and reads them back

Changed

* HLK-LD2420: a read value out of its range is taken as a garbled reply (the frames have no
  checksum) and read again, a reply that is too short or carries an error code no longer aborts the
  command but is retried
* HLK-LD2420: the serial port and the command frames are `LD24xxSerial` (`LD24xxSerial.h/.cpp`) for
  the next HLK radar sensors. It uses the hardware UARTs with fixed pins: the sensor's RX on GPIO2
  (UART1 TX), its OT1 on GPIO13, where UART0 receives while a command runs. The serial console
  ignores its input meanwhile and prints its output afterwards. `IOT_SENSOR_LD2420_RX` and
  `IOT_SENSOR_LD2420_TX` are gone, I2C cannot use GPIO2. SoftwareSerial does not work with the
  sensor at 115200 baud. The AT output says receive errors instead of framing errors
* The commented-out custom IRAM/cache sizes (`MMU_IRAM_SIZE`/`MMU_ICACHE_SIZE`) in the env files are
  replaced with the 48 KB IRAM preset: the cache is 16 or 32 KB, any other size keeps 32 KB and the
  cache overwrites the IRAM above 32 KB

Fixed

* Forms checked only the first validator of a field (KFCWebFramework `_validatorFindNext()`). The
  second ones are checked now: the MQTT hostname has to be 3-128 characters, a ping monitor host
  has to be empty, an IP address, a hostname or `${gateway}`
* AT console: `+GPIO=0` and `+RSSI=0` print the pin states and the RSSI once, as documented, instead
  of the heap. `+GPIO` (ESP8266) shows the direction of a pin from its output enable: an output that
  was low was shown as `IN`, an input with a set output latch as `OUT`, GPIO16 was inverted

### 2026-11-09

Added

* HLK-LD2420 radar presence sensor (`IOT_SENSOR_HAVE_LD2420`, ESP8266): its presence output OT2 is
  the motion sensor input, the AT command `+LD2420` reads and writes the configuration the sensor
  keeps in its flash (detection range, presence timeout, move/still thresholds of the 16 gates),
  restarts it and prints the reported presence and distance. The status page shows the firmware
  version, the detection range and the timeout

### 2026-11-07

Changed

* Build flags: every env compiles with the core's `-Os`. PlatformIO adds the core's flags after
  `build_flags`, so the `-Og` of the debug configs and the `-O3` of the WLED envs never reached the
  compiler - they are gone, as are the second `-fstack-protector` of the WLED envs, the unused
  `GCC_OPTIMIZE_LEVEL` define and the `-O0`/`-O1` unflags. An env with
  `-fstack-protector-all` unflags the core's `-fstack-protector`, so it is used now
* NeoPixelEspEx: `O3` only for the transport (`_espShow()`, `espShow()`, `externalShow()`, the RMT
  translators) instead of the whole header, so its small accessors (`Context::validate()`,
  `getStats()`, ...) are inlined into the clock code again. `PixelDisplay::_showNeoPixelEx()` is
  `noinline`, otherwise GCC inlines it into the IRAM function `ClockPlugin::_display_show()`
* KFCLibrary: the `O3` pragmas of the KFCGfx sources cover the code of the file only, not the
  headers it includes, the ones of sources without code are gone; the moon phase code has no `Os`
  pragma anymore

* ESP8266: less static RAM and heap. GCC's lookup tables for switch statements are not created
  anymore (`-fno-tree-switch-conversion`, 2.7 KB of DRAM), the file names of the debug output
  (`__BASENAME_FILE__`) are in flash, the WebUI menu creates the WiFi station items, Home and Status
  with PROGMEM strings and gives back the unused capacity of its item list after the plugin setup
* KFCLibrary: `stdex::shrink_to_fit()` (`stl_ext/memory.h`) replaces `std::vector::shrink_to_fit()`,
  which does nothing on the ESP8266 (no exceptions); the configuration parameter list is a
  `std::vector` instead of a `std::list`
* Smaller code: the `_setLast()` of the MQTT JSON writer is not inlined anymore and its object
  writer has no recursion counter (4 byte of stack less per writer), `MQTT::Component::publish()`,
  `subscribe()` and `unsubscribe()` are in `component.cpp`, the debug print and assert macros call
  one function each in KFCLibrary `debug_helper.cpp` (printed through a 64 byte stack buffer, no
  static RAM), the event scheduler, `LoopFunctions` and `WiFiCallbacks` code moved into `.cpp` files
  and the `O3` pragmas of the KFCLibrary headers are gone

Fixed

* Clock visualizer: no "offset of packed bit-field has changed in GCC 4.4" notes for `mic_silence`
  and `mic_range` anymore (`uint32_t` storage, same layout, the stored config stays valid)

### 2026-11-04

Changed

* KFCLibrary: `__BASENAME_FILE__` uses a small constexpr helper in `debug_helper.h`, the panic macro
  is `__DBG_panic_at()`, `createIPv4Address()` is constexpr (replaces `kCreateIPv4Address()`), the
  recursive constexpr helpers (`kNumBitsRequired`, `mask_of`, `indexDigits`, `getButtonIndex`) are
  loops and `if __CONSTEXPR17` is `if constexpr`
* KFCLibrary: stl_ext only adds to `stdex` (nothing to `std` anymore), the
  `STL_STD_EXT_NAMESPACE` build flags are gone

Fixed

* WiFi callbacks were never removed (`WiFiCallbacks::remove()` changed a temporary copy), the
  callbacks of stopped plugins stayed registered and were called after the object was gone
* The dimmer buttons subscribing to the wrong events (repeated click/long press), the hostname
  validator with an empty value allowed (ping monitor gateway) accepting only an empty value
* KFCLibrary: wrong UTF-8 encoding of code points above U+FFFF, the const `front()`/`back()` of
  `stdex::fixed_circular_buffer` calling themselves, `stdex::enum_type` assignment calling itself
* WebUI: a switch or slider set to the value it had sent before was not sent again, after the device
  changed it (e.g. LEDs turned off by brightness 0) turning them on again did nothing and the switch
  jumped back to off
* Clock/LED matrix: on/off and the brightness behave the same from the WebUI, MQTT, buttons, the
  rotary encoder, IR and `+LMC=br`: brightness 0 and off turn the LEDs off and keep the previous
  level, on restores it, a level above 0 turns them on. Turning off was stored as on (saved before
  the fading had finished), a settings form saved while the LEDs were off turned them on, the rotary
  encoder stored the previous level instead of the new one, brightness down turned LEDs that were
  off on with level 1, and a state update sent while a request was pending made the WebUI controls
  jump back

Removed

* KFCLibrary: the unused `TypeName` and `DebugDumper` helpers and the duplicate `__PP_CAT` macros
  (`__UNIQUE_NAME` uses `KFC_PP_CAT` of `pp_tools.h`)
* KFCLibrary: `constexpr_tools.h` and the unused stl_ext headers and helpers (`chunked_list`,
  `printf_wrapper`, `variant`, the type size helpers, the C++11 polyfills, ...), standard C++17
  is used instead
* KFCLibrary: the MSVC, Win32 and host build remnants (`push_macro("new")`, `_ASSERTE`,
  `__CONSTEXPR17`, the disabled GFX buffer pool and the Visual Studio syslog test)

### 2026-10-30

Changed

* Build: the indexed form field names (`PROGMEM_DEF_LOCAL_VARNAMES`, `F_VAR`) are one table per
  name created by the compiler in flash instead of a pointer array built on the stack, the count
  can be any constant expression (no integer literal needed anymore)

Removed

* Build: the Boost library (`include/boost_1_80_0`, 11 MB), the few preprocessor macros it was used
  for are replaced by `pp_tools.h` in KFCLibrary

### 2026-10-29

Changed

* WebUI: the network configuration is split into pages, one per WiFi station (Configuration,
  Network), the single form did not fit the ESP8266 with 1024 pixels (503)

Fixed

* The phone controller ignoring the MQTT `/allow/set` and `/answer` topics (inverted check since the
  StrView migration)
* "Export Settings" downloading an empty file on a low heap (ESP8266 with 1024 pixels), it answers
  503 if the export cannot be built
* The web server not answering after saving the network settings: the restart could not bind port 80
  while the browser still had connections on it, a network save does not restart the web server
  anymore and a failed bind is retried
* A crash (Exception 3) when saving the Remote Access form
* The WiFi station form saving "<No SSID>" as the SSID of an enabled station without one

### 2026-10-28

Changed

* WiFi watchdog: checks once per minute and switches to the next network after 5 minutes with
  `WiFi.begin()` instead of resetting the adapter (a reset during the SDK's own reconnect scan left
  the ESP8266 station dead, devices stayed offline for hours while the networks were up), logs the
  WiFi state while down, restarts the device after 30 minutes without a connection, the error count
  is reset while connected (errors of earlier outages added up and moved the devices to the backup
  network after a short router restart)

Fixed

* ESP32: the boot menu (multiple resets) fed no watchdog during its 15 second wait, the task
  watchdog reset the device and the menu came up again (boot loop)
* WiFi: a link-local address (169.254.x.x, lwIP's fallback after ~4 minutes without a DHCP answer)
  does not count as connected, the watchdog reassociates to request DHCP again (the devices stayed
  offline with it until the next reboot)
* ESP8266: fixed `Exception (2)` in `igmp_tmr()` after a WiFi outage, stand-by mode switched the
  soft AP off while an mDNS multicast report for it was pending (IGMP is stopped on the AP interface
  first)
* MQTT: no connect attempt while WiFi is down, ESPAsyncTCP leaked a `tcp_pcb` (~190 byte) per
  attempt that failed without a route

### 2026-10-21

Added

* LED matrix: automatic gain for the I2S microphone, the bands are shown relative to the loudest
  band with a silence level and a dynamic range

### 2026-10-20

Fixed

* Weather station: fixed the OpenWeatherMap poll interval, a successful request scheduled the next
  one after 1/10 of the interval (2 minutes minimum) and exhausted the daily API limit
* ESP8266 mDNS discovery: a TXT item with a NUL key wrote one row behind a stack array (remote
  packet)
* Web server: the 503 of the heap guards keeps the headers of the request (a login landing on a
  refused page lost its session cookie), a saved form is not answered with 503 any more, the
  WebSocket form save reports a write that stored nothing, an unauthenticated firmware upload is
  closed at the first chunk
* ESP32: `+MDNSQ` removed the loop task from the task watchdog, the shared `TaskWdtScope` is used
  (include/task_wdt_scope.h)

### 2026-10-19

Changed

* ESP32 builds: AsyncTCP 1.1.1 (me-no-dev) is replaced by the maintained fork esp32async/AsyncTCP
  3.5.0, 1.1.1 deadlocked under parallel requests and ran stale queued events on freed clients
* Web server: a request is refused with 503 (Retry-After) when the free heap is too low to handle
  it, a settings form is only built and a template page only rendered with the heap for it, a form
  whose configuration could not be read from the NVS is not shown and a save that could not be
  stored answers 503 instead of "applying" (the ESP8266 with 1024 pixels crashed in the WiFi stack
  or aborted on a failed `new`)
* WebUI test suite: a 503 of the low-memory guard is a warning, a non-JSON answer no longer aborts
  the suite

Fixed

* ESP8266: fixed a heap leak of 48 byte per configuration access that reopened the NVS handle (the
  partition was deinitialized under an open handle, every status page leaked)
* ESP32 builds: the local ESP8266mDNS copy is ignored by the LDF (`lib_ignore`), it broke every
  ESP32 build
* ESP8266: the core's mDNS library (ESP8266mDNS/LEAmDNS) is replaced by a patched copy in
  `lib/ESP8266mDNS`, an answer with an oversized RDLength rebooted the device (the allocation is now
  capped, not just checked against the packet size)
* LittleFS corruption on the ESP8266: the file system yielded inside an operation and the web server
  accessed it in between

### 2026-10-18

Changed

* WebSocket: move String/JSON into the message buffer instead of copying
* WebUI: browser-side UI state (debug console, serial console history/filter, menu, card states,
  file manager) moved from cookies to localStorage, the Cookie header only carries the SID

Fixed

* Use after free on the ESP32 when a firmware or file manager upload was rejected

### 2026-10-14

Fixed

* MQTT client stuck in "connecting..." until the next WiFi reconnect: connect timeout (30 s +
  keepalive), the reconnect timer is not lost anymore when it is rearmed inside its own callback
* WiFi reconfiguration after "authentication expired" running inside the WiFi event handler
  (blocking scan in the event task/SDK context), it is called from the loop now
* WiFi network selection: the order of the networks is stable (no random order for equal
  priorities), the RSSI of the scan is used for networks with priority 0 (auto) and the station id
  is not used as list index anymore
* WiFi watchdog forcing network #1/#2 on every reconnect, the network selected after
  `WIFI_MAX_ERRORS` errors is kept now

### 2026-10-13

Changed

* LED Matrix: every segment is a panel (size, placement, rotation, mirror), the segment offset is
  gone, test pattern (`+LMC=dir`, `+LMC=id`, "Show All"/"Segment 1-4" buttons in the matrix form)

Fixed

* ArduinoOTA "No Answer to our Authentication": the ESP8266 FastLED driver returned with the
  interrupts locked, the loop could not yield after a frame
* Crash on restart while a WebSocket client is connected (use after free in
  AsyncWebSocket::_handleDisconnect())
* ArduinoOTA does not restart the responder of the MDNS plugin anymore (heap corruption during
  uploads)
* Crash (null pointer) of `/is-alive` without the `p` argument, a parameterless request rebooted the
  device

Removed

* The unfinished UDP video streaming of the visualizer (RGB565/RGB24 Video)
* The Python debug tool `scripts/kfcfw_tool` and its firmware support (WebSocket binary packet
  types, `+CLIENT_ID`)

### 2026-10-10

Changed

* WebUI builder rewritten in Python (YAML config `KFCWebBuilder.yaml`, PHP is no longer required,
  zopfli compression ~4% smaller)

Removed

* Home Assistant Control discontinued and moved to https://github.com/sascha432/esp32-hassctrl

### 2026-10-05

Changed

* Clock plugin: own color math instead of FastLED, LED power off at boot and after crashes, fixed
  `+LMC=tem`/`co`, removed unused options

### 2026-10-04

Added

* NeoPixelBus RMT and I2S support

Changed

* LED Matrix: unified matrix/segment validation

Removed

* The combined animations form of the clock plugin, the alarm color and flashing speed moved to the
  settings form

### 2026-10-03

Changed

* ESP32 SerialHandler: subscribe the main loop task to the task watchdog once instead of on every
  loop iteration

### 2026-10-02

Added

* New build number generator
* The MPU-6050 display rotation and tilt sensor

Changed

* Visualizer modes are selectable animations now (Spectrum Rainbow Bars, Spectrum Gradient Bars,
  Spectrum Single Color Bars, Plasma Reactive, Fire Reactive) through the WebUI, MQTT and select
  buttons

Fixed

* Web server response: fixed truncated responses, stalled connections, and excessive allocations

### 2026-10-01

Added

* Weather Station v2 with Home Assistant Control

Changed

* Updated OpenWeatherMap API to OneCall API 3.0

### 2026-09-24

Changed

* Replaced custom Arduino frameworks
* Refactored deferred calls in clock plugin using TaskQueue

Removed

* The unfinished LED matrix fan control (`IOT_LED_MATRIX_FAN_CONTROL`)

### 2026-09-23

Changed

* MQTT System Metrics Heap, Fragmentation, RSSI, Version and SaveCrash are disabled by default

Fixed

* Invalid MQTT device class for CCS811 TVOC sensor

### 2026-09-22

Added

* User configurable IR remote control actions
* ESP32 support for the IR remote control
* ESP32 core dump: the ESP-IDF core dump can be viewed, downloaded and deleted from the SaveCrash
  WebUI (ESP32)

Fixed

* An `Interrupt wdt timeout on CPU1` crash caused by `FastLED.show()` running in two tasks at the
  same time
* Broken alarm form
* A crash when switching to the next WiFi network (`+WIFI=next`) and corrected the station number
  handling of the WiFi configuration

### 2026-09-20

Added

* Audio reactive plasma and fire visualization modes for the LED matrix (speed, hue rotation, zoom,
  spectrum ripples and volume driven flames)

Removed

* The 1D visualizer modes (VU meter and rainbow spectrum)
* Serial2TCP support
* Support for the DHTxx sensor

### 2026-09-19

Fixed

* Ping monitor command crashed when hostname was not found

Removed

* ArduinoFlashStringGenerator
* The `AT_MODE_HELP_SUPPORTED` option. See [docs/AtModeHelp.md](docs/AtModeHelp.md) for the command
  reference

### 2026-09-17

Added

* Python CLI audio spectrum analyzer for the LED matrix and improved I2S microphone FFT

Fixed

* Storing unix time in RTC memory to survive resets

Removed

* The unfinished Interleaved animation

### 2026-09-16

Changed

* Reduced heap usage for file manager and MDNS Discovery

Fixed

* Savecrash issues

### 2026-09-14

Changed

* Updated MQTT sensors

### 2026-08-22

Fixed

* Invalid MQTT device class for BME680 VOC sensor and added persistent eCO2 calibration

### 2025-03-21

Added

* Intercom plugin for managing a remote doorbell via phone

### 2025-03-18

Changed

* Improved consistency in BME680 CO2 readings using the Adafruit library

### 2025-03-06

Added

* Plugin for a basic dimmer with support for X9C digitally controlled potentiometers and PWM dimming

Fixed

* Issue with the dimmer plugin's off button

### 2024-12-11

Added

* Christmas animation

Changed

* A memory queue for the logger avoids file system operations outside the main loop

Fixed

* An issue that prevented reconnecting to WiFi networks after a beacon timeout
* Stopped file system (FS) during non-atomic FS updates to prevent corruption

## 0.0.8

Added

* Real brightness for the LED matrix WebUI brightness slider and calculated power badge (auto
  brightness, temperature protection and power limit might reduce the actual output)
* Support for ESP32-S3
* Support for INMP441 microphone for the audio visualizer
* Adafruit NeoPixel support
* Support for up to 4 LED output pins
* LED Matrix and Strip support for ESP32 (compatible with many WLED controllers or my own version
  [EasyEDA schematics and PCB](https://oshwlab.com/sascha23095123423/wled-controller_copy))
* UDP video streaming to the visualizer

Changed

* Flash frequency and mode 80MHz/QIO for ESP8266
* nvs_flash is the default config storage for ESP8266
* Ported nvs_flash from ESP8266_RTOS_SDK to ESP8266_NONOS_SDK
  ([https://github.com/sascha432/ESP8266_NvsFlash_NONOS_SDK](https://github.com/sascha432/ESP8266_NvsFlash_NONOS_SDK))
* Improved visualizer and new plasma animation
* Updated ESPAsyncWebServer to fix issues with ESP32
* Merged framework-arduinoespressif8266 3.0.0 into 3.1.2-mod
* Merged framework-arduinoespressif32 2.0.0 into 2.0.9-mod
* Split KFCLibrary and added support for github or local copy in ./lib
* Missing online status and binary awake sensor fixed for remote control
* Update battery status over MQTT and UDP on a daily basis (interval can be configured to save
  battery life)
* AT+GPIO=5s shows state of the GPIO (IN/OUT/IN_PULLUP etc...)
* Updated deep sleep and quick connect for framework 3.x (200ms, quick subsequent wake-ups take
  1350ms)

Fixed

* A crash in RTCMemoryManager for ESP32
* Some issues with the visualizer
* An issue with GPIO 4 and 5 being set to INPUT_PULLUP without using I2C (add `-D
  DISABLE_TWO_WIRE=1` to disable it)

## 0.0.7

Added

* Support for 4bit bitmap images
* An external I2C bus to the Weather Station, that can be used for other sensors like BME680 (VOC
  gas), BH1750FVI (Lux), INA219 (Voltage, Current, Power) with live data on the TFT and the WebUI
* Live display of the TFT in the WebUI of the Weather Station and links to control it
* Boost 1.80.0 preprocessor

Changed

* Updates/fixes and new firmware for 4 channel dimmer
* Write MQTT auto discovery to file ``/.logs/mqtt_auto_discovery.json`` (command
  ``+MQTT=list,file``)
* Merged framework-arduinoespressif8266 3.1.0-dev
  [https://github.com/sascha432/Arduino](https://github.com/sascha432/Arduino)
* Support for BME680 updated
* More details about the software to build the VFS (Windows and Linux), can be found in
  ``README.md`` / ``Building the VFS``
* AT mode help has been moved to ``docs\AtModeHelp.md`` to save flash memory
* Most parts can be compiled under Linux now and probably OSX as well (invalid case-sensitive
  filenames mostly fixed, some python scripts might still contain Windows specific code)
* New version after a lot of issues have been fixed after upgrading to Framework Arduino ESP8266
  3.0.1

Removed

* STK500v1 updates from the WebUI ([use Serial Console](docs/AtModeHelp.md#stk500v1-programmer))
* HTTP authentication token

## 0.0.6

Added

* Analog clock screen to the weather station
* Gallery picture display (jpeg) with overlay for the weather station
* Option to enable KFC OTA and/or ArduinoOTA
* The previous and next 3 moon phases to station plugin
* World Clock screen for weather station
* New auto discovery script ``./scripts/tools/kfcfw_discovery.py``
* Option to reset factory settings and format file system, if the device keeps crashing and cannot
  be accessed anymore
* Support for Home Assistant object id
* Support for up to 8 WiFi networks (5 = default)

Changed

* Username is pre-filled at the WebUI login
* Syslog default protocol is UDP
* Updates for KFCWebBuilder (requires PHP 7.4.28)
* Updated weather station plugin for Arduino Core 3.x
* Global DNS servers shared across all WiFi networks
* Auto installation of custom framework-arduinoespressif for ESP8266 and ESP32

Fixed

* Some environments to be compiled as release (DEBUG=0), which reduces the code size by 10-15%
* FastLED and NeoPixelEx issue with Framework Arduino ESP8266 3.0.1-dev
* Invalid TZ env variable name
* Dependencies and removed ``lib-extra/``
* Fixes of the KFC OTA tool
* Issues with websocket-clients and the OTA tool
* Memory leak in GFXCanvas
* Issues with Home Assistant's name/friendly_name for templates
* Issue with corrupting the configuration during saving changes
* Memory leak with syslog (TCP only) with no WiFi connection

## 0.0.5

Added

* Support for trailing edge dimmer v2.2.2
  [https://github.com/sascha432/trailing_edge_dimmer](https://github.com/sascha432/trailing_edge_dimmer)
* Gradient animation
* CPPDEFINES dependency to KFCWebBuilder to detect any changes
* Support for MCP23017 I2C I/O-Expander
* Support for multiple I/O-Expander of the same type
* Support for BH1750FVI Ambient Light Sensor
* Support for GDBStub

Changed

* ESP32: Syslog and SSDP
* ESP32: Zeroconf and MDNS discovery
* ESP32: FreeRTOS semaphores
* ESP32: NVS storage for configuration
* ESP32: OSTimer implementation based in esp_timer
* framework-arduinoespressif8266 3.2.0
* ESP32: Arduino-ESP32 2.0.0-rc1 integration
* Merged Atomic Sun plugin into Dimmer plugin (**work in progress**)
* Linear brightness levels with cubic interpolation for the dimmer plugin
* Friendly MQTT names
* Better response for dimmer buttons and fix for disabled "long press"
* Merged Arduino Core 3.1.0-dev
* Moved KFCIOExpander to separate git repo
* Inline forms for WebUI
* Sort order for sensors
* WebServer logging to Serial
* framework-arduinoespressif8266 3.1.0 / Arduino Core 3.0.1-dev
* Cleanup of the Visual Studio mock library for 3.0.0
* New version for framework-arduinoespressif8266 3.30000.210519 (3.0.0) and GCC 10.2 changes

Fixed

* MDNS for Arduino Core 3.x
* Timing issues with the integrated STK500v1 programmer

Removed

* Persistent WiFi settings (improved stability)
* WebAlerts
* arduinoespressif8266 patch files have been removed and moved to
  [https://github.com/sascha432/Arduino/tree/master](https://github.com/sascha432/Arduino/tree/master)
* Internal memory debugger

## 0.0.4

Added

* Support for internal or external RTC
* Framework-arduinoespressif8266 3.30000.210519 (3.0.0)
* Support for TinyPwm I2C I/O-Expander
  [https://github.com/sascha432/TinyPwm](https://github.com/sascha432/TinyPwm)
* Support for PCF8574 I2C I/O-Expander
* Support for
  [https://github.com/NimmLor/IoT-Audio-Visualization-Center](https://github.com/NimmLor/IoT-Audio-Visualization-Center)
* SaveCrash WebUI to download crash logs. MD5 checksum of the firmware is included
* Support for ArduinoOTA
* Min. and max. range limits to reduce the dimmable range (Dimmer Plugin)
* Support for rotary encoders with pushbutton and capacitive touch sensor
* Option to save and restore brightness/other settings after reboot (Clock/LED Matrix plugin)
* Fire animation
* Support for loading JavaScript and CSS from remote server(s) during development
* Memory debugging and leak detection
* SSDP plugin
* Support for zeroconf (`${zeroconf:<service>.<proto>:<address|value[:port
  value]>|<fallback[:port]>}` as hostname)
* Boot option to set passwords to default, enable AP mode and web server
* Alarm plugin to Clock and Weather Station

Changed

* Improved NTP plugin
* Changes for GCC 10.2
* OTA update tool restarts device in safe mode before running any updates
* User customizable options for factory reset over the WebUI
* Human readable uptime for MQTT system metrics
* Fan control and light sensor for LED matrix
* Replaced RGB Silder with Bootstrap Color Picker Sliders
* Switched to LittleFS
* Replaced the JSON library with a more stable version that consumes less memory
* Switch plugin fixes and improvements
* Customized WString class
* Key Combo for safe mode and reset factory settings during boot
* Replace read only files from WebUI by placing files in `/.wor/*`
* 64/256KB flash storage that survives firmware and file system upgrades
* Class to write to flash storage with copy on write/basic wear leveling
* Replaced EspSaveCrash with own implementation that writes to flash storage directly without
  allocating any memory and supports multiple sectors
* Max. deep sleep time increased to up to 31 days
* Web server does not require re-registering web handlers and web sockets on reconfigure anymore
* Registered MQTT components are stored separately and do not require re-registering
* Class to send Serial output over UDP
* Colored sub ranges for rangeslider.js
* JSON schema support for MQTT light
* Upgrade to arduinoespressif8266 3.20704.0 including patch files for the platform
* Fully asynchronous MQTT auto discovery with incremental or full updates
* MQTT callback's for QoS
* Battery level indicator in % with charging detection
* MQTT device triggers for remote control
* Limit maximum power of the LEDs
* Configurable login security
* Reduce brightness depending on the temperature
* Cycling color and animation for rainbow mode (Clock/LED matrix)
* LED Matrix plugin
* Rewrite of the remote-control plugin for faster response times and longer battery life
  * Removed support for home assistant Restful API
  * Option to send UDP packets to minimize latency
  * Deep sleep up to 30 days
  * 230ms WiFi Quick Connect, sending UDP packets
  * 300ms for MQTT over TCP
* utf-8 support for web sockets
* Major improvements for forms, they are using ~10x less memory and are ~20x faster. Most need less
  than 1KB and load within 10ms
* Read ADC over web sockets with kfcfw_tool and graphical analysis
* Improved event scheduler (freed ~500 byte IRAM), memory usage and performance
* Ping monitor improvements
* Device title is being used as name for MQTT auto discovery
* Clearing EspSaveCrash EEPROM during factory reset
* 64KB flash storage (R/W) dedicated for the firmware
* AT mode command DUMPM for dumping memory or flash contents
* Disable AP mode after 15min. if default password is used (does not apply to AP mode in standby)
* Enable recovery mode after version change (AP mode enabled, default SSID, broadcast SSID, enable
  web server, reset passwords IF empty)
* JavaScript updates and fixes
* Zeroconf resolve button for forms
* MQTT auto discovery rebroadcast interval
* Open/close automation for the Blinds Plugin, audible warning while running or shortly before
* Improved HTML form generator
* Templates for configuration getters/setters
* Debug print functions for IRAM_ATTR that do not pull the entire SerialWrapper code into IRAM
* Blacklist to prevent plugins being loaded at start-up
* Improved plugin system, ~2kb more free RAM
* Rewritten SerialHandler
* Rewritten StreamWrapper (Serial, DebugSerial, SerialHandler etc...)
* KFC OTA copies firmware.elf and stores the hash in the device configuration
* MQTT metrics: uptime, heap
* NTP plugin: Check once per minute if the time is valid and call configTime() again if not
* Alarm plugin for Clock, Weather Station, ...

Fixed

* Play tone for blinds plugin
* Missing information for SSDP
* Crash during login with login security disabled
* Some environments and adapted changes of the Espressif 8266 2.3.1 framework (Arduino Core 2.7.4)
* Missing html entities encoding in forms

Removed

* Filters from syslog, reduced memory usage and improved performance
* Test mode from the blinds plugin and implemented it into kfwfc_tool

## 0.0.3

Added

* Option to enable/disable mDNS
* Support for MQTT component names instead of enumeration
* Option to turn status LED off when connected to WiFi

Changed

* Replaced remote time zone with native POSIX time zone support
* MQTT auto discovery aggregates all entities as single device
* MQTT auto discovery abbreviations
* Send calibration/config. to MQTT for recovery after firmware updates
* MQTT auto discovery queue to reduce memory usage and network load
* NTP start-up delay reduced to 1 second (from up to 5 minutes)
* Arduino ESP8266 2.7.1 release changes/fixes
* Advanced firmware configuration for dimmer plugin
* Form validator for double
* Conditional attributes for HTML forms
* Arduino ESP8266 2.6.3 release changes
* Deep sleep support can be disabled
* Device configuration page for WebUI

## 0.0.2

Added

* Option to enable SoftAP only if WiFi station mode is not connected
* Option to disable the "WebUI" page
* Support for DHT11/22 sensor
* Support for INA219 sensor
* Device title
* Bearer token for authentication (WebUI, web sockets, TCP2Serial...)
* Support for RTC DS3231
* Support for espressif8266 2.3.2/arduino 2.6.3
* Support for CCS811 sensor
* Support for BME680 sensor
* New virtual file system with reduced memory usage and long filenames

Changed

* Reboot after certain time if running in Safe Mode
* Restart WiFi subsystem once a minute if the connection failed
* Persistent message popups for the WebUI (WebAlerts)
* Multiple instances of Home Assistant supported
* Set mireds for Hass plugin
* Store crash dumps in flash memory instead of EEPROM
* RestAPI class
* Replaced manual PROGMEM strings with ArduinoFlashStringGenerator
* Ambient light sensor for clock plugin
* WebUI/MMQT update rates seperated
* Improved MMQT TCP buffer handling
* MDNS service discovery for WebUI
* MDNS service queries
* MDNS version info and device name/title
* Improved WiFi quick connect performance by ~20%
* Disabled sending MQTT auto discovery after wake up
* Server side includes and extended HTML templates
* HLW8012 sensor update rate and precision improved
* Live view of HLW8012 sensor data via kfcfw_tool
* Cli OTA update tool for Flash, SPIFFS and ATmega flash images
* Dynamic menu for WebUI
* WiFi download speed test page for WebUI
* Export configuration as JSON
* Button groups for WebUI
* KFCGFx library with compressed canvas class to fit the contents of big TFTs in memory
* STK500 programmer for AVR over serial port via WiFi or from files stored on SPIFFS
* Class to create JSON objects with streaming support with small buffer size
* Syslog over TCP support
* Started to update change log

Fixed

* WebUI "Reboot Device" checkbox "Safe Mode" fixed
* Login issues with expired session cookie
* Double menu entries after wake up from deep sleep
* Invalid timezone/abbreviatation
* MDNS interface issues with SoftAP and station mode enabled
* Missing SSID for WebUI WiFi scan

## 0.0.1

Changed

* Started to commit files
