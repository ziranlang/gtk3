// Behavioral reference: GTK 3.24.49 gdkframeclock.c and gdkframeclockidle.c
// (LGPL-2.1+). All timestamps are monotonic microseconds except ZX onFrame.
#include "signals.h"

static Value gf_new(void) {
  return zx_props("counter", -1, "history", zx_array(), "requested", 0, "updates", 0);
}

static double gf_counter(Value clock) {
  return zx_number(zx_get(clock, "counter"));
}

static double gf_start(Value clock) {
  return gf_counter(clock) + 1 - zx_length(zx_get(clock, "history"));
}

static Value gf_get(Value clock, double frame) {
  if (frame < gf_start(clock) || frame > gf_counter(clock)) {
    return zx_null();
  }
  return zx_get(zx_get(clock, "history"), (int)(frame - gf_start(clock)));
}

static Value gf_current(Value clock) {
  return gf_get(clock, gf_counter(clock));
}

static double gf_time(Value clock) {
  if (zx_truth(zx_get(clock, "painting"))) {
    return zx_number(zx_get(gf_current(clock), "time"));
  }
  return floor(
      zx_number(zx_call(zx_import("ziran/time/clock.c", "monotonicMilliseconds"))) *
      1000);
}

static double gf_id(Value t) {
  return zx_number(zx_get(t, "id"));
}

static double gf_stamp(Value t) {
  return zx_number(zx_get(t, "time"));
}

static double gf_interval(Value t) {
  return zx_number(zx_get(t, "interval"));
}

static double gf_presented(Value t) {
  return zx_number(zx_get(t, "presented"));
}

static double gf_predicted(Value t) {
  return zx_number(zx_get(t, "predicted"));
}

static Value gf_complete(Value t) {
  return zx_get(t, "complete");
}

// History owns one reference. Retained samples remain readable after eviction.
static Value gf_ref(Value t) {
  zx_set(t, "references", zx_number(zx_get(t, "references")) + 1);
  return t;
}

static void gf_unref(Value t) {
  double count = zx_number(zx_get(t, "references"));
  if (count > 0) {
    zx_set(t, "references", count - 1);
  }
}

static Value gf_refresh(Value clock, double base) {
  double interval = 16667, next = 0;
  for (double i = gf_counter(clock); i >= gf_start(clock); i--) {
    Value t = gf_get(clock, i);
    if (gf_interval(t) > 0) {
      interval = gf_interval(t);
    }
    double shown = gf_presented(t);
    if (!shown) {
      continue;
    }
    if (shown > base - 150000) {
      next = shown;
      if (next < base) {
        next += interval * ceil((base - next) / interval);
      }
    }
    break;
  }
  return zx_props("refresh_interval", interval, "presentation_time", next);
}

static int gf_requests(Value clock) {
  return (int)zx_number(zx_get(clock, "requested"));
}

static int gf_updates(Value clock) {
  return (int)zx_number(zx_get(clock, "updates"));
}

static void gf_request(Value clock, double phases) {
  zx_set(clock, "requested", gf_requests(clock) | ((int)phases & 127));
}

static void gf_begin(Value clock) {
  zx_set(clock, "updates", gf_updates(clock) + 1);
}

static void gf_end(Value clock) {
  if (gf_updates(clock)) {
    zx_set(clock, "updates", gf_updates(clock) - 1);
  }
}

static void gf_emit(Value clock, int bit, Value signal) {
  zx_set(clock, "requested", gf_requests(clock) & ~bit);
  emit_signal(clock, signal);
}

// Invoke from onFrame. Handlers can request a later phase of the same frame.
static Value gf_tick(Value clock, double milliseconds) {
  if (zx_truth(zx_get(clock, "running"))) {
    return zx_bool(0);
  }
  zx_set(clock, "running", zx_bool(1));
  if (gf_requests(clock) & 1) {
    gf_emit(clock, 1, zx("flush-events"));
  }
  if ((gf_requests(clock) & ~33) || gf_updates(clock)) {
    double stamp = floor(milliseconds * 1000), id = gf_counter(clock) + 1;
    Value history = zx_get(clock, "history");
    if (zx_length(history) == 16) {
      gf_unref(zx_get(history, 0));
      zxv_splice(history, 0, 1, zxv_undefined());
    }
    Value timing = zx_props("references", 1, "id", id, "time", stamp, "interval", 0,
                            "presented", 0, "predicted", 0, "complete", zx_bool(0));
    zxv_append(history, timing);
    zx_set(clock, "counter", id);
    zx_set(clock, "painting", zx_bool(1));
    gf_emit(clock, 2, zx("before-paint"));
    if ((gf_requests(clock) & 4) || gf_updates(clock)) {
      gf_emit(clock, 4, zx("update"));
    }
    for (int i = 0; i < 4 && (gf_requests(clock) & 8); i++) {
      gf_emit(clock, 8, zx("layout"));
    }
    if (gf_requests(clock) & 16) {
      gf_emit(clock, 16, zx("paint"));
    }
    gf_emit(clock, 64, zx("after-paint"));
    zx_set(clock, "painting", zx_bool(0));
  }
  if (gf_requests(clock) & 32) {
    gf_emit(clock, 32, zx("resume-events"));
  }
  zx_set(clock, "running", zx_bool(0));
  return zx_bool(gf_requests(clock) || gf_updates(clock));
}

