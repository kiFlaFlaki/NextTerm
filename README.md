# NextTerm for ZX Spectrum Next

**NextTerm** is a BBS terminal for the ZX Spectrum Next and its built-in ESP Wi-Fi module. It provides an 80-column ANSI/CP437 display, 40-column ATASCII and C64 PETSCII graphics, an editable phonebook, a direct AT terminal, XMODEM and ZMODEM transfers, and a 512 KiB text buffer with TXT export and scrollback.

[Download NextTerm.nex](NextTerm.nex?raw=true) and launch it from the NextZXOS browser.

## Screenshots

Select an image to see it at full size.

| Main menu | Dialing directory |
|:---:|:---:|
| [![NextTerm main menu with terminal settings and buffer controls](docs/screenshots/main-menu.png)](docs/screenshots/main-menu.png) | [![Phonebook with sample entries, connection modes and saved encodings](docs/screenshots/directory.png)](docs/screenshots/directory.png) |
| **Online menu** | **File transfer** |
| [![Online session with local echo, encoding and buffer usage](docs/screenshots/online.png)](docs/screenshots/online.png) | [![XMODEM and ZMODEM download and upload options](docs/screenshots/transfers.png)](docs/screenshots/transfers.png) |

These previews use the NextTerm v1.02 menu code and font with sample data. The dialing directory shows 12 example entries. The [downloadable phonebook](NEXTTERM.DIR?raw=true) contains five BBS entries.

## Getting started

1. Copy `NextTerm.nex` to a directory on your SD card.
2. Select the file in the NextZXOS browser and press ENTER. You can also use `.nexload NextTerm.nex`.
3. If the ESP is disconnected from Wi-Fi, select **W** (Configure Wi-Fi) and enter your SSID and password.
4. Select **C** to connect directly or **P** to open the phonebook. Enter the hostname (e.g. `bbs.example.org`) or IP address, port and connection mode. Telnet is the default mode. Raw mode provides a direct TCP connection.

If a connection fails or a BBS session ends, NextTerm keeps the last screen visible and shows **OFFLINE**. Press any key to return to the main menu. NextTerm never reconnects automatically.

Next core 3.1.5 or later is required for the dedicated keyboard keys. The ESP must have AT firmware and its UART configured for 115200 baud, 8N1. NextTerm uses UART 0 (ESP), AT commands and standard TCP mode. Wi-Fi credentials are sent to the ESP module. The phonebook stores connection details only.

## Keyboard

| Key | Function |
|---|---|
| EDIT or CAPS SHIFT + 1 | Online menu |
| DELETE or CAPS SHIFT + 0 | Backspace (ASCII 8) |
| . , ; " | Period, comma, semicolon, quotation mark |
| Arrow keys | ANSI cursor movement, or one-line scrolling in history |
| CAPS SHIFT + Up / Down or CAPS SHIFT + 3 / 4 | Page Up / Page Down on an ANSI BBS |
| TRUE VIDEO | Open history and scroll up one page |
| INV VIDEO | Scroll down one page in history |
| ENTER | CR |
| CAPS SHIFT | Uppercase letter |
| CAPS LOCK | Toggle uppercase/lowercase |
| SYMBOL SHIFT | Spectrum keyboard symbols |
| CAPS SHIFT + SYMBOL SHIFT + letter | Ctrl-A through Ctrl-Z |
| EXTEND (left of SPACE) or CAPS SHIFT + 9 | ESC (ASCII 27) |
| BREAK | Ctrl-C in the terminal, cancel a menu or file transfer |

Press **B** on the main menu or **EDIT → B** while online to toggle the terminal bell in ANSI, ATASCII and PETSCII. Both menus share the same setting. The bell starts **ON** each time you launch NextTerm and keeps its setting between connections. When the bell is on, two blank spaces separate the **B** from the clock.

The online menu lets you toggle local echo, open the file transfer menu or disconnect. Returning to the terminal restores the previous screen contents and cursor position.

## Terminal encoding

Press **T** in the main menu to cycle through ANSI/CP437, ATASCII and PETSCII. The encoding line shows the current selection. **EDIT → T** switches encoding during a connection and clears the live screen. Direct calls use the current selection. Dialing a phonebook entry with a saved encoding changes the current selection before connecting. Changing it during a session leaves the saved entry untouched. ANSI/CP437 is the startup default. Direct AT commands and local menus use the standard display.

## ATASCII

ATASCII uses 40 × 24 double-width cells with light cyan text on a blue-green background and black borders above and below. The colors match a PAL Atari reference screen as closely as the Next’s RGB333 palette allows. Inverse video swaps the two colors. It supports the Atari graphics set, inverse video, escaped control glyphs, cursor movement, tab stops, screen clearing, line and character editing, and the buzzer. Select ATASCII on the BBS as well. Choose Raw for a plain TCP server or Telnet for a Telnet server.

