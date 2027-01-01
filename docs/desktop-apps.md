# UniverseOS desktop applications

The current graphical desktop is rendered by the kernel framebuffer driver and
uses the PS/2 polling input path. Four launchers are available in the bottom dock.

## Files

The Files app lists `README.TXT`, `WELCOME.TXT`, `SYSTEM.LOG`, and `NOTES.TXT`.
The first three contain built-in demonstration text. `NOTES.TXT` displays
the most recently saved Notepad content. This is a small in-memory demo VFS,
not a disk-backed filesystem; contents are lost on reboot.

## Terminal

The Terminal app accepts keyboard input and supports:

- `help` — list commands
- `ls` — list virtual files
- `clear` — clear the current output
- `date` and `time` — read the CMOS RTC
- `uptime` — show PIT tick-derived uptime
- `about` — show system identification
- `cat README.TXT` — print the built-in readme summary
- `echo TEXT` — echo text

## Clock

The Clock app reads the CMOS real-time clock, handles BCD and 12/24-hour
register formats, and displays kernel uptime. Its screen refreshes once per
second using PIT ticks.

## Notepad

Notepad accepts printable keyboard input and line breaks, supports backspace,
and has a Save control. Save copies the current text into a RAM-backed note
that is visible as `NOTES.TXT` in Files. It does not survive reboot.

## Input and window behavior

- Click an app icon in the bottom dock to launch it.
- Drag the title bar to move a window.
- Click the red title-bar control to close a window.
- Press Escape to close the current window; press Escape again to reopen Home.
- Use the keyboard in Terminal and Notepad.

These are kernel-resident prototype applications. User-mode processes,
preemptive multitasking, a persistent VFS, storage drivers and USB input are
not yet implemented.


## Desktop polish update

- Five distinct dock icons launch Files, Terminal, Clock, Notepad and Settings.
- Keyboard edits redraw the existing window in place rather than restoring and
  recapturing the desktop save-under buffer on every character. Window dragging
  still restores and captures the background to prevent trails.
- Settings offers Aurora, Midnight and Ember system wallpapers. "Choose from
  Files" opens the Files app, where the three built-in `.WALL` entries apply
  the selected theme.
- The wallpaper picker currently lists built-in theme definitions only.
  Arbitrary user image files cannot yet be loaded because UniverseOS has no
  disk-backed filesystem or bitmap decoder.
- Clock layout spacing was improved and large clock digits use an explicit
  top-to-bottom glyph bit order.


## Custom wallpaper files

UniverseOS now requests wallpaper modules from Limine and includes three
sample image files in the boot ISO. The Files app lists these boot-provided
images alongside the built-in themes. Selecting one decodes and displays it
as the desktop background.

- Supported format: plain-text Netpbm PPM (`P3`).
- Maximum image size: 256 × 256 pixels.
- Maximum file size: 1 MiB.
- Up to four wallpaper modules are listed.
- To add an image, place a `.ppm` P3 file in `boot/wallpapers/`, add a
  matching `module_path: boot():/boot/wallpapers/NAME.ppm` line under the
  UniverseOS entry in `boot/limine.conf`, then rebuild the ISO.

This is a boot-time file picker: it can choose files packaged in the ISO.
It does not yet browse a USB drive or a writable disk filesystem. JPEG and
PNG decoding are not implemented.


## Typography and visual refresh

- Added a shadowed text helper for clearer contrast over gradients.
- Increased the desktop brand wordmark to a larger bitmap scale.
- Added sparse wallpaper star accents and refined the top system bar.
- Refined dock contrast, outlines and spacing; updated click hit targets to match
  the new icon positions.
- Refined the application title bar with a larger gradient and shadowed title.
- The current typeface remains the built-in 5×7 bitmap font; a scalable vector
  font or a full Unicode font renderer has not been added.


## Typography and desktop visual refresh (2027-01-01)

The built-in framebuffer font now includes dedicated lowercase glyphs and additional punctuation, allowing sentence-case interface copy instead of forcing all labels into uppercase. Desktop and window headings use a larger bitmap scale for clearer hierarchy. The home screen uses a framed welcome panel, accent rails, and separated app rows to improve grouping and readability. This remains a compact built-in bitmap renderer; scalable vector fonts, Unicode shaping, and font-file loading are not yet implemented.


## Settings app update (2027-01-01)

The launcher application is named **Settings**. It currently provides three
built-in wallpaper choices, a shortcut to the Files app for selecting packaged
wallpaper images, and a small device-information panel identifying the
x86-64 UniverseOS prototype. The information panel is descriptive; it does not
yet expose configurable hardware, date/time, networking, or power controls.
The clock text renderer now uses the same top-to-bottom glyph bit order at
every text scale to prevent large clock text from being drawn upside down.


## Clock and Settings controls (2027-01-01)

The Clock app now uses a dedicated vertically corrected glyph-rendering path
for its enlarged time and date labels. Settings adds working clock preferences:
toggle between 24-hour and 12-hour time, and switch the date display between
YYYY-MM-DD and DD-MM-YYYY. These preferences are runtime settings and reset
when the system reboots. Settings also retains the three built-in wallpapers
and the boot-packaged wallpaper picker. Device details remain informational;
hardware configuration, persistent preference storage, and arbitrary disk
wallpaper browsing are not implemented.
