import * as g from "ziran/gtk3/view";
import { print } from "ziran";
function sample(a: any[], c: any) {
  const box = g.gtk_gesture_get_bounding_box(c),
    start = g.gtk_gesture_drag_get_start_point(c),
    offset = g.gtk_gesture_drag_get_offset(c);
  a.push(
    g.gtk_gesture_is_active(c),
    g.gtk_gesture_is_recognized(c),
    g.gtk_gesture_single_get_current_button(c),
    g.gtk_gesture_handles_sequence(c, null),
    g.gtk_gesture_get_sequence_state(c, null),
    g.gtk_gesture_get_sequences(c).length,
    g.gtk_gesture_get_device(c) ? 1 : 0,
    g.gtk_gesture_get_last_event(c, null) ? 1 : 0,
    box ? 1 : 0,
    box ? box.x : 0,
    box ? box.y : 0,
    start ? 1 : 0,
    start ? start.x : 0,
    start ? start.y : 0,
    offset ? 1 : 0,
    offset ? offset.x : 0,
    offset ? offset.y : 0
  );
}
export function main() {
  const w = g.gtk_window_new(0),
    c = g.gtk_gesture_drag_new(w),
    p = g.gtk_gesture_pan_new(w, 1),
    z = g.gtk_gesture_zoom_new(w),
    r = g.gtk_gesture_rotate_new(w),
    m = g.gtk_gesture_multi_press_new(w),
    sw = g.gtk_gesture_swipe_new(w),
    key = g.gtk_event_controller_key_new(w),
    motion = g.gtk_event_controller_motion_new(w),
    scroll = g.gtk_event_controller_scroll_new(w, 11),
    pad = g.gtk_pad_controller_new(w, {}, null);
  g.gtk_pad_controller_set_action(pad, 0, 0, -1, "Open", "open");
  const a = [
    g.gtk_event_controller_get_propagation_phase(c),
    g.gtk_event_controller_get_propagation_phase(key),
    g.gtk_event_controller_get_propagation_phase(motion),
    g.gtk_event_controller_get_propagation_phase(scroll),
    g.gtk_event_controller_get_propagation_phase(pad),
    g.gtk_event_controller_scroll_get_flags(scroll),
    g.gtk_gesture_single_get_button(c),
    g.gtk_gesture_single_get_touch_only(c),
    g.gtk_gesture_single_get_exclusive(c),
    g.gtk_gesture_pan_get_orientation(p),
    g.gtk_gesture_get_window(c) ? 1 : 0,
    g.gtk_gesture_zoom_get_scale_delta(z),
    g.gtk_gesture_rotate_get_angle_delta(r),
    g.gtk_gesture_multi_press_get_area(m) ? 1 : 0,
    g.gtk_gesture_swipe_get_velocity(sw) ? 1 : 0,
    g.gtk_gesture_set_state(c, 1)
  ];
  g.gtk_gesture_group(c, p);
  const list = g.gtk_gesture_get_group(c);
  a.push(list.length, list[0] === c ? 1 : 0, list[1] === p ? 1 : 0);
  g.gtk_gesture_ungroup(c);
  sample(a, c);
  const types = [4, 3, 7, 4, 3];
  for (let i = 0; i < 5; i++) {
    const e = {
      type: types[i],
      device: 42,
      x: 12.75 + i * 3,
      y: 23.5 + i * 4,
      time: 100 + i * 10,
      state: types[i] === 4 ? 0 : 256,
      button: 1
    };
    a.push(g.gtk_event_controller_handle_event(c, e));
    sample(a, c);
    if (i === 0) {
      a.push(g.gtk_gesture_set_state(c, 1));
      a.push(g.gtk_gesture_set_sequence_state(c, null, 0));
    }
  }
  a.push(g.gtk_gesture_set_state(c, 2));
  sample(a, c);
  g.gtk_event_controller_reset(c);
  sample(a, c);
  const stylus = g.gtk_gesture_stylus_new(w),
    lp = g.gtk_gesture_long_press_new(w);
  g.gtk_gesture_single_set_touch_only(lp, 1);
  g.gtk_gesture_single_set_exclusive(lp, 1);
  g.gtk_gesture_single_set_button(lp, 3);
  g.gtk_gesture_pan_set_orientation(p, 0);
  g.gtk_event_controller_set_propagation_phase(c, 1);
  g.gtk_event_controller_scroll_set_flags(scroll, 3);
  const area = { x: 1, y: 2, width: 30, height: 40 };
  g.gtk_gesture_multi_press_set_area(m, area);
  area.width = 99;
  a.push(
    g.gtk_gesture_single_get_touch_only(lp),
    g.gtk_gesture_single_get_exclusive(lp),
    g.gtk_gesture_single_get_button(lp),
    g.gtk_gesture_pan_get_orientation(p),
    g.gtk_event_controller_get_propagation_phase(c),
    g.gtk_event_controller_scroll_get_flags(scroll),
    g.gtk_event_controller_get_widget(c) === w ? 1 : 0,
    g.gtk_gesture_is_grouped_with(c, p),
    g.gtk_gesture_multi_press_get_area(m) ? 1 : 0,
    g.gtk_gesture_multi_press_get_area(m).width
  );
  function coordinates(ctrl: any, x: number, y: number) {
    a.push(x, y);
  }
  g.g_signal_connect(motion, "motion", coordinates, null);
  g.g_signal_connect(scroll, "scroll", coordinates, null);
  g.g_signal_connect(
    key,
    "key-pressed",
    (ctrl: any, k: number, code: number, state: number) => {
      a.push(k, code, state, g.gtk_event_controller_key_get_group(ctrl));
      return true;
    },
    null
  );
  const events = [3, 31, 8, 9, 37, 37, 38, 38, 39, 39];
  for (let i = 0; i < 10; i++) {
    const e = {
      type: events[i],
      device: 42,
      x: i === 0 ? 17 : i === 4 || i === 9 ? 10 : i === 7 ? 10 : i === 6 ? 30 : 20,
      y: i === 0 ? 8 : i === 7 ? 30 : 10,
      direction: 2,
      keyval: 65,
      hardware_keycode: 38,
      state: 1,
      group: 2,
      sequence: i === 4 || i === 9 ? 1 : 2,
      time: i * 10
    };
    if (i === 0) {
      a.push(g.gtk_event_controller_handle_event(motion, e));
      a.push(g.gtk_event_controller_handle_event(stylus, e));
    } else if (i < 4) {
      a.push(g.gtk_event_controller_handle_event(i === 1 ? scroll : key, e));
    } else {
      g.gtk_event_controller_handle_event(z, e);
      g.gtk_event_controller_handle_event(r, e);
      const center = g.gtk_gesture_is_recognized(z)
        ? g.gtk_gesture_get_bounding_box_center(z)
        : null;
      a.push(
        g.gtk_gesture_is_active(z),
        g.gtk_gesture_is_recognized(z),
        center ? center.x : 0,
        center ? center.y : 0,
        g.gtk_gesture_zoom_get_scale_delta(z),
        Math.trunc(g.gtk_gesture_rotate_get_angle_delta(r) * 1000),
        g.gtk_gesture_get_last_updated_sequence(z) === e.sequence ? 1 : 0
      );
    }
  }
  for (let i = 0; i < 4; i++) {
    const e = {
      type: 42,
      device: 42,
      phase: i === 3 ? 2 : i ? 1 : 0,
      n_fingers: 2,
      angle_delta: i ? 0.25 : 0,
      scale: 1 + i * 0.5
    };
    g.gtk_event_controller_handle_event(z, e);
    g.gtk_event_controller_handle_event(r, e);
    a.push(
      g.gtk_gesture_is_active(z),
      g.gtk_gesture_is_recognized(z),
      g.gtk_gesture_zoom_get_scale_delta(z),
      g.gtk_gesture_rotate_get_angle_delta(r)
    );
  }
  // Portable event records allow injecting tablet input without a physical tablet.
  let pressure = 0;
  g.g_signal_connect(
    stylus,
    "down",
    (s: any) => {
      const axes = g.gtk_gesture_stylus_get_axes(s, [1, 2, 3, 0]);
      if (
        axes[0] === 20 &&
        axes[1] === 10 &&
        axes[2] === 0.75 &&
        g.gtk_gesture_stylus_get_device_tool(s) === 23
      ) {
        pressure = g.gtk_gesture_stylus_get_axis(s, 3);
      }
    },
    null
  );
  g.gtk_event_controller_handle_event(stylus, {
    type: 4,
    device_tool: 23,
    x: 20,
    y: 10,
    axes: [0, 0, 0, 0.75]
  });
  if (pressure !== 0.75 || g.gtk_gesture_stylus_get_device_tool(stylus) !== null)
    throw new Error("stylus signal scope");
  let ring = 0;
  const tablet = g.gtk_pad_controller_new(
    w,
    {
      turn: (amount: number) => {
        ring = amount;
      }
    },
    null
  );
  g.gtk_pad_controller_set_action_entries(tablet, [
    { type: 1, index: 0, mode: -1, label: "Turn", action_name: "turn" }
  ]);
  g.gtk_event_controller_handle_event(tablet, {
    type: 45,
    index: 0,
    mode: 2,
    value: 12
  });
  if (ring !== 12) throw new Error("pad action");
  print(JSON.stringify(a));
}
