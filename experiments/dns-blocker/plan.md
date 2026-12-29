# DNS blocker

## Goal

The board acts as the DNS server for one Windows PC. DNS is the lookup that turns a name like `github.com` into the numeric address computers connect to. For each lookup the board:

- answers "nowhere" if the name is on our blocklist
- otherwise asks a real DNS server and passes the answer back
- prints a line saying who asked, for what, and whether it was blocked, which the PC saves to a file

We write it ourselves and use [esp32-c3-adblock](https://github.com/M-Abozaid/esp32-c3-adblock) (MIT licence) as a reference.

**Not in this experiment:** a big blocklist, a dashboard, alerts, the decoy, and other devices. The blocklist here is about 20 names, so plenty of adverts will still show. Alerts and the decoy come next, once there is a week of normal log to compare against.

## What you will learn

1. **Networking:** IP addresses, ports, and UDP (sending one small message with no guarantee it arrives).
2. **Reading raw bytes:** taking a message apart safely when you cannot trust what is in it.
3. **Doing several jobs at once:** keeping `loop()` moving instead of waiting.
4. **Electronics, power:** why switching on Wi-Fi can reset a board that has a poor USB cable.

## Parts

| Part | Notes |
|---|---|
| ESP32 dev board | Already have it |
| USB data cable | Already have it. Short and thick is better: see Risks |

Nothing to buy.

## Wiring

None. The USB cable carries the power, the uploads and the log.

**Power sum:** Espressif's ESP32-WROOM-32 datasheet asks for a 3.3 V supply able to give at least 500 mA (0.5 A). That is our likely module, but the name on the metal can is unconfirmed. Current flowing through a cable loses some voltage, by Ohm's law (V = I x R). As an example, a poor cable with 1 ohm of total resistance loses 0.5 A x 1 ohm = 0.5 V, so the board gets 4.5 V instead of 5 V. A regulator on the board then has to make a steady 3.3 V from what is left.

## Steps

- [x] **1. Join the Wi-Fi, and rejoin if it drops.**
  - Concept: how a device gets an IP address, and checking for a problem on each pass of `loop()`.
  - Before any code: add `secrets.h` to `.gitignore` (`logs/` is already there), so the Wi-Fi password and browsing log are never committed.
  - Proof: the monitor prints the board's address, and `ping BOARD-IP` replies. Turn the router's Wi-Fi off and on: the board reconnects without being touched.
  - Result (2026-12-22): joined, and `ping` got 4 of 4 replies, averaging 107 ms. Wi-Fi power saving is the likely cause of the delay: try turning it off in step 3 and compare. **The rejoin code is written but not tested**, because the router had to stay on. That test moved to step 6. The upload needed the BOOT button held.
- [x] **2a. Hear free text.** The laptop sends "hello" to the board over Wi-Fi, and the board prints it. (Split from step 2, to learn messaging before DNS.)
  - Concept: UDP, ports, and who a message comes from and goes to.
  - Proof: send "hello" from PowerShell to port 5000. It appears in the monitor with the laptop's address.
  - Result (2026-12-23): "hello" came through. The wrong-port test was worked out rather than run: the message reaches the board, but nothing is listening, so it is thrown away.
- [x] **2b. Hear a lookup.** Listen on port 53 (the DNS port) instead, and print the name asked for.
  - Concept: a protocol (an agreed message format), and checking lengths before reading bytes.
  - Proof: run `nslookup github.com. BOARD-IP` on the PC. The name appears in the monitor. `nslookup` itself times out, which is expected because we do not answer yet.
  - Result (2026-12-23): three lookups appeared: the board's own name (`in-addr.arpa`), then `github.com` twice (IPv4 and IPv6). `nslookup` timed out as expected. A deliberately broken message was ignored.
- [x] **3. Pass it on.** Send the lookup to Quad9 (`9.9.9.9`) and return its answer.
  - Concept: the ID number that matches an answer to its question, and giving up after a time limit.
  - Added along the way: the log says what each lookup wants (IPv4 address, IPv6 address, device name), and prints `-------` after 2 seconds with no lookups.
  - Proof: `nslookup github.com. BOARD-IP` now returns an address.
  - Result (2026-12-23): `github.com` returned a real address through the board. Turning off Wi-Fi power saving cut the average `ping` from 107 ms to 9 ms. Repeat lookups took about 65 to 75 ms through the board, against 20 to 35 ms asking Quad9 directly. The first took 1.3 seconds, cause not known.
- [x] **4. Block a name.** Check each name against a short list in the code. Blocking `doubleclick.net` also blocks `ads.doubleclick.net`, but must not block `notdoubleclick.net`.
  - Concept: comparing text from the end, and a small self-check that runs at start-up.
  - Proof: the self-check prints OK, `doubleclick.net` returns `0.0.0.0`, and `github.com` still returns a real address.
  - Result (2026-12-23): the self-check printed OK. `doubleclick.net` and `ads.doubleclick.net` were blocked with `0.0.0.0`. `notdoubleclick.net` and `github.com` were allowed. The monitor shows a stray symbol (a byte with the value 0) before the first line after a restart: harmless, but remember it when analysing the log files.
- [x] **5. Stop waiting.** Keep a list of unanswered lookups, so one slow answer does not hold up the rest.
  - Concept: non-blocking code (carry on working, and check back later).
  - Proof: temporarily pass lookups to `192.0.2.1`, an address reserved for examples that never answers. While one lookup hangs, a blocked name is still answered straight away. Then change it back.
  - Result (2026-12-23): with a server that never answers, each lookup was given up on after about a second, and a blocked name sent behind three hanging lookups was answered in about 40 ms. With Quad9 back, 60 of 60 single lookups were answered.
  - Known limit: the board's network software queues only 6 messages per door. 20 lookups sent at the same instant: about 7 answered, both before and after this step. Sent 5 ms apart: 20 of 20. Windows should ask again when it gets no answer.
- [ ] **6. Use it for real, and keep the log.** Save the monitor output with PlatformIO's built-in `time` and `log2file` filters, then point the PC at the board.
  - Concept: how a computer picks its DNS server, and how lookups can go round it.
  - First, the test left over from step 1: restart the router and check that the board rejoins by itself, with the same address.
  - Watch for: pages that are slow to start loading. That could be the 6-message limit from step 5. The AsyncUDP library that comes with Arduino-ESP32 has room for 32, so it is the likely fix.
  - Proof: browse for a few minutes. The names appear in a new file in `logs/` with times and allowed or blocked. Then practise the undo commands below.

After step 6, leave it running for about a week whenever the PC is on. That log is the starting point for the alerts experiment.

## Switching the PC over, and back

For step 6 only, in PowerShell opened as administrator. `WiFi` is this PC's adapter name.

Switch to the board:

    Set-DnsClientServerAddress -InterfaceAlias WiFi -ServerAddresses BOARD-IP
    Disable-NetAdapterBinding -Name WiFi -ComponentID ms_tcpip6

**Undo. Use this if the internet seems broken:**

    Set-DnsClientServerAddress -InterfaceAlias WiFi -ResetServerAddresses
    Enable-NetAdapterBinding -Name WiFi -ComponentID ms_tcpip6

The second line of each pair turns IPv6 (the newer kind of internet address) off or on for that adapter. The router also hands this PC an IPv6 DNS server, so without this step some lookups would skip the board.

## Risks

**Could damage a part:** very little, as nothing is wired. Keep the bare board off metal surfaces while it is powered.

**Could confuse you:**

- **Internet looks dead.** While the PC uses the board, no board means no lookups. That includes every time we upload new code. Run the undo commands.
- **"Brownout detector was triggered", then a restart.** The voltage dipped. Try a shorter cable or another USB port first.
- **The board's address changes.** The router can hand out a different one later. Reserve the address in the router's settings if it allows that.
- **Wi-Fi will not join.** This chip only uses 2.4 GHz, not 5 GHz.
- **Nothing appears for a site you just visited.** Windows and browsers remember recent answers. A browser with its own secure DNS switched on also skips the board.
- **Extra names from `nslookup`.** It first looks up the name of the server it is asking, ending in `in-addr.arpa`. The dot after `github.com.` stops Windows adding your network's name to the end.
- **A rare site fails.** Very large DNS answers switch from UDP to TCP (a different way of sending), which we do not support.

**Privacy and safety:**

- The log is a browsing history. It stays on this PC, in a folder git ignores.
- With a VPN connected, some lookups may go through the VPN instead, and work names could land in the log. Disconnect it while testing. If an employer manages the PC or VPN, check with them before changing DNS.
- Never forward port 53 from the router to the board. Strangers could then use it.

## Sources

- [RFC 1035](https://www.rfc-editor.org/rfc/rfc1035.txt): the DNS message format and size limits
- [ESP32-WROOM-32 datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-wroom-32_datasheet_en.pdf): supply voltage and 500 mA minimum
- [Arduino-ESP32 Wi-Fi guide](https://docs.espressif.com/projects/arduino-esp32/en/latest/libraries/wifi.html)
- [esp32-c3-adblock](https://github.com/M-Abozaid/esp32-c3-adblock), and its [reconnect issue #63](https://github.com/M-Abozaid/esp32-c3-adblock/issues/63)
- [Quad9 addresses](https://quad9.net/service/service-addresses-and-features/): `9.9.9.9` also refuses known malware names
- [Set-DnsClientServerAddress](https://learn.microsoft.com/en-us/powershell/module/dnsclient/set-dnsclientserveraddress)
- [Brownout troubleshooting](https://www.universal-solder.ca/troubleshooting-esp32-brownout/)
- PlatformIO 6.2.0 source in `.venv`: the `time` and `log2file` filters
