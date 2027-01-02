# UniverseOS desktop applications

The current graphical desktop is rendered by the kernel framebuffer driver and uses the PS/2 polling input path. Five launchers are available in the bottom dock: Files, Terminal, Clock, Notepad and Settings.

## Files

The Files app lists built-in demonstration files and boot-packaged wallpaper modules. The ordinary demo files and Notepad content are RAM-backed; Notepad saves do not survive reboot. Wallpaper modules are supplied by Limine from files packaged in the ISO, not browsed from a writable disk.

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

The Clock app reads the CMOS real-time clock, handles BCD and 12/24-hour register formats, and displays kernel uptime. Its screen refreshes using PIT ticks. Settings can switch between 12-hour and 24-hour display and between YYYY-MM-DD and DD-MM-YYYY date formats. These preferences reset on reboot.

## Notepad

Notepad accepts printable keyboard input and line breaks, supports backspace, and has a Save control. Save copies the current text into a RAM-backed note visible in Files as `NOTES.TXT`. It does not survive reboot.

## Settings

Settings currently provides three built-in wallpaper choices, a shortcut to Files for selecting boot-packaged wallpaper images, 12/24-hour clock format, date display format, and a descriptive device-information panel. It does not yet provide hardware configuration, networking, power controls, or persistent preference storage.

## Input and window behavior

- Click an app icon in the bottom dock to launch it.
- Drag the title bar to move a window.
- Click the red title-bar control to close a window.
- Press Escape to close the current window; press Escape again to reopen Home.
- Use the keyboard in Terminal and Notepad.

These are kernel-resident prototype applications. User-mode processes, preemptive multitasking, a persistent VFS, storage drivers and USB input are not yet implemented.

## Packaged wallpaper images

UniverseOS requests wallpaper modules from Limine and includes sample image files in the boot ISO. The Files app lists these boot-provided images alongside built-in themes. Selecting one decodes and displays it as the desktop background.

- Supported format: plain-text Netpbm PPM (`P3`).
- Maximum image size: 256 × 256 pixels.
- Maximum file size: 1 MiB.
- Up to four wallpaper modules are listed.
- To add an image, place a `.ppm` P3 file in `boot/wallpapers/`, add a matching `module_path: boot():/boot/wallpapers/NAME.ppm` line under the UniverseOS entry in `boot/limine.conf`, then rebuild the ISO.

This is a boot-time file picker: it can choose files packaged in the ISO. It does not browse a USB drive or writable disk filesystem. JPEG and PNG decoding are not implemented.

## Rendering and typography

The desktop uses a built-in bitmap font with lowercase glyphs and additional punctuation. It does not currently provide scalable vector fonts, Unicode shaping, or font-file loading. The framebuffer renderer and window-management code run inside the kernel; the desktop apps are not independent user-mode processes.
