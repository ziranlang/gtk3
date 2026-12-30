import * as g from "ziran/gtk3/gdk";
import { print } from "ziran";

function checkEvent(d: any, c: any, w: any, type: number, time: number) {
  const e = g.gdk_display_get_event(d);
  if (!e || e.type !== type || e.context !== c || e.window !== w || e.time !== time) {
    throw new Error("unexpected DND event " + type);
  }
}

export function main() {
  const d = g.gdk_display_open({
    width: 1280,
    height: 720,
    scale_factor: 1,
    devices: [{ name: "pointer", device_type: 0, source: 0, x: 0, y: 0, mask: 0 }]
  });
  g.gdk_display_manager_set_default_display(g.gdk_display_manager_get(), d);
  const w = g.gdk_window_new(null, { window_type: 1, width: 100, height: 100 }, 0);
  g.gdk_window_show(w);
  const device = g.gdk_seat_get_pointer(g.gdk_display_get_default_seat(d));
  const targets = [
    g.gdk_atom_intern_static_string("STRING"),
    g.gdk_atom_intern_static_string("text/plain")
  ];
  const c = g.gdk_drag_begin_from_point(w, device, targets, 11, 12);
  const items = g.gdk_drag_context_list_targets(c);
  print(
    [
      +(g.gdk_drag_context_get_source_window(c) === w),
      +(g.gdk_drag_context_get_device(c) === device),
      +(g.gdk_drag_context_get_dest_window(c) === null),
      g.gdk_drag_context_get_protocol(c),
      g.gdk_drag_context_get_actions(c),
      g.gdk_drag_context_get_suggested_action(c),
      g.gdk_drag_context_get_selected_action(c),
      items.length,
      +(items[0] === targets[0]),
      +!!g.gdk_drag_context_get_drag_window(c),
      +!!g.gdk_drag_get_selection(c),
      +g.gdk_drag_drop_succeeded(c)
    ].join(" ")
  );
  g.gdk_drag_context_set_hotspot(c, 2, 3);
  g.gdk_drag_abort(c, 1);
  print(
    [
      +(g.gdk_drag_context_get_dest_window(c) === null),
      g.gdk_drag_context_get_selected_action(c)
    ].join(" ")
  );
  // Local protocol uses the portable display queue. The X11 oracle uses XDND.
  const dest = g.gdk_window_new(
    null,
    { window_type: 1, x: 110, width: 100, height: 100 },
    4
  );
  g.gdk_window_register_dnd(dest);
  g.gdk_window_show(dest);
  const ctx = g.gdk_drag_begin(w, targets);
  if (!g.gdk_drag_context_manage_dnd(ctx, w, g.GDK_ACTION_COPY)) {
    throw new Error("grab");
  }
  for (const window of [w, dest, g.gdk_drag_context_get_drag_window(ctx)]) {
    const mapped = g.gdk_display_get_event(d);
    if (
      !mapped ||
      mapped.type !== g.GDK_WINDOW_STATE ||
      mapped.window !== window ||
      !(mapped.changed_mask & g.GDK_WINDOW_STATE_WITHDRAWN) ||
      mapped.new_window_state & g.GDK_WINDOW_STATE_WITHDRAWN
    ) {
      throw new Error("missing map transition before drag events");
    }
    g.gdk_event_free(mapped);
  }
  const target = g.gdk_drag_find_window_for_screen(
    ctx,
    g.gdk_drag_context_get_drag_window(ctx),
    g.gdk_window_get_screen(w),
    120,
    20
  );
  if (target.dest_window !== dest || target.protocol !== g.GDK_DRAG_PROTO_LOCAL) {
    throw new Error("target");
  }
  g.gdk_drag_motion(ctx, dest, target.protocol, 120, 20, 2, 6, 3);
  checkEvent(d, ctx, dest, g.GDK_DRAG_ENTER, 3);
  checkEvent(d, ctx, dest, g.GDK_DRAG_MOTION, 3);
  if (!g.gdk_drag_get_selection(ctx)) {
    throw new Error("selection");
  }
  g.gdk_drag_status(ctx, 2, 4);
  checkEvent(d, ctx, w, g.GDK_DRAG_STATUS, 4);
  if (g.gdk_drag_context_get_selected_action(ctx) !== 2) {
    throw new Error("action");
  }
  g.gdk_drag_drop(ctx, 5);
  checkEvent(d, ctx, dest, g.GDK_DROP_START, 5);
  g.gdk_drop_reply(ctx, true, 6);
  const icon = g.gdk_drag_context_get_drag_window(ctx);
  g.gdk_drop_finish(ctx, true, 7);
  const unmap = g.gdk_display_get_event(d);
  if (
    !unmap ||
    unmap.type !== g.GDK_WINDOW_STATE ||
    unmap.window !== icon ||
    !(unmap.new_window_state & g.GDK_WINDOW_STATE_WITHDRAWN)
  ) {
    throw new Error("drag icon was not withdrawn");
  }
  g.gdk_event_free(unmap);
  checkEvent(d, ctx, w, g.GDK_DROP_FINISHED, 7);
  if (!g.gdk_drag_drop_succeeded(ctx) || g.gdk_display_device_is_grabbed(d, device)) {
    throw new Error("drop");
  }
  const rejected = g.gdk_drag_begin_for_device(w, device, targets);
  g.gdk_drag_motion(rejected, dest, target.protocol, 120, 20, 2, 2, 8);
  g.gdk_drag_drop(rejected, 9);
  g.gdk_drop_reply(rejected, false, 10);
  if (g.gdk_drag_drop_succeeded(rejected)) {
    throw new Error("rejection");
  }
  g.gdk_window_destroy(dest);
  g.gdk_window_destroy(w);
}