| Key | ATASCII output |
|---|---|
| ENTER | End of line (155) |
| DELETE | Backspace (126) |
| Arrows | Cursor movement (28–31) |
| EXTEND | Escape (27). Follow with an arrow to print its symbol. |
| CAPS SHIFT + SYMBOL SHIFT + A–Z | Graphic codes 1–26 |
| CAPS SHIFT + SYMBOL SHIFT + 0 | Heart (0) |
| CAPS SHIFT + SYMBOL SHIFT + 9 | Toggle inverse typing |
| CAPS SHIFT + SYMBOL SHIFT + 8 | Clear screen |
| CAPS SHIFT + SYMBOL SHIFT + 7 / 6 | Insert / delete character |
| CAPS SHIFT + SYMBOL SHIFT + 5 | Tab |

Scrollback and TXT export retain plain text with approximate symbols for graphics. Use **EDIT → F** for binary transfers in ATASCII mode. Automatic ZMODEM detection runs in ANSI mode.

## PETSCII

Press **T** twice from ANSI to select **PETSCII 40×25** before connecting. Select Commodore 64 or PETSCII on the BBS. Use Raw for a plain TCP port or Telnet for a Telnet port. NextTerm advertises C64 and 40×25 when the Telnet server requests the terminal type and dimensions.

The display starts in uppercase/graphics mode with light blue lettering on black. It supports all 16 C64 text colors, including dark blue ($1F), plus reverse video, suits, line drawing, blocks, shading, cursor controls, HOME, clear, insert, delete and BEL. The BBS can change the whole screen to mixed case with byte 14 and restore uppercase/graphics with byte 142. The glyphs are hand-drawn approximations.

| Next key | PETSCII output |
|---|---|
| A–Z | Uppercase letters in graphics mode, lowercase in mixed case |
| CAPS SHIFT + letter | Shifted graphics or uppercase in mixed case |
| ENTER / DELETE | RETURN (13) / DEL (20) |
| Arrows | C64 cursor movement |
| CAPS SHIFT + SYMBOL SHIFT + letter | Commodore-key graphics |
| CAPS SHIFT + SYMBOL SHIFT + 1–8 | Black, white, red, cyan, purple, green, blue, yellow |
| CAPS SHIFT + SYMBOL SHIFT + 9 / 0 | Reverse on / off |
| CAPS SHIFT + SYMBOL SHIFT + SPACE | Toggle the alternate number shortcuts locally |
| Alternate 1–8 with both shifts | Orange, brown, light red, dark gray, gray, light green, light blue, light gray |
| Alternate 9 / 0 with both shifts | Send mixed-case / uppercase-graphics mode |

Key commands are sent to the BBS. Use **EDIT → E** for local echo if the remote end does not echo them. Scrollback and TXT exports keep readable text and approximate graphics. Start transfers manually with **EDIT → F**.

## Direct ESP / AT terminal

Press **A** in the main menu. This mode connects keyboard input and terminal output directly to the ESP UART at 115200 baud, 8N1, without Telnet negotiation. Enter AT commands manually, such as `AT`, `ATE0`, `AT+GMR` or `AT+CIPSTATUS`. ENTER sends CR+LF, and ESP responses appear on the screen. CAPS LOCK lets you enter uppercase commands.

- **BREAK** sends the `+++` escape sequence with guard intervals of at least one second before and after it to exit transparent mode.
- **EDIT**, then **E**, toggles local echo. If the ESP echoes your keystrokes (ATE1), turn off local echo.
- **EDIT**, then **F**, opens the file transfer menu if the ESP is manually connected in transparent TCP mode.
- **EDIT**, then **Q**, returns to the main menu. The ESP connection remains under your manual control. Disconnect it before exiting when necessary.

Entering ATE0, AT and AT+GMR, receiving valid ESP responses and returning to the main menu were verified in the JNEXT emulator.

## Phonebook

Press **P** to open the dialing directory. Type an entry number (1–24) and press **ENTER**, or press **C** for the number prompt. Both methods switch to the entry’s saved encoding before connecting. Telnet appears in green and Raw in yellow. A trailing `~` marks a shortened name or host. Edit shows the full values.

Use **A** to add an entry, **E** to edit it or **D** to delete it. In Edit, use **DELETE** to change a prefilled field. Press **ENTER** to confirm each field or **BREAK** to cancel.

After Mode, choose **Encoding** with the arrow keys or a number, then press **ENTER** to save.

| Key | Encoding |
|---|---|
| 1 | ANSI / CP437 (80×30) |
| 2 | ATASCII (40×24) |
| 3 | PETSCII (40×25) |
| 0 | Menu — follow the current terminal setting |

