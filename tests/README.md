# Standalone regression provenance

The desktop listing and search decoders depend on the matching SrvrOS
worker headers. Run `make test-widgets test-file-search test-desktop-chooser`
from the OS checkout. Check equal inodes on different devices, two names
for the same pair and missing identity fields. Row keys serve selection
only. Callers retain the original device and inode for file operations.

On Dec 31, 2026 all 34 Linux core CTest cases and the matching SrvrOS
desktop suite passed with local changes over UI `7ddcbd3e60e`, OS
`1e15e25987f` and Apps `ad5f2b90788`, ports `5e4a4205183`.
The guest checks covered file transfers, chooser navigation and search.

The widget, text, editor, UI-router and theme fixtures and archive-boundary
checker originate in SrvrOS `e376669c` under `tools/`. They run the actual core
sources in this standalone package, not mock controls. Keep matching behavioral
fixes synchronized with the OS fixtures; shared key/calendar/image contracts are
also compared automatically when the OS tree is present.

`test_sdl3.c` is the adapter-specific fixture. It creates a real SDL window and
injects typed SDL events into the same dispatch function used by the showcase.
CTest uses SDL's dummy backend. Native Cocoa, Windows and WSLg driver smoke and GUI checks remain separate
evidence. Synthetic events do not establish physical input acceptance.
Clipboard text is saved/restored by this fixture, and all allocations/window
resources are retired on the successful path. Assertions are enabled in Release.

The SDL3 suite also exercises UTF-8 preedit selection and cancellation,
client decoration hit regions, BMP decoding and replacement, focus announcements
and asynchronous file selection. The picker fixture covers inline and threaded
completion, including callbacks after owner teardown. It opens no native dialog
in CTest. Run `test_sdl3_picker --native` separately to choose a known BMP or
cancel. See the [host service table](../docs/host-showcase.md#host-services)
for the driver and provider combinations actually exercised.
