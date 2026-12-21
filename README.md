# NextTerm for ZX Spectrum Next

**NextTerm** is a BBS terminal for the ZX Spectrum Next and its built-in ESP Wi-Fi module. It provides an 80-column ANSI/CP437 display, an editable phonebook, a direct AT terminal, XMODEM and ZMODEM transfers, and a 512 KiB text buffer with TXT export and scrollback.

[Download NextTerm.nex](NextTerm.nex?raw=true) and launch it from the NextZXOS browser.

## Getting started

1. Copy `NextTerm.nex` to a directory on your SD card.
2. Select the file in the NextZXOS browser and press ENTER. You can also use `.nexload NextTerm.nex`.
3. If the ESP is disconnected from Wi-Fi, select **W** (Configure Wi-Fi) and enter your SSID and password.
4. Select **C** to connect directly or **P** to open the phonebook. Enter the hostname (e.g. `bbs.example.org`) or IP address, port and connection mode. Telnet is the default mode. Raw mode provides a direct TCP connection.

Next core 3.1.5 or later is required for the dedicated keyboard keys. The ESP must have AT firmware and its UART configured for 115200 baud, 8N1. NextTerm uses UART 0 (ESP), AT commands and standard TCP mode. When the remote host disconnects, NextTerm shows OFFLINE and waits for you to reconnect manually. Wi-Fi credentials are sent to the ESP module. The phonebook stores connection details only.

## Keyboard

| Key | Function |
|---|---|
| EDIT or CAPS SHIFT + 1 | Online menu |
| DELETE or CAPS SHIFT + 0 | Backspace (ASCII 8) |
| . , ; " | Period, comma, semicolon, quotation mark |
| Arrow keys | ANSI cursor movement, or one-line scrolling in history |
| TRUE VIDEO / Page Up | Open history and scroll up one page |
| INV VIDEO / Page Down | Scroll down one page in history |
| ENTER | CR |
| CAPS SHIFT | Uppercase letter |
| CAPS LOCK | Toggle uppercase/lowercase |
| SYMBOL SHIFT | Spectrum keyboard symbols |
| CAPS SHIFT + SYMBOL SHIFT + letter | Ctrl-A through Ctrl-Z |
| EXTEND (left of SPACE) or CAPS SHIFT + 9 | ESC (ASCII 27) |
| BREAK | Ctrl-C in the terminal, cancel a menu or file transfer |

The online menu lets you toggle local echo, open the file transfer menu or disconnect. Returning to the terminal restores the previous screen contents and cursor position.

## Direct ESP / AT terminal

Press **A** in the main menu. This mode connects keyboard input and terminal output directly to the ESP UART at 115200 baud, 8N1, without Telnet negotiation. Enter AT commands manually, such as `AT`, `ATE0`, `AT+GMR` or `AT+CIPSTATUS`. ENTER sends CR+LF, and ESP responses appear on the screen. CAPS LOCK lets you enter uppercase commands.

- **BREAK** sends the `+++` escape sequence with guard intervals of at least one second before and after it to exit transparent mode.
- **EDIT**, then **E**, toggles local echo. If the ESP echoes your keystrokes (ATE1), turn off local echo.
- **EDIT**, then **F**, opens the file transfer menu if the ESP is manually connected in transparent TCP mode.
- **EDIT**, then **Q**, returns to the main menu. The ESP connection remains under your manual control. Disconnect it before exiting when necessary.

Entering ATE0, AT and AT+GMR, receiving valid ESP responses and returning to the main menu were verified in the JNEXT emulator.

## Phonebook

The phonebook supports up to 24 entries, each with a name, hostname or IP address, port and Telnet/Raw mode. To connect, type the entry number (1–24) and press ENTER, or select **C** to open the number prompt. Use **A** to add an entry, **E** to edit it and **D** to delete it. To edit an entry, select its number. The current values are prefilled. Use DELETE to modify a field, ENTER to confirm it and BREAK to cancel editing.

Entries are stored in `NEXTTERM.DIR` in the current directory on the SD card. `NEXTTERM.BAK` retains the previous version. If saving fails, the original entry is restored.

## File transfers

Prepare the corresponding transfer on the remote BBS first. Press EDIT and select **F**.