New entries default to the current encoding. Older phonebooks open with **Menu** for each entry. Edit an entry to assign a fixed encoding.

NextTerm saves `NEXTTERM.DIR` in the current SD directory. The first save upgrades an older phonebook from NTD1 to NTD2. `NEXTTERM.BAK` holds the previous version and is replaced on each save. Older NextTerm releases cannot read NTD2.

## File transfers

The status bar shows the selected transfer mode. NextTerm starts with **ZMODEM** (download, option 4). In the transfer menu, press **ENTER** to use the displayed mode or **1–6** to select and start another mode. **UP** means upload and **DL+CR** sends ENTER before downloading. An automatic ZMODEM download selects option 4 again.

Prepare the corresponding transfer on the remote BBS first. Press EDIT and select **F**. Downloads are grouped on the left with cyan keys and uploads on the right with green keys. Press **B** to go back or **BREAK** to cancel a transfer.

- **1** XMODEM download. Supports 128-byte and 1024-byte blocks, CRC-16 and checksum.
- **2** XMODEM upload (128-byte blocks).
- **3** XMODEM-1K upload (1024-byte blocks with CRC).
- **4** ZMODEM download, including multiple files. A ZMODEM initiation sequence also triggers a download automatically from the terminal, including sequences split across TCP packets.
- **5** ZMODEM upload. Enter the filename on the SD card.
- **6** XMODEM download + ENTER. Use this when the BBS is waiting for ENTER to start its sender, such as the Outsoftware XMODEM 1K/CRC start screen. NextTerm sends ENTER after opening the destination file, then starts the XMODEM handshake. If the BBS sender is already running, select **1**.

The transfer screen shows the current handshake attempt while waiting for the XMODEM sender and a live byte counter as blocks are successfully received or acknowledged. XMODEM downloads first request CRC mode, retry the handshake, then fall back to the original checksum mode if the sender requires it. Telnet transfers request binary mode in both directions. If an XMODEM packet fails validation, the receiver also retries without Telnet byte decoding for compatibility with BBSes that send unescaped binary data. Every accepted block must pass its CRC or checksum. Packet errors report the header, received length or checksum and any detected UART error.

XMODEM requires you to enter the output filename manually. The final block may contain 0x1A padding because XMODEM does not communicate the original file length. ZMODEM communicates the filename and file size, supports CRC-16 and CRC-32 verification during downloads, and supports retrying from a requested position within the same transfer. Uploads use compatible CRC-16 framing.

During a ZMODEM download, NextTerm displays the current filename, a live progress bar with received and total bytes, and a second bar showing cumulative batch progress and completed file count. When the sender omits batch totals, NextTerm also checks the recent BBS transfer prompt for the announced file count and byte size. If no total is available, it is shown as `?`. NextTerm waits for ENTER or BREAK after an automatic transfer so the BBS cannot immediately clear the result.

Existing files are protected from overwriting. If a ZMODEM filename already exists, NextTerm downloads to a new name such as `01-FILE.NEX`. Cancelled transfers remove incomplete files. ZMODEM downloads accept plain filenames up to 255 bytes and reject paths and remote commands.

## Text buffer and status bar

The **512 KiB (524,288-byte)** buffer automatically captures received text and visible local echo as they appear in the terminal. ANSI control sequences are omitted, while CP437 characters and CR+LF line endings are preserved. When the buffer fills up, the newest data replaces the oldest data. The buffer remains available between connections while NextTerm is running.

Options **H**, **S** and **X** are available from the main menu and the online EDIT menu.

- **H** View text history. Reception continues in the background.
- **S** Save the current contents to a `.TXT` file on the SD card. The `.txt` extension is added automatically when omitted.

Existing files are protected from overwriting.
- **X** Clear the buffer after confirmation. Capture resumes automatically with the next received text.

**TRUE VIDEO** and **INV VIDEO** scroll local history by one page. During a live ANSI session, **CAPS SHIFT + Up** and **CAPS SHIFT + Down** send Page Up (`ESC [ 5 ~`) and Page Down (`ESC [ 6 ~`) to the BBS. **CAPS SHIFT + 3** and **CAPS SHIFT + 4** do the same. In history, ATASCII, PETSCII and direct AT mode, both combinations page through local history instead. In the history viewer, the up/down arrows scroll one line at a time. EDIT, ESC, BREAK or ENTER returns to the live screen.

The bottom status bar displays CONNECTED or OFFLINE, the connected hostname (including manual AT+CIPSTART connections), connection duration, the selected emulation (ANSI, ATASCII or PETSCII, with ASCII shown in direct AT mode), the HISTORY indicator while browsing and the time from the NextZXOS RTC. The connection timer and clock advance every second using system frames (50/60 Hz), with the clock synchronized to the RTC. Long hostnames are shortened with a `~` so that all fields fit. If the RTC is unavailable, the clock displays `--:--:--`. Direct AT mode recognizes the CONNECT and CLOSED notifications from the ESP.

