#include <gdk/gdk.h>
#include <stdio.h>
static int layouts;

static void phase(GdkFrameClock *clock, const char *name) {
  if (gdk_frame_clock_get_frame_counter(clock) == 0) {
    puts(name);
  }
  if (!strcmp(name, "update")) {
    gdk_frame_clock_request_phase(clock, GDK_FRAME_CLOCK_PHASE_LAYOUT |
                                             GDK_FRAME_CLOCK_PHASE_PAINT);
  } else if (!strcmp(name, "layout") && !layouts++) {
    gdk_frame_clock_request_phase(clock, GDK_FRAME_CLOCK_PHASE_LAYOUT);
  }
}

int main(int argc, char **argv) {
  gdk_init(&argc, &argv);
  GdkWindowAttr a = {.width = 20, .height = 20, .window_type = GDK_WINDOW_TOPLEVEL};
  GdkWindow *w = gdk_window_new(NULL, &a, 0);
  GdkFrameClock *clock = gdk_window_get_frame_clock(w);
  gint64 interval, shown;
  gdk_frame_clock_get_refresh_info(clock, gdk_frame_clock_get_frame_time(clock),
                                   &interval, &shown);
  printf("%ld %ld %d %ld %ld\n", (long)gdk_frame_clock_get_frame_counter(clock),
         (long)gdk_frame_clock_get_history_start(clock),
         gdk_frame_clock_get_current_timings(clock) == NULL, (long)interval,
         (long)shown);
  const char *phases[] = {"before-paint", "update", "layout", "paint", "after-paint"};
  for (int i = 0; i < 5; i++) {
    g_signal_connect(clock, phases[i], G_CALLBACK(phase), (void *)phases[i]);
  }
  gdk_window_show(w);
  gdk_frame_clock_begin_updating(clock);
  gdk_frame_clock_begin_updating(clock);
  gdk_frame_clock_end_updating(clock);
  while (gdk_frame_clock_get_frame_counter(clock) < 18) {
    g_main_context_iteration(NULL, TRUE);
  }
  gdk_frame_clock_end_updating(clock);
  GdkFrameTimings *t = gdk_frame_clock_get_current_timings(clock);
  printf("%ld %ld %d %d %d %d\n", (long)gdk_frame_timings_get_frame_counter(t),
         (long)gdk_frame_clock_get_history_start(clock),
         gdk_frame_clock_get_timings(clock, 2) == NULL,
         gdk_frame_clock_get_timings(clock, 3) != NULL,
         gdk_frame_clock_get_timings(clock, 19) == NULL,
         gdk_frame_timings_get_frame_time(t) >
             gdk_frame_timings_get_frame_time(gdk_frame_clock_get_timings(clock, 17)));
  return 0;
}