- **1** XMODEM download. Supports 128-byte and 1024-byte blocks, CRC-16 and checksum.
- **2** XMODEM upload (128-byte blocks).
- **3** XMODEM-1K upload (1024-byte blocks with CRC).
- **4** ZMODEM download, including multiple files. A standard ZMODEM initiation sequence also triggers a download automatically from the terminal.
- **5** ZMODEM upload. Enter the filename on the SD card.
- **6** XMODEM download + ENTER. Use this when the BBS is waiting for ENTER to start its sender, such as the Outsoftware XMODEM 1K/CRC start screen. NextTerm sends ENTER after opening the destination file, then starts the XMODEM handshake. If the BBS sender is already running, select **1**.

The transfer screen shows the current handshake attempt while waiting for the XMODEM sender and a live byte counter as blocks are successfully received or acknowledged. XMODEM downloads first request CRC mode, retry the handshake, then fall back to the original checksum mode if the sender requires it. Telnet transfers request binary mode in both directions. If an XMODEM packet fails validation, the receiver also retries without Telnet byte decoding for compatibility with BBSes that send unescaped binary data. Every accepted block must pass its CRC or checksum. Packet errors report the header, received length or checksum and any detected UART error.

XMODEM requires you to enter the output filename manually. The final block may contain 0x1A padding because XMODEM does not communicate the original file length. ZMODEM communicates the filename and file size, supports CRC-16 and CRC-32 verification during downloads, and supports retrying from a requested position within the same transfer. Uploads use compatible CRC-16 framing.

Existing files are protected from overwriting. Cancelled transfers remove incomplete files. ZMODEM downloads accept plain filenames and reject paths and remote commands.

## Text buffer and status bar

The **512 KiB (524,288-byte)** buffer automatically captures received text and visible local echo as they appear in the terminal. ANSI control sequences are omitted, while CP437 characters and CR+LF line endings are preserved. When the buffer fills up, the newest data replaces the oldest data. The buffer remains available between connections while NextTerm is running.

Options **H**, **S** and **X** are available from the main menu and the online EDIT menu.

- **H** View text history. Reception continues in the background.
- **S** Save the current contents to a `.TXT` file on the SD card. The `.txt` extension is added automatically when omitted. Existing files are protected from overwriting.
- **X** Clear the buffer after confirmation. Capture resumes automatically with the next received text.

**TRUE VIDEO / Page Up** and **INV VIDEO / Page Down** scroll by one page. In the history viewer, the up/down arrows scroll one line at a time. EDIT, ESC, BREAK or ENTER returns to the live screen.

The bottom status bar displays CONNECTED or OFFLINE, the connected hostname (including manual AT+CIPSTART connections), connection duration, captured text size in KB to two decimal places (up to 512 KB), the HISTORY indicator while browsing and the time from the NextZXOS RTC. The connection timer and clock advance every second using system frames (50/60 Hz), with the clock synchronized to the RTC. Long hostnames are shortened with a `~` so that all fields fit. If the RTC is unavailable, the clock displays `--:--:--`. Direct AT mode recognizes the CONNECT and CLOSED notifications from the ESP.

## ANSI display

The hardware tilemap is 80 × 32 characters, with 30 terminal rows, a permanent blank separator row with a thin white line, and the bottom status bar. Supported ANSI/VT100 features include:

- Standard and bright colors, plus 256-color and RGB SGR sequences mapped to the Next's 9-bit palette.
- Bold, dim, underline, blink, reverse video and hidden text.
- CP437, box-drawing characters, blocks and the DEC graphics character set.
- Cursor positioning and saving, erasing, inserting and deleting characters and lines, scrolling margins and the alternate screen.
- Tab stops, autowrap, insert mode, status and cursor position reporting, Telnet NAWS and terminal type negotiation.

A full ANSI screen clear (`ESC[2J`) automatically moves the cursor to the top of the screen so that new BBS content starts on the first row.

Display limits include 128 simultaneous foreground/background color pairs (including blink), a fixed width of 80 characters and the CP437 character set. When more color combinations are requested, the closest available pair is used. Sixel, mouse reporting, OSC clipboard access and TLS/SSH are currently unsupported.

## Building from source

Building requires z88dk 2.4 or later with Z80N support.

```sh
export PATH="/path/to/z88dk/bin:$PATH"
export ZCCCFG="/path/to/z88dk/lib/config"
make
```

The output is `NextTerm.nex`. The main source code is in `src/`. NextTerm executes at address 0x8000, uses bank 5 for auxiliary data, bank 7 for the main display and the hardware tilemap palette. Glyphs are loaded from NEX bank 21 at startup.

