import * as g from "ziran/gtk3/gdk";
import { print } from "ziran";

function line(fields: any[]) {
  print(fields.join(" "));
}

function describe(device: any) {
  line([
    g.gdk_device_get_name(device),
    g.gdk_device_get_device_type(device),
    g.gdk_device_get_source(device),
    g.gdk_device_get_mode(device),
    g.gdk_device_get_has_cursor(device) ? 1 : 0,
    g.gdk_device_get_n_keys(device),
    g.gdk_device_get_axes(device),
    g.gdk_device_list_slave_devices(device).length ? 1 : 0
  ]);
}

function prepare(seat: any, window: any, data: any) {
  line(["prepare", seat === data ? 1 : 0, g.gdk_window_is_visible(window) ? 1 : 0]);
}

export function main() {
  const d = g.gdk_display_open({
    width: 1280,
    height: 720,
    scale_factor: 1,
    devices: [
      {
        name: "Virtual core keyboard",
        device_type: 0,
        mode: 1,
        source: 4,
        n_keys: 248,
        axes: 0,
        has_cursor: false
      },
      {
        name: "Virtual core pointer",
        device_type: 0,
        mode: 1,
        source: 0,
        n_keys: 0,
        axes: 1,
        has_cursor: true,
        labels: ["Rel X", "Rel Y"],
        uses: [0, 0],
        x: 640,
        y: 360,
        mask: 0
      },
      { name: "Test keyboard", device_type: 1, mode: 0, source: 4 },
      { name: "Test mouse", device_type: 1, mode: 0, source: 0 }
    ]
  });
  g.gdk_display_manager_set_default_display(g.gdk_display_manager_get(), d);
  const seat = g.gdk_display_get_default_seat(d),
    p = g.gdk_seat_get_pointer(seat),
    k = g.gdk_seat_get_keyboard(seat),
    manager = g.gdk_display_get_device_manager(d),
    screen = g.gdk_display_get_default_screen(d),
    root = g.gdk_screen_get_root_window(screen);
  describe(p);
  describe(k);
  const masters = g.gdk_device_manager_list_devices(manager, 0);
  line([
    "links",
    g.gdk_device_get_seat(p) === seat ? 1 : 0,
    g.gdk_seat_get_display(seat) === d ? 1 : 0,
    g.gdk_device_get_display(k) === d ? 1 : 0,
    g.gdk_device_get_associated_device(k) === p ? 1 : 0,
    g.gdk_device_manager_get_client_pointer(manager) === p ? 1 : 0,
    masters.length,
    g.gdk_display_list_devices(d).indexOf(p) >= 0 ? 1 : 0,
    g.gdk_device_get_source(masters[0]),
    g.gdk_seat_get_capabilities(seat)
  ]);
  for (let i = 0; i < 16; i++) {
    line(["slaves", i, g.gdk_seat_get_slaves(seat, i).length ? 1 : 0]);
  }
  for (let i = 0; i < 3; i++) {
    line([
      "mode",
      i,
      g.gdk_device_set_mode(p, i) ? 1 : 0,
      g.gdk_device_set_mode(k, i) ? 1 : 0
    ]);
  }
  g.gdk_device_set_mode(p, 1);
  g.gdk_device_set_mode(k, 1);
  g.gdk_device_set_key(k, 7, 65, 5);
  const key = g.gdk_device_get_key(k, 7);
  g.gdk_device_set_key(k, 7, 0, 0);
  line([
    "key",
    key ? 1 : 0,
    key.keyval,
    key.modifiers,
    g.gdk_device_get_key(k, 7) ? 1 : 0
  ]);
  const axes = [3.5, 7.25],
    labels = g.gdk_device_list_axes(p);
  for (let i = 0; i < g.gdk_device_get_n_axes(p); i++) {
    const v = g.gdk_device_get_axis_value(p, axes, labels[i]);
    line(["axis", labels[i], g.gdk_device_get_axis_use(p, i), v !== null ? 1 : 0, v]);
    g.gdk_device_set_axis_use(p, i, 3 + i);
    const u = g.gdk_device_get_axis(p, axes, 3 + i);
    line([
      "set",
      g.gdk_device_get_axis_use(p, i),
      u !== null ? 1 : 0,
      u,
      g.gdk_device_get_axes(p)
    ]);
  }
  g.gdk_device_warp(p, screen, 41, 57);
  const pos = g.gdk_device_get_position(p);
  line(["pos", pos.x, pos.y, pos.screen === screen ? 1 : 0]);
  const w = g.gdk_device_get_window_at_position(p);
  line(["window", w.window ? 1 : 0, w.window === root ? 1 : 0, w.x, w.y]);
  const target = g.gdk_window_new(
    root,
    { window_type: 1, width: 100, height: 100, wclass: 0 },
    0
  );
  g.gdk_window_show(target);
  const status = g.gdk_seat_grab(seat, target, 15, true, null, null, prepare, seat);
  line([
    "grab",
    status,
    g.gdk_pointer_is_grabbed() ? 1 : 0,
    g.gdk_display_device_is_grabbed(d, p) ? 1 : 0,
    g.gdk_display_device_is_grabbed(d, k) ? 1 : 0
  ]);
  g.gdk_seat_ungrab(seat);
  line([
    "release",
    g.gdk_pointer_is_grabbed() ? 1 : 0,
    g.gdk_display_device_is_grabbed(d, k) ? 1 : 0
  ]);
  const pointerStatus = g.gdk_pointer_grab(target, false, 4, target, null, 0);
  const keyboardStatus = g.gdk_keyboard_grab(target, true, 0);
  const info = g.gdk_device_grab_info_libgtk_only(d, p);
  line([
    "legacy",
    pointerStatus,
    keyboardStatus,
    info ? 1 : 0,
    info.grab_window === target ? 1 : 0,
    info.owner_events ? 1 : 0
  ]);
  g.gdk_display_warp_pointer(d, screen, 151, 122);
  const warped = g.gdk_display_get_pointer(d);
  line(["confine", warped.x, warped.y, warped.mask]);
  g.gdk_pointer_ungrab(0);
  g.gdk_keyboard_ungrab(0);
  g.gdk_display_warp_pointer(d, screen, 23, 42);
  const hit = g.gdk_display_get_window_at_pointer(d);
  line([
    "hit",
    hit.window === target ? 1 : 0,
    hit.x,
    hit.y,
    g.gdk_display_pointer_is_grabbed(d) ? 1 : 0,
    g.gdk_display_device_is_grabbed(d, k) ? 1 : 0
  ]);
  g.gdk_window_destroy(target);
}
