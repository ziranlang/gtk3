import * as g from "ziran/gtk3/gdk";
import { g_signal_connect } from "ziran/gtk3/view";
import { print } from "ziran";

let layouts = 0;

function phase(clock: any, name: string) {
  if (g.gdk_frame_clock_get_frame_counter(clock) === 0) {
    print(name);
  }
  if (name === "update") {
    g.gdk_frame_clock_request_phase(
      clock,
      g.GDK_FRAME_CLOCK_PHASE_LAYOUT | g.GDK_FRAME_CLOCK_PHASE_PAINT
    );
  } else if (name === "layout" && !layouts++) {
    g.gdk_frame_clock_request_phase(clock, g.GDK_FRAME_CLOCK_PHASE_LAYOUT);
  }
}

export function main() {
  g.gdk_display_open({ width: 640, height: 480 });
  const w = g.gdk_window_new(
    null,
    { width: 20, height: 20, window_type: 1, event_mask: 0 },
    0
  );
  const c = g.gdk_window_get_frame_clock(w);
  const r = g.gdk_frame_clock_get_refresh_info(c, g.gdk_frame_clock_get_frame_time(c));
  print(
    [
      g.gdk_frame_clock_get_frame_counter(c),
      g.gdk_frame_clock_get_history_start(c),
      +(g.gdk_frame_clock_get_current_timings(c) === null),
      r.refresh_interval,
      r.presentation_time
    ].join(" ")
  );
  for (const name of ["before-paint", "update", "layout", "paint", "after-paint"]) {
    g_signal_connect(c, name, phase, name);
  }
  g.gdk_frame_clock_begin_updating(c);
  g.gdk_frame_clock_begin_updating(c);
  g.gdk_frame_clock_end_updating(c);
  g.gtk3_frame_tick(c, 1000);
  const first = g.gdk_frame_timings_ref(g.gdk_frame_clock_get_current_timings(c));
  for (let i = 1; i < 19; i++) {
    g.gtk3_frame_tick(c, 1000 + 20 * i);
  }
  g.gdk_frame_clock_end_updating(c);
  if (g.gdk_frame_timings_get_frame_counter(first) !== 0) {
    throw new Error("retained frame");
  }
  g.gdk_frame_timings_unref(first);
  g.gtk3_frame_tick(c, 1400);
  const t = g.gdk_frame_clock_get_current_timings(c);
  print(
    [
      g.gdk_frame_timings_get_frame_counter(t),
      g.gdk_frame_clock_get_history_start(c),
      +(g.gdk_frame_clock_get_timings(c, 2) === null),
      +(g.gdk_frame_clock_get_timings(c, 3) !== null),
      +(g.gdk_frame_clock_get_timings(c, 19) === null),
      +(
        g.gdk_frame_timings_get_frame_time(t) >
        g.gdk_frame_timings_get_frame_time(g.gdk_frame_clock_get_timings(c, 17))
      )
    ].join(" ")
  );
  if (g.gdk_frame_timings_get_complete(t)) {
    throw new Error("premature completion");
  }
  g.gtk3_frame_feedback(t, 1370000, 20000, 1369000);
  if (
    !g.gdk_frame_timings_get_complete(t) ||
    g.gdk_frame_timings_get_presentation_time(t) !== 1370000 ||
    g.gdk_frame_timings_get_predicted_presentation_time(t) !== 1369000 ||
    g.gdk_frame_timings_get_refresh_interval(t) !== 20000 ||
    g.gdk_frame_clock_get_refresh_info(c, 1400000).presentation_time !== 1410000 ||
    g.gdk_frame_clock_get_refresh_info(c, 1520000).presentation_time !== 0
  ) {
    throw new Error("presentation feedback");
  }
}