On a 2 MB Next, the 512 KiB text buffer uses 16 KiB banks 48–79, and the 512 KiB UART receive buffer uses banks 80–111. On a 1 MB Next, the text buffer uses banks 16–47 and the 64 KiB UART receive buffer uses banks 12–15. Bank 11 (with Layer 2 disabled) holds incoming TCP data during AT send operations. Sustained high-speed reception may overflow the smaller UART buffer on 1 MB models.

## Technical references

- [ZX Spectrum Next User Manual](https://explorer.specnext.dev/documentation/manual/rev3/chapter/22)
- [SpecNext Wiki – tilemap](https://wiki.specnext.dev/Tilemap)
- [ESP-AT – TCP/IP AT commands](https://docs.espressif.com/projects/esp-at/en/release-v2.3.0.0_esp32c3/AT_Command_Examples/TCP-IP_AT_Examples.html)
- [ZMODEM specification](https://github.com/mtatton/zmodem_docs/blob/master/synchro/zmodem.txt)
- [font8x8, public domain](https://github.com/dhepper/font8x8), Daniel Hepper, Marcel Sondaar and IBM VGA font.

## Testing

- z88dk 2.4 successfully generates a NEX V1.1 file with entry address 0x8000 and three loaded 16 KiB banks, including the bitmap font.
- JNEXT 1.5.19 tests verified the rendered NEX screen, punctuation, DELETE/Backspace, Wi-Fi join through the emulated ESP module, and adding, reading and deleting phonebook entries using emulated esxDOS. The EXTEND and CAPS SHIFT + 9 shortcuts were verified to produce ASCII 27.
- The ANSI parser was tested for cursor movement, SGR colors, insertion and deletion, autowrap, scrolling regions and the alternate screen.
- XMODEM, XMODEM-1K and ZMODEM were tested in both directions against lrzsz 0.12.20 through a host-side test interface. ZMODEM downloads were also verified with both CRC formats and multiple files.
- XMODEM reception was additionally verified on the emulated Z80N through a simulated ESP UART connection, including queued BBS text, Telnet binary negotiation, a CRC error and retransmission, duplicate blocks, both block sizes, the progress counter and byte-exact SD file output. Both Telnet-escaped and unescaped binary senders completed byte-exact downloads. The host tests also cover the checksum fallback.

Physical ZX Spectrum Next testing of live TCP connections, the keyboard and file transfers remains pending, as behavior can depend on the installed ESP firmware.

An earlier 256 KiB buffer version received 273,000 bytes at 115200 baud in JNEXT. The saved 262,144-byte file matched the most recent content byte for byte, with zero UART data loss. Scrollback navigation, clearing the buffer and resuming capture, RTC and connection status were also verified.

The 512 KiB version was tested by filling the buffer with 557,600 bytes and saving the last 524,288 bytes. Exports from both memory-bank layouts (1 MB and 2 MB Next) matched the expected contents byte for byte. Standard TCP reception in +IPD packets, the switch to OFFLINE after CLOSED, and the display of all 24 rows of the Retrocampus BBS menu were also verified.

## Audible BEL

A received ANSI BEL (ASCII 7, Ctrl-G) plays a short AY tone at approximately 1 kHz. The hardware sound envelope automatically fades the tone while reception and rendering continue. BEL at the end of an OSC sequence terminates the command. JNEXT testing measured a 996 Hz AY tone that faded automatically, with all 24 Retrocampus menu rows displayed correctly and zero UART overflow errors.

## Retrocampus BBS compatibility

If `bbs.retrocampus.com` displays fragments of ANSI commands, misaligned frames or missing letters, use the latest `NextTerm.nex`. NextTerm regularly drains the UART FIFO into a RAM-based receive buffer (512 KiB on 2 MB models, 64 KiB on 1 MB models), including during tilemap erase and scroll operations. Screen clearing uses Z80 block transfers, and bank switching uses the Z80N NEXTREG instruction.

For Retrocampus, connect to `bbs.retrocampus.com`, port 23, using Telnet mode. On the BBS, select 6 (DOS CP437 with echo) or 7 (without echo).

The public ANSI/CP437 Retrocampus menu was captured and replayed six times through the emulated UART at 115200 baud. All 24 rows of the final screen matched the original text byte for byte, with zero RX overflow errors. Wi-Fi connection was also verified in JNEXT. Managed TCP connections use standard AT mode (`AT+CIPMODE=0`), with +IPD reception and AT+CIPSEND transmission. This prevents the ESP firmware's automatic reconnection behavior in transparent mode. The direct AT terminal remains available for manual AT commands.