## ANSI display

The hardware tilemap is 80 × 32 characters, with 30 terminal rows, a permanent blank separator row, and the bottom status bar. The bar's blue background extends one pixel into the separator row above the text. Supported ANSI/VT100 features include:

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

On a 2 MB Next, the 512 KiB text buffer uses 16 KiB banks 48–79, and the 512 KiB UART receive buffer uses banks 80–111. On a 1 MB Next, the text buffer uses banks 16–47 and the 64 KiB UART receive buffer uses banks 12–15. Banks 10 and 11 are used with Layer 2 disabled. Bank 10 contains the menu and directory screens, ZMODEM metadata parser, keyboard scanner and ATASCII and PETSCII renderers and bank 11 holds incoming TCP data during AT send operations. Sustained high-speed reception may overflow the smaller UART buffer on 1 MB models.

## Technical references

- [PETSCII code charts](https://en.wikipedia.org/wiki/PETSCII)
- [C64 character sets and control codes](https://style64.org/petscii/)

- [ATASCII characters and control codes](https://en.wikipedia.org/wiki/ATASCII)

- [ZX Spectrum Next User Manual](https://explorer.specnext.dev/documentation/manual/rev3/chapter/22)
- [SpecNext Wiki – tilemap](https://wiki.specnext.dev/Tilemap)
- [ESP-AT – TCP/IP AT commands](https://docs.espressif.com/projects/esp-at/en/release-v2.3.0.0_esp32c3/AT_Command_Examples/TCP-IP_AT_Examples.html)
- [ZMODEM specification](https://github.com/mtatton/zmodem_docs/blob/master/synchro/zmodem.txt)
- [font8x8, public domain](https://github.com/dhepper/font8x8), Daniel Hepper, Marcel Sondaar and IBM VGA font.

## Testing

Run the PETSCII host checks with `cc -std=c99 -Isrc tests/petscii.c -o /tmp/pet && /tmp/pet`. These cover screen code mapping, character sets, editing, scroll bounds, keyboard translation and color shortcuts.

- z88dk 2.4 successfully generates a NEX V1.1 file with entry address 0x8000 and four loaded 16 KiB banks, including the bitmap font and the ZMODEM metadata parser.
- JNEXT 1.5.19 tests verified the rendered NEX screen, punctuation, DELETE/Backspace, Wi-Fi join through the emulated ESP module, and adding, reading and deleting phonebook entries using emulated esxDOS. The EXTEND and CAPS SHIFT + 9 shortcuts were verified to produce ASCII 27.
- The ANSI parser was tested for cursor movement, SGR colors, insertion and deletion, autowrap, scrolling regions and the alternate screen.
- XMODEM, XMODEM-1K and ZMODEM were tested in both directions against lrzsz 0.12.20 through a host-side test interface. ZMODEM downloads were also verified with both CRC formats and multiple files, including the cumulative byte count and completed file count. A two-file ZMODEM batch was also received through the emulated ZX Next UART. Both SD files matched byte for byte, and the final display showed both progress bars complete and `Files 2/2`.
- XMODEM reception was additionally verified on the emulated Z80N through a simulated ESP UART connection, including queued BBS text, Telnet binary negotiation, a CRC error and retransmission, duplicate blocks, both block sizes, the progress counter and byte-exact SD file output. Both Telnet-escaped and unescaped binary senders completed byte-exact downloads. The host tests also cover the checksum fallback.

Physical ZX Spectrum Next testing of live TCP connections, the keyboard and file transfers remains pending, as behavior can depend on the installed ESP firmware.

An earlier 256 KiB buffer version received 273,000 bytes at 115200 baud in JNEXT. The saved 262,144-byte file matched the most recent content byte for byte, with zero UART data loss. Scrollback navigation, clearing the buffer and resuming capture, RTC and connection status were also verified.

The 512 KiB version was tested by filling the buffer with 557,600 bytes and saving the last 524,288 bytes. Exports from both memory-bank layouts (1 MB and 2 MB Next) matched the expected contents byte for byte. Standard TCP reception in +IPD packets and the switch to OFFLINE after CLOSED were also verified.

## Audible BEL

A received ANSI BEL (ASCII 7, Ctrl-G) plays a short AY tone at approximately 1 kHz. The hardware sound envelope automatically fades the tone while reception and rendering continue. BEL at the end of an OSC sequence terminates the command. JNEXT testing measured a 996 Hz AY tone that faded automatically.

## License

NextTerm is released under the [MIT License](LICENSE). The [font8x8](https://github.com/dhepper/font8x8) glyphs are in the public domain.
