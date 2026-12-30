# GDK geometry

Import `ziran/gtk3/gdk`. Pass a record with the C `GdkGeometry` field names, a mask of `GDK_HINT_*` values and the requested integer width and height to `gdk_window_constrain_size`. It returns `{width, height}` for the two output parameters. Set all fields for each enabled hint. Call it on client dimensions in pixels, excluding the frame.

For example, `GDK_HINT_MIN_SIZE | GDK_HINT_RESIZE_INC` with `min_width=320`, `min_height=240`, `width_inc=8` and `height_inc=16` maps 643 × 123 to 640 × 240. An explicit base size can shift the increment grid. Position and gravity flags do not affect the dimensions.

Run `sh modules/gtk3/tests/geometry.sh` in the SDK to compare the ZX implementation with 960 results calculated by the installed GDK library. The test varies all size flags, bounds, aspect ratios and increments. The behavior reference is [GTK 3.24.49 GDK](https://github.com/GNOME/gtk/blob/3.24.49/gdk/gdkwindow.c#L4553-L4673) (LGPL-2.1-or-later), which credits FVWM, copyright 1993 Robert Nation. This is an independent C99 implementation for ZX.

## Input events

Pass a record with the event `type`, `window` and public fields of the corresponding `GdkEvent` union member. Use `hardware_keycode` for the physical key, `keyval` for the translated key and `sequence` for the touch sequence. Unsupported output parameters return `null`, so a valid zero remains distinguishable. `gdk_event_get_time` returns zero for events without timestamps.

Coordinates and centers return `{x, y}`. Root coordinates return `{x_root, y_root}`. Smooth scrolling returns `{delta_x, delta_y}` and discrete scrolling returns a direction. Pair measurements use local coordinates and angles in radians. Run `sh modules/gtk3/tests/events.sh` from the SDK for a differential test of event kinds, scroll directions and point pairs against GDK 3.24.49.
