# GTK 3 views for ZX

Import `ziran/gtk3/view`. `gtk3_cell_intersects(x,y,width,height,ax,ay,aw,ah,nx,ny,nw,nh)` returns 1 for positive-area overlap with the allocated icon or name rectangle and 0 otherwise. Use bin-window coordinates throughout. Empty renderers and padding between renderers do not count. A file browser or photo picker can supply its measured allocations directly.

The behavior reference is [GTK 3.24.49 gtkiconview.c](https://github.com/GNOME/gtk/blob/3.24.49/gtk/gtkiconview.c) (LGPL-2.1-or-later). This independent BSD implementation uses ZX values. The SDK UI and raster packages do not own GTK renderer selection. Linking GTK would require a host display and GObject. No GTK code or binary ABI is included.

## Install with Ziran

Add the registry dependency to `ziran.toml`.

```toml
[dependencies]
"ziran/gtk3" = "latest"
```

Run `ziran update` and then `ziran install` from the application directory. Commit `ziran.lock` to reproduce the resolved build. Check its `commit` field when using new APIs. The registry advances separately from Git, so `latest` can lag behind this checkout.

```c
#include <zx.h>

double overlaps_icon(void) {
  Value intersects = zx_import("ziran/gtk3/view", "gtk3_cell_intersects");
  return zx_number(zx_call(intersects, 0, 0, 5, 5, 4, 4, 8, 8, 0, 14, 20, 8));
}
```

## Model-backed views

[The C99 file view](tests/views.c) shares a store between a grid and a tree. Bind the grid with `gtk_icon_view_new_with_model(store)`, then set `gtk_icon_view_set_text_column(grid,0)` and `gtk_icon_view_set_pixbuf_column(grid,1)`. Supply a ZX image resource or an object with `src`, `width` and `height` for the pixbuf. The fixture imports an embedded resource through [picture.ts](tests/picture.ts).

For a tree, append `gtk_tree_view_column_new_with_attributes("Name",gtk_cell_renderer_text_new(),"text",0)` to the view. The constructor takes one attribute pair. Add further bindings with `gtk_cell_layout_add_attribute`. A cell data callback receives `(layout,cell,model,iter,data)` after the attributes are applied. Set all per-row overrides each time because the renderer is reused. Toggle cells emit `toggled` with the path string. Apply the resulting change to the store in your handler.

Render the allocated widget or its window before querying geometry. Painting replaces manual rectangles for configured views. An icon hit returns the renderer object in `cell`. Visible ranges return `{start,end}` or null. Each view keeps its own selection. Rendering uses vertical icon cells, a default item width of 100 pixels, estimated text sizes and uniform tree rows. Set explicit sizes when targeting other metrics. Run `python3 modules/gtk3/tests/window.py --views` in the SDK for the private display test.

## Accessibility

Use `gtk_widget_get_accessible(widget)` to traverse the widget tree with `atk_object_ref_accessible_child`. Icon children expose their captions through `atk_text_get_text(icon,0,-1)`. A tree lists visible column headers first, followed by cells in row order. `atk_table_ref_at(view,row,column)` addresses a cell directly. Keep a reference across model reorders and check `ATK_STATE_DEFUNCT` after deletion. Query a fresh state or relation set after changes.

`atk_selection_ref_selection` indexes selected children. `atk_selection_add_selection` takes a child index. Use `atk_table_add_row_selection` for multi-column trees. Connect `selection-changed` on the accessible view to follow selection changes.

`atk_object_ref_relation_set` returns the accessible object's live set. Add a label with `atk_relation_set_add(set, atk_relation_new([labelAccessible], 1, 4))`. Relations are directional. Adding the same type merges distinct targets into the first relation. ZX uses widget targets for `LABELLED_BY` (4) and `DESCRIBED_BY` (14).

`python3 tests/inventory.py --accessibility-imports /usr/bin/thunar` checks direct imports against declarations. Thunar 4.20.2 imports six ATK calls and `gtk_widget_get_accessible`. `tests/accessiblemore.sh` compares these calls with GTK 3.24.49 and ATK 2.56.2 (LGPL-2.1-or-later) on private Xvfb. The adapter reuses ZX arrays, object identity and paint signals without linking either native library.

ZX receives roles, names, descriptions, label references and selection on painted controls. The module implements a subset of ATK in portable values. Platform screen reader integration depends on the ZX host.

## File grid input

With `GTK_SELECTION_MULTIPLE`, start a drag on the grid background to select intersecting renderer cells. Hold Ctrl to toggle against the selection at press time. Moving back over a cell restores its original state. Shift extends a selection over grid rows and columns. Arrow keys, Home, End and page keys move the cursor. Ctrl keeps selection independent of cursor movement. Enter activates the focused item.

Use `gtk_icon_view_scroll_to_path(grid,path,use_align,row_align,col_align)` to reveal a file. With alignment enabled, 0, 0.5 and 1 place its padded allocation at the start, center and end of each axis, subject to the scroll limits. A request before first layout follows the row through reordering. The rendered grid also handles wheel input. Dragging past an edge scrolls on pointer motion. Continuous timed scrolling while stationary is outside this implementation.

## Manual geometry

Create `gtk_icon_view_new()` or `gtk_tree_view_new()`. Supply each visible row in model order with `gtk3_append_row(view, [gtk3_rectangle(x,y,w,h), ...])`. The returned zero-based row index is its path. Use renderer allocations for icons and contiguous background rectangles for tree columns, in left-to-right order. Rebuild the rows when the layout changes.

`gtk_icon_view_get_item_at_pos(view,x,y)` returns null for a miss or a record with `path` and `cell` (renderer index). `gtk_icon_view_get_path_at_pos` returns only the index or null. `gtk_tree_view_get_path_at_pos` returns null or a record with `path`, `column`, `cell_x` and `cell_y`. Treat path zero as a hit. The flat tree model uses the preceding row at shared boundaries. GTK's internal tree shape can affect ties in larger models.

Use `gtk_icon_view_set_selection_mode` on the view or `gtk_tree_selection_set_mode` on `gtk_tree_view_get_selection(view)`. Both support NONE, SINGLE (default), BROWSE and MULTIPLE through the `GTK_SELECTION_*` constants. Use the corresponding `select_path`, `unselect_path`, `path_is_selected`, `select_all` and `unselect_all` functions. Widget visibility, sensitivity and size requests are local state. General GObject introspection remains outside this entry.

Run `modules/gtk3/tests/check.sh` from the SDK to compare allocations, hits and selection against the installed GTK 3 development library under Xvfb. See also [GTK tree view](https://github.com/GNOME/gtk/blob/3.24.49/gtk/gtktreeview.c) and [tree selection](https://github.com/GNOME/gtk/blob/3.24.49/gtk/gtktreeselection.c).

## Drag selection and scrolling

For multiple selection call `gtk3_rubberband_begin(view,x,y,additive)` on pointer down, `gtk3_rubberband_update(view,x,y)` on each motion and `gtk3_rubberband_end(view)` on release. Pass bin-window coordinates. An additive drag toggles intersections against the initial snapshot. A replacement drag starts empty. Each allocated renderer is tested separately, including when dragging up or left. The tree selection range calls accept inclusive endpoints in either order.

Use `gtk3_set_row_cells(view,path,cells)` to remeasure without losing selection and `gtk3_clear_rows(view)` when replacing the model. `gtk3_set_scroll_offsets(view,x,y,headerHeight)` supplies scroll adjustments and the tree header height for coordinate conversions. Icon cell rectangles are returned in widget coordinates. Pass a renderer index, or null for the union of supplied allocations plus item padding. Tree background rectangles stay in bin-window coordinates. `gdk_rectangle_intersect` returns null when there is no positive area. `gdk_rectangle_union` returns the bounding rectangle.

## Controls and inventory

Boxes hold ordered children. `gtk_widget_show_all` respects `no_show_all`, and `gtk_widget_is_sensitive` and `gtk_widget_is_visible` include ancestor state. Removing a child detaches its parent. Labels, entries, buttons and toggle buttons expose text or activation state. Adjustments clamp values to the scrollable extent and can reveal a page interval. Constructing controls creates portable state. Render a window explicitly to mount its controls.

`python3 modules/gtk3/tests/inventory.py --list` compares generated declarations from every package entry to unique function, method and constructor identifiers in Debian's Gtk-3.0.gir and Gdk-3.0.gir for [GTK 3.24.49](https://gitlab.gnome.org/GNOME/gtk/-/tree/3.24.49) (LGPL-2.1-or-later). The script checks both file digests. It lists signals, properties, virtual methods, constants and function macros separately as unassessed. Registration alone does not establish behavior, signature parity or binary compatibility.

`python3 modules/gtk3/tests/exports.py` builds and runs a ZX client that checks every registered GTK function is callable and enforces a 90% floor against the pinned GTK inventory. `python3 modules/gtk3/tests/properties.py` compares defaults and boolean changes against installed GTK on a private display in the C locale. `sh modules/gtk3/tests/check.sh` checks behavior including tree traversal, selection filters, page ordering, list and flow selection, combo-box identity, spin-button wrapping and Unicode edits.

At [aac5a9c](https://git.waozi.xyz/ziran/gtk3/commit/aac5a9cd63ec47aea4d8a49210e2fea61881b7fc), the ZX client resolved 3,557 of 3,937 GTK functions (90.35%). The remaining 380 include native embedding, GL contexts and theme APIs. GDK is counted separately. Run `sh modules/gtk3/tests/all.sh` from the SDK for the export gate, native comparisons and private-window interaction tests.

Store varargs use a flat array such as `[0, "file", 1, 42, -1]`. Constructors take the column count and a type array. Tree row drags use a selection record with `target` set to `GTK_TREE_MODEL_ROW`. Drops copy the subtree into the same unsorted model. Deleting the source is a separate step. List and flow boxes accept arrays or models with an `items` array and an `items-changed` signal. Container child setters take a property record, and getters take an array of names. Event routing uses portable GDK records, with `widget` or `window.widget` identifying the target. `gtk_get_current_event_state` returns the modifier mask or null.

The portable control layer reuses the widget, adjustment, signal, model and layout code in this module. `properties.txt` records GTK 3.24.49 defaults, with `~` representing spaces. `constructors.txt` lists constructors, their shared base and argument names. These tables describe supported state and drive `generate.py`. The generator emits typed C99 adapters and the declaration and registration blocks in `view.c`. Run it from the SDK with `python3 modules/gtk3/generate.py`, then `npm run format -- modules/gtk3/generated.h modules/gtk3/view.c` and `python3 tools/module-bindings.py modules/gtk3`. Building a consumer requires neither Python nor GTK.

Use `gtk_tree_view_map_expanded_rows` to visit expanded model paths. The selection filter receives `(selection,model,path,currentlySelected,data)`. Tree keyboard input supports arrows, Home, End, Enter and single-character prefix search. The portable column attribute helpers take one attribute pair per call. Entry buffers share edits across attached entries. Text offsets count Unicode characters and byte-limited insertions accept UTF-8 lengths.

Many controls expose configuration and model operations only. A chooser, print operation or status icon does not provide a native desktop service. Grid layout currently uses uniform tracks. Text buffers handle plain text. Theme rendering, animations, markup, callbacks, input behavior and validation are incomplete across the wider API.

## Models and paths

Use `gtk_list_store_newv(2, ["string", "int"])` or `gtk_tree_store_newv` with a column count and an array of portable type tags. Column tags supply defaults and metadata. Values are ZX values without GValue coercion. Append, prepend, insert, get-iter, nth-child and parent calls return an iterator or null. Pass null for the invisible root. `gtk_tree_model_iter_next` and `gtk_tree_model_iter_previous` change the iterator in place. Removing a row advances the supplied iterator to its successor, returning false when there is none. Copies and row references follow the original row through moves and become invalid after deletion.

A tree path is an array of sibling indices. `gtk_tree_path_new_from_string("1:0")` identifies the first child of the second root. Bind stores through `gtk_tree_view_new_with_model` or `gtk_icon_view_set_model`. A bound view returns path arrays for hits and selected paths, and the tree selection's single selected result is an iterator. Numeric arguments address root rows. The original manual geometry API retains numeric paths. For bound trees, expand the relevant ancestors before calling `gtk3_set_row_cells` for a child. Each view owns its expansion, cell geometry and selection. Remeasure after layout changes. Icons show root rows only.

The reference sources are GTK 3.24.49 [GtkTreeModel](https://github.com/GNOME/gtk/blob/3.24.49/gtk/gtktreemodel.c), [GtkListStore](https://github.com/GNOME/gtk/blob/3.24.49/gtk/gtkliststore.c) and [GtkTreeStore](https://github.com/GNOME/gtk/blob/3.24.49/gtk/gtktreestore.c) under LGPL-2.1-or-later. ZX arrays and stable node identities implement the portable model without linking GLib or exposing native pointers. ZX manages object lifetimes.

Relative inserts and moves use sibling iterators. A null position means the end for `move_before` and the start for `move_after`. `gtk_tree_model_foreach` traverses the complete model in depth-first order, including collapsed rows. Return true to stop. `gtk_tree_selection_selected_foreach` supplies the model, path, iterator and caller data. `gtk_icon_view_selected_foreach` supplies the view, path and data. Avoid structural changes during traversal.

## Columns and cursors

Attach `gtk_tree_view_column_new()` objects with `gtk_tree_view_append_column` or `gtk_tree_view_insert_column`. Supply one background rectangle per visible column in display order. Remeasure after changing visibility, order or sizing. A tree hit returns the column object when columns are attached and a numeric index otherwise. `gtk_tree_view_get_background_area` accepts either a column object or a visible index. Width constraints, sizing, header and sort indicator properties store presentation state. Remeasure the layout after changing them.

`gtk_tree_view_set_cursor` selects the target row when selection is enabled. `gtk_icon_view_set_cursor` moves focus independently of selection. Cursor getters return null or a record containing `path`, `column` and `cell`. Pass `true` as the last argument to start editing the focused text cell.

## Inline editing

Enable a text renderer with `gtk3_cell_renderer_text_set_editable(cell,true)` or bind the `editable` attribute to a boolean model column. Press F2 on a focused item or use `gtk_icon_view_set_cursor` or `gtk_tree_view_set_cursor_on_cell` with editing enabled. Enter commits and Escape cancels. Moving focus out of the entry cancels a pending edit.

Connect `editing-started` to receive `(renderer,entry,pathString,data)`. The editor is also available through `gtk3_get_cell_editor(view)`. On commit the renderer emits `edited(renderer,pathString,newText,data)`. The handler decides whether to change the model. Cancellation emits `editing-canceled` instead. The entry then emits `editing-done` and `remove-widget`. A deleted row cannot commit to its replacement.

[The C99 editor example](tests/editor.c) updates a shared store from both views. Run `python3 modules/gtk3/tests/window.py --editor` from the SDK to exercise keyboard editing on a private display.

## Sorting

`gtk_tree_sortable_set_sort_column_id(store,column,order)` sorts siblings in list and tree stores. The getter returns `{column,order,sorted}`. Use `GTK_TREE_SORTABLE_UNSORTED_SORT_COLUMN_ID` to stop sorting. Setting a sort ID on a tree column enables `gtk_tree_view_column_clicked` to toggle order and cycle through an installed default comparator. Sort callbacks take `(model,leftIter,rightIter,data)` and return a signed comparison. The portable callback API takes the function and data without a destroy notifier. Built-in text order compares character codes. Supply a comparator for locale-aware collation.

## Signals

Call `g_signal_connect(instance, name, callback, data)` or `g_signal_connect_after` to register a synchronous callback. The callback receives the instance, signal arguments and caller data. Keep the returned ID for `g_signal_handler_block`, `g_signal_handler_unblock`, `g_signal_handler_is_connected` and `g_signal_handler_disconnect`. Blocking nests. A handler added during emission first runs on the next emission. Disconnecting a pending handler skips it immediately.

Models emit `row-inserted`, `row-changed` and `row-has-child-toggled` with path and iterator, `row-deleted` with the old path and `rows-reordered` with parent path, parent iterator and the new-to-old index array. Sort changes emit `sort-column-changed`. Attach `changed` to the tree selection or `selection-changed` to an icon view. The portable tree selection shares its view's identity. Explicit activation uses `gtk_tree_view_row_activated` or `gtk_icon_view_item_activated`.

Controls emit `show`, `hide`, entry `changed`, button `clicked`, toggle `toggled`, and adjustment `changed` and `value-changed`. This dispatcher implements the listed events. It does not discover signal types dynamically or run a native event loop.

## Layout and ZX windows

Build a `gtk_window_new(GTK_WINDOW_TOPLEVEL)` with one child, set the title and default size, and call `gtk_widget_show_all(window)`. Return `gtk3_render_window(window)` from the C99 `zx_view` entry. [The window fixture](tests/window.c) connects a toggle button to a label. Run `python3 modules/gtk3/tests/window.py` from the SDK to check the rendered result and click on a private X server.

This adapter uses the SDK's portable `zx_element`, signals and bindings. The native ZX host owns the window, font rendering and input. GTK-style layout follows [GtkBox 3.24.49](https://github.com/GNOME/gtk/blob/3.24.49/gtk/gtkbox.c) and [GtkWidget](https://github.com/GNOME/gtk/blob/3.24.49/gtk/gtkwidget.c) (LGPL-2.1-or-later). Box packing, expansion, spacing, borders, margins, alignment and homogeneous allocation are computed in portable C99. Use `gtk_widget_size_allocate` with a rectangle and `gtk3_render_widget` to embed an allocated subtree. Input and button events update state and redraw the mounted window. Call `gtk_widget_queue_draw` after external changes.

`gtk_widget_get_preferred_size` returns minimum and natural requisitions. The per-axis getters return minimum and natural numbers. For fixed-size content both use the same measurement. Text metrics are estimates unless supplied through `gtk3_set_intrinsic_size(widget,width,height)`. The renderer covers boxes, labels, buttons, toggles and text entries. Theme-specific metrics, wrapping, baseline alignment, arbitrary drawing-area contents and multiline cell editing remain open.

## GDK displays and input

Import `ziran/gtk3/gdk`. Pass the host's monitor and input descriptors to `gdk_display_open`. A display owns its screen, windows, seats, event queue and selection owners. Pass keymap entries from the host to translate keycodes and modifiers. The local drag and selection APIs route events among windows in the same display. They do not exchange data with external desktop clients or automatically follow host keyboard layout changes.

Run `sh modules/gtk3/tests/gdk-all.sh` from the SDK checkout to compare geometry, colors, displays, windows, input, events, drag, selections and launch context with GDK 3.24.49. Run `python3 modules/gtk3/tests/inventory.py --list` to see missing declarations. Registration alone does not establish behavioral parity.

### Frame clocks

Get the top-level clock with `gdk_window_get_frame_clock(window)` and connect phase signals using `g_signal_connect` from `view`. Forward each ZX `onFrame` timestamp in milliseconds to `gtk3_frame_tick(clock, milliseconds)`. Its result indicates whether more phases or continuous updates are pending. Time getters and `gtk3_frame_feedback(timings, presented, interval, predicted)` use monotonic microseconds. Supply actual presentation feedback when the host reports it. A sample stays incomplete until that report arrives. The clock retains 16 frames and permits four layout passes in one frame, following [GDK 3.24.49](https://github.com/GNOME/gtk/blob/3.24.49/gdk/gdkframeclockidle.c).