// Host feedback can arrive after another frame has started. Keep the original
// timing record so callers retaining a sample see it become complete.
static void gf_feedback(Value timing, double presented, double interval,
                        double predicted) {
  if (zx_truth(gf_complete(timing))) {
    return;
  }
  zx_set(timing, "interval", interval);
  zx_set(timing, "presented", presented);
  zx_set(timing, "predicted", predicted);
  zx_set(timing, "complete", zx_bool(1));
}

extern zx_value gdk_frame_timings_ref(zx_value timing);
extern void gdk_frame_timings_unref(zx_value timing);
extern double gdk_frame_clock_get_frame_counter(zx_value clock);
extern double gdk_frame_clock_get_history_start(zx_value clock);
extern zx_value gdk_frame_clock_get_timings(zx_value clock, double frame);
extern zx_value gdk_frame_clock_get_current_timings(zx_value clock);
extern double gdk_frame_clock_get_frame_time(zx_value clock);
extern zx_value gdk_frame_clock_get_refresh_info(zx_value clock, double base);
extern void gdk_frame_clock_request_phase(zx_value clock, double phases);
extern void gdk_frame_clock_begin_updating(zx_value clock);
extern void gdk_frame_clock_end_updating(zx_value clock);
extern double gdk_frame_timings_get_frame_counter(zx_value timing);
extern double gdk_frame_timings_get_frame_time(zx_value timing);
extern double gdk_frame_timings_get_refresh_interval(zx_value timing);
extern double gdk_frame_timings_get_presentation_time(zx_value timing);
extern double gdk_frame_timings_get_predicted_presentation_time(zx_value timing);
extern zx_value gdk_frame_timings_get_complete(zx_value timing);
extern zx_value gtk3_frame_tick(zx_value clock, double milliseconds);
extern void gtk3_frame_feedback(zx_value timing, double presented, double interval,
                                double predicted);
#define register_gdk_frame()                                                           \
  zxv_export("GDK_FRAME_CLOCK_PHASE_NONE", zxv_number(0));                             \
  zxv_export("GDK_FRAME_CLOCK_PHASE_FLUSH_EVENTS", zxv_number(1));                     \
  zxv_export("GDK_FRAME_CLOCK_PHASE_BEFORE_PAINT", zxv_number(2));                     \
  zxv_export("GDK_FRAME_CLOCK_PHASE_UPDATE", zxv_number(4));                           \
  zxv_export("GDK_FRAME_CLOCK_PHASE_LAYOUT", zxv_number(8));                           \
  zxv_export("GDK_FRAME_CLOCK_PHASE_PAINT", zxv_number(16));                           \
  zxv_export("GDK_FRAME_CLOCK_PHASE_RESUME_EVENTS", zxv_number(32));                   \
  zxv_export("GDK_FRAME_CLOCK_PHASE_AFTER_PAINT", zxv_number(64));                     \
  zxv_export("gdk_frame_timings_ref", zxv_callback(gf_ref));                           \
  zxv_export("gdk_frame_timings_unref", zxv_callback(gf_unref));                       \
  zxv_export("gdk_frame_clock_get_frame_counter", zxv_callback(gf_counter));           \
  zxv_export("gdk_frame_clock_get_history_start", zxv_callback(gf_start));             \
  zxv_export("gdk_frame_clock_get_timings", zxv_callback(gf_get));                     \
  zxv_export("gdk_frame_clock_get_current_timings", zxv_callback(gf_current));         \
  zxv_export("gdk_frame_clock_get_frame_time", zxv_callback(gf_time));                 \
  zxv_export("gdk_frame_clock_get_refresh_info", zxv_callback(gf_refresh));            \
  zxv_export("gdk_frame_clock_request_phase", zxv_callback(gf_request));               \
  zxv_export("gdk_frame_clock_begin_updating", zxv_callback(gf_begin));                \
  zxv_export("gdk_frame_clock_end_updating", zxv_callback(gf_end));                    \
  zxv_export("gdk_frame_timings_get_frame_counter", zxv_callback(gf_id));              \
  zxv_export("gdk_frame_timings_get_frame_time", zxv_callback(gf_stamp));              \
  zxv_export("gdk_frame_timings_get_refresh_interval", zxv_callback(gf_interval));     \
  zxv_export("gdk_frame_timings_get_presentation_time", zxv_callback(gf_presented));   \
  zxv_export("gdk_frame_timings_get_predicted_presentation_time",                      \
             zxv_callback(gf_predicted));                                              \
  zxv_export("gdk_frame_timings_get_complete", zxv_callback(gf_complete));             \
  zxv_export("gtk3_frame_tick", zxv_callback(gf_tick));                                \
  zxv_export("gtk3_frame_feedback", zxv_callback(gf_feedback))
