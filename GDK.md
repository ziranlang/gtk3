# GDK geometry

Import `ziran/gtk3/gdk`. Pass a record with the C `GdkGeometry` field names, a mask of `GDK_HINT_*` values and the requested integer width and height to `gdk_window_constrain_size`. It returns `{width, height}` for the two output parameters. Set all fields for each enabled hint. Call it on client dimensions in pixels, excluding the frame.

For example, `GDK_HINT_MIN_SIZE | GDK_HINT_RESIZE_INC` with `min_width=320`, `min_height=240`, `width_inc=8` and `height_inc=16` maps 643 × 123 to 640 × 240. An explicit base size can shift the increment grid. Position and gravity flags do not affect the dimensions.

Run `sh modules/gtk3/tests/geometry.sh` in the SDK to compare the ZX implementation with 960 results calculated by the installed GDK library. The test varies all size flags, bounds, aspect ratios and increments. The behavior reference is [GTK 3.24.49 GDK](https://github.com/GNOME/gtk/blob/3.24.49/gdk/gdkwindow.c#L4553-L4673) (LGPL-2.1-or-later), which credits FVWM, copyright 1993 Robert Nation. This is an independent C99 implementation for ZX.

## Window state events

`gdk_synthesize_window_state(window, unset_flags, set_flags)` updates the visible state immediately. Top-level and temporary windows queue a `GDK_WINDOW_STATE` event. Further transitions before delivery replace that event and preserve the net `changed_mask`, including zero when a change is reversed. Child and offscreen windows update their state without queuing this event.

## Input events

Pass a record with the event `type`, `window` and public fields of the corresponding `GdkEvent` union member. Use `hardware_keycode` for the physical key, `keyval` for the translated key and `sequence` for the touch sequence. Unsupported output parameters return `null`, so a valid zero remains distinguishable. `gdk_event_get_time` returns zero for events without timestamps.

Coordinates and centers return `{x, y}`. Root coordinates return `{x_root, y_root}`. Smooth scrolling returns `{delta_x, delta_y}` and discrete scrolling returns a direction. Pair measurements use local coordinates and angles in radians. Run `sh modules/gtk3/tests/events.sh` from the SDK for a differential test of event kinds, scroll directions and point pairs against GDK 3.24.49.

## Keyboard conversion

`gdk_keyval_name` resolves preferred spellings and formats Unicode key values as `U+` names. `gdk_keyval_from_name` accepts aliases such as `Next` and the `XF86` prefix for media keys. Unknown names yield `0xffffff`.

`gdk_keyval_to_unicode` and `gdk_unicode_to_keyval` translate historical key symbols and Unicode characters. The two conversions are asymmetric for keys such as Return. `gdk_keyval_convert_case` returns `{lower, upper}`. The individual case converters and predicates use the same mapping, including symbols without case and the zero key value. This is layout-independent conversion after the host has translated a physical key.

Run `python3 modules/gtk3/keymap.py` to regenerate the compact mapping tables with the pinned GDK library. The ZX client searches these tables without loading a host library. `sh modules/gtk3/tests/keymap.sh` compares a sample of historical key symbols, Unicode characters and special keys against the installed library.

## Queued event delivery

Use `gdk_event_handler_set(handler, data, notify)` to register a callback receiving `(event, data)`. Replacing or clearing it calls the previous `notify(data)`. A ZX host calls `gtk3_dispatch_event()` once per event turn. It returns false for an empty queue. The callback borrows the event for the duration of the call. Use `gdk_event_copy` to retain it. Reading the queue directly with `gdk_event_get` bypasses the handler.

This reuses the portable display queue. `tests/event-life.sh` compares handler replacement and delivery with the installed GDK 3.24.49 main context (LGPL-2.1-or-later). Automatic native event-loop integration remains separate.
