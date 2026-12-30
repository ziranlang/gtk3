import * as g from "ziran/gtk3/gdk";
import { print } from "ziran";

function transitions(w: any) {
  for (let e = g.gdk_event_get(); e; e = g.gdk_event_get()) {
    if (e.type === g.GDK_WINDOW_STATE && e.window === w) {
      print(["change", e.changed_mask, e.new_window_state, +e.send_event].join(" "));
    }
    g.gdk_event_free(e);
  }
  print("state " + g.gdk_window_get_state(w));
}

function describe(w: any) {
  const r = g.gdk_window_get_geometry(w),
    origin = g.gdk_window_get_origin(w);
  print(
    [
      g.gdk_window_get_window_type(w),
      r.x,
      r.y,
      r.width,
      r.height,
      origin.x,
      origin.y,
      g.gdk_window_get_state(w),
      +g.gdk_window_is_visible(w),
      +g.gdk_window_is_viewable(w),
      +g.gdk_window_has_native(w),
      g.gdk_window_get_events(w),
      +g.gdk_window_get_accept_focus(w),
      +g.gdk_window_get_focus_on_map(w),
      +g.gdk_window_get_event_compression(w)
    ].join(" ")
  );
}

export function main() {
  const d = g.gdk_display_open({
    width: 1280,
    height: 720,
    scale_factor: 1,
    devices: [
      {
        name: "pointer",
        device_type: 0,
        uses: [],
        history: [],
        source: 0,
        x: 0,
        y: 0,
        mask: 0
      }
    ]
  });
  g.gdk_display_manager_set_default_display(g.gdk_display_manager_get(), d);
  const a = { width: 160, height: 90, x: 11, y: 21, window_type: 1, event_mask: 256 };
  const p = g.gdk_window_new(null, a, 12);
  describe(p);
  a.window_type = 2;
  a.width = 20;
  a.height = 15;
  const c = g.gdk_window_new(p, a, 4),
    s = g.gdk_window_new(p, a, 0);
  g.gdk_synthesize_window_state(p, 0, 4);
  g.gdk_synthesize_window_state(p, 0, 2);
  g.gdk_synthesize_window_state(c, 0, 4);
  transitions(p);
  g.gdk_synthesize_window_state(p, 2, 0);
  g.gdk_synthesize_window_state(p, 0, 2);
  transitions(p);
  g.gdk_synthesize_window_state(p, 4, 4);
  transitions(p);
  g.gdk_synthesize_window_state(c, 4, 0);
  transitions(c);
  g.gdk_synthesize_window_state(p, 2, 0);
  transitions(p);
  g.gdk_window_show(c);
  describe(c);
  g.gdk_window_show(p);
  describe(p);
  describe(c);
  g.gdk_window_move_resize(c, -3, 7, 35, 18);
  g.gdk_window_set_events(c, 512);
  g.gdk_window_set_event_compression(c, false);
  describe(c);
  g.gdk_window_lower(c);
  const list = g.gdk_window_get_children(p);
  g.gdk_window_raise(c);
  print(
    [
      +(list[0] === s),
      +(g.gdk_window_peek_children(p)[0] === c),
      +(g.gdk_window_get_toplevel(c) === p),
      +(g.gdk_window_get_display(c) === g.gdk_display_get_default()),
      +(g.gdk_window_get_screen(c) === g.gdk_screen_get_default())
    ].join(" ")
  );
  const pointer = g.gdk_seat_get_pointer(g.gdk_display_get_default_seat(d));
  g.gdk_window_set_device_events(c, pointer, 256);
  g.gdk_window_set_source_events(c, 0, 512);
  print(
    [
      g.gdk_window_get_device_events(c, pointer),
      g.gdk_window_get_source_events(c, 0)
    ].join(" ")
  );
  const clip = g.gdk_window_get_visible_region(c)[0];
  print([clip.x, clip.y, clip.width, clip.height].join(" "));
  g.gdk_window_get_update_area(p);
  g.gdk_window_invalidate_rect(p, { x: -1, y: 4, width: 8, height: 9 }, false);
  const areas = g.gdk_window_get_update_area(p);
  let left = 160,
    top = 90,
    right = 0,
    bottom = 0;
  for (const area of areas) {
    left = Math.min(left, area.x);
    top = Math.min(top, area.y);
    right = Math.max(right, area.x + area.width);
    bottom = Math.max(bottom, area.y + area.height);
  }
  print(
    [left, top, right - left, bottom - top, +!!g.gdk_window_get_update_area(p)].join(
      " "
    )
  );
  g.gdk_window_get_update_area(c);
  g.gdk_window_invalidate_rect(c, { x: -1, y: 4, width: 8, height: 9 }, false);
  const damage = g.gdk_window_get_update_area(c)[0];
  print(
    [
      damage.x,
      damage.y,
      damage.width,
      damage.height,
      +!g.gdk_window_get_update_area(c)
    ].join(" ")
  );
  // Exercise the portable device grab without touching the desktop pointer.
  g.gdk_window_begin_move_drag(p, 1, 20, 30, 0);
  g.gdk_device_warp(pointer, g.gdk_window_get_screen(p), 26, 27);
  g.gdk_device_ungrab(pointer, 0);
  const moved = g.gdk_window_get_position(p);
  if (moved.x !== 17 || moved.y !== 18) {
    throw new Error("move grab");
  }
  g.gdk_window_begin_resize_drag_for_device(p, 0, pointer, 1, 26, 27, 0);
  g.gdk_device_warp(pointer, g.gdk_window_get_screen(p), 20, 30);
  g.gdk_device_ungrab(pointer, 0);
  if (g.gdk_window_get_width(p) !== 166 || g.gdk_window_get_height(p) !== 87) {
    throw new Error("resize grab");
  }
  g.gdk_window_move_resize(p, 11, 21, 160, 90);
  g.gdk_window_hide(p);
  describe(c);
  describe(p);
  a.window_type = 5;
  const o = g.gdk_window_new(null, a, 12);
  describe(o);
  const surface = g.gdk_offscreen_window_get_surface(o);
  g.gdk_offscreen_window_set_embedder(o, p);
  print(
    [
      +(!!surface && surface === g.gdk_offscreen_window_get_surface(o)),
      +(g.gdk_offscreen_window_get_embedder(o) === p),
      +(g.gdk_window_get_effective_parent(o) === p),
      +(g.gdk_window_get_effective_toplevel(o) === p)
    ].join(" ")
  );
  g.gdk_window_destroy(o);
  g.gdk_window_destroy(p);
  print([+g.gdk_window_is_destroyed(c), +g.gdk_window_is_destroyed(s)].join(" "));
}
