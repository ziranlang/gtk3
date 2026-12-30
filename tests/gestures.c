#include <gtk/gtk.h>
#include <stdio.h>

static void sample(GtkGesture *g) {
  GtkGestureSingle *s = GTK_GESTURE_SINGLE(g);
  GdkRectangle r = {0};
  double x = 0, y = 0, dx = 0, dy = 0;
  gboolean box = gtk_gesture_get_bounding_box(g, &r);
  gboolean start = gtk_gesture_drag_get_start_point(GTK_GESTURE_DRAG(g), &x, &y);
  gboolean offset = gtk_gesture_drag_get_offset(GTK_GESTURE_DRAG(g), &dx, &dy);
  GList *seq = gtk_gesture_get_sequences(g);
  printf(",%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%g,%g,%d,%g,%g",
         gtk_gesture_is_active(g), gtk_gesture_is_recognized(g),
         gtk_gesture_single_get_current_button(s),
         gtk_gesture_handles_sequence(g, NULL), gtk_gesture_get_sequence_state(g, NULL),
         g_list_length(seq), gtk_gesture_get_device(g) != NULL,
         gtk_gesture_get_last_event(g, NULL) != NULL, box, r.x, r.y, start, x, y,
         offset, dx, dy);
  g_list_free(seq);
}

static void coordinates(GtkEventController *c, double x, double y, gpointer data) {
  (void)c;
  (void)data;
  printf(",%g,%g", x, y);
}

static gboolean key_pressed(GtkEventControllerKey *c, guint k, guint code,
                            GdkModifierType state, gpointer data) {
  (void)data;
  printf(",%u,%u,%u,%u", k, code, state, gtk_event_controller_key_get_group(c));
  return TRUE;
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  GtkWidget *w = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_widget_show(w);
  GtkGesture *g = gtk_gesture_drag_new(w),
             *p = gtk_gesture_pan_new(w, GTK_ORIENTATION_VERTICAL),
             *z = gtk_gesture_zoom_new(w), *r = gtk_gesture_rotate_new(w),
             *m = gtk_gesture_multi_press_new(w), *sw = gtk_gesture_swipe_new(w);
  GtkEventController *c = GTK_EVENT_CONTROLLER(g),
                     *key = gtk_event_controller_key_new(w),
                     *motion = gtk_event_controller_motion_new(w),
                     *scroll = gtk_event_controller_scroll_new(w, 11);
  GSimpleActionGroup *ag = g_simple_action_group_new();
  GtkPadController *pad =
      gtk_pad_controller_new(GTK_WINDOW(w), G_ACTION_GROUP(ag), NULL);
  gtk_pad_controller_set_action(pad, GTK_PAD_ACTION_BUTTON, 0, -1, "Open", "open");
  GtkGestureSingle *s = GTK_GESTURE_SINGLE(g);
  printf("[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%g,%g,%d,%d,%d",
         gtk_event_controller_get_propagation_phase(c),
         gtk_event_controller_get_propagation_phase(key),
         gtk_event_controller_get_propagation_phase(motion),
         gtk_event_controller_get_propagation_phase(scroll),
         gtk_event_controller_get_propagation_phase(GTK_EVENT_CONTROLLER(pad)),
         gtk_event_controller_scroll_get_flags(GTK_EVENT_CONTROLLER_SCROLL(scroll)),
         gtk_gesture_single_get_button(s), gtk_gesture_single_get_touch_only(s),
         gtk_gesture_single_get_exclusive(s),
         gtk_gesture_pan_get_orientation(GTK_GESTURE_PAN(p)),
         gtk_gesture_get_window(g) != NULL,
         gtk_gesture_zoom_get_scale_delta(GTK_GESTURE_ZOOM(z)),
         gtk_gesture_rotate_get_angle_delta(GTK_GESTURE_ROTATE(r)),
         gtk_gesture_multi_press_get_area(GTK_GESTURE_MULTI_PRESS(m), NULL),
         gtk_gesture_swipe_get_velocity(GTK_GESTURE_SWIPE(sw), NULL, NULL),
         gtk_gesture_set_state(g, GTK_EVENT_SEQUENCE_CLAIMED));
  gtk_gesture_group(g, p);
  GList *list = gtk_gesture_get_group(g);
  printf(",%d,%d,%d", g_list_length(list), list->data == g, list->next->data == p);
  g_list_free(list);
  gtk_gesture_ungroup(g);
  sample(g);
  GdkDevice *dev =
      gdk_seat_get_pointer(gdk_display_get_default_seat(gtk_widget_get_display(w)));
  int types[] = {4, 3, 7, 4, 3};
  for (int i = 0; i < 5; i++) {
    GdkEvent *e = gdk_event_new(types[i]);
    e->any.window = g_object_ref(gtk_widget_get_window(w));
    gdk_event_set_device(e, dev);
    e->button.x = 12.75 + i * 3;
    e->button.y = 23.5 + i * 4;
    e->button.time = 100 + i * 10;
    e->button.state = types[i] == 4 ? 0 : GDK_BUTTON1_MASK;
    if (types[i] != 3) {
      e->button.button = 1;
    }
    printf(",%d", gtk_event_controller_handle_event(c, e));
    sample(g);
    gdk_event_free(e);
    if (i == 0) {
      printf(",%d", gtk_gesture_set_state(g, GTK_EVENT_SEQUENCE_CLAIMED));
      printf(",%d", gtk_gesture_set_sequence_state(g, NULL, GTK_EVENT_SEQUENCE_NONE));
    }
  }
  printf(",%d", gtk_gesture_set_state(g, GTK_EVENT_SEQUENCE_DENIED));
  sample(g);
  gtk_event_controller_reset(c);
  sample(g);
  GtkGesture *stylus = gtk_gesture_stylus_new(w), *lp = gtk_gesture_long_press_new(w);
  gtk_gesture_single_set_touch_only(GTK_GESTURE_SINGLE(lp), TRUE);
  gtk_gesture_single_set_exclusive(GTK_GESTURE_SINGLE(lp), TRUE);
  gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(lp), 3);
  gtk_gesture_pan_set_orientation(GTK_GESTURE_PAN(p), GTK_ORIENTATION_HORIZONTAL);
  gtk_event_controller_set_propagation_phase(c, GTK_PHASE_CAPTURE);
  gtk_event_controller_scroll_set_flags(GTK_EVENT_CONTROLLER_SCROLL(scroll),
                                        GTK_EVENT_CONTROLLER_SCROLL_BOTH_AXES);
  GdkRectangle area = {1, 2, 30, 40};
  gtk_gesture_multi_press_set_area(GTK_GESTURE_MULTI_PRESS(m), &area);
  area.width = 99;
  printf(",%d,%d,%d,%d,%d,%d,%d,%d,%d",
         gtk_gesture_single_get_touch_only(GTK_GESTURE_SINGLE(lp)),
         gtk_gesture_single_get_exclusive(GTK_GESTURE_SINGLE(lp)),
         gtk_gesture_single_get_button(GTK_GESTURE_SINGLE(lp)),
         gtk_gesture_pan_get_orientation(GTK_GESTURE_PAN(p)),
         gtk_event_controller_get_propagation_phase(c),
         gtk_event_controller_scroll_get_flags(GTK_EVENT_CONTROLLER_SCROLL(scroll)),
         gtk_event_controller_get_widget(c) == w, gtk_gesture_is_grouped_with(g, p),
         gtk_gesture_multi_press_get_area(GTK_GESTURE_MULTI_PRESS(m), &area));
  printf(",%d", area.width);
  g_signal_connect(motion, "motion", G_CALLBACK(coordinates), NULL);
  g_signal_connect(scroll, "scroll", G_CALLBACK(coordinates), NULL);
  g_signal_connect(key, "key-pressed", G_CALLBACK(key_pressed), NULL);
  int events[] = {3, 31, 8, 9, 37, 37, 38, 38, 39, 39};
  for (int i = 0; i < 10; i++) {
    GdkEvent *e = gdk_event_new(events[i]);
    e->any.window = g_object_ref(gtk_widget_get_window(w));
    gdk_event_set_device(e, dev);
    if (!i) {
      e->motion.x = 17;
      e->motion.y = 8;
      printf(",%d", gtk_event_controller_handle_event(motion, e));
      printf(",%d", gtk_event_controller_handle_event(GTK_EVENT_CONTROLLER(stylus), e));
    } else if (i == 1) {
      e->scroll.direction = GDK_SCROLL_LEFT;
      printf(",%d", gtk_event_controller_handle_event(scroll, e));
    } else if (i < 4) {
      e->key.keyval = 65;
      e->key.hardware_keycode = 38;
      e->key.state = 1;
      e->key.group = 2;
      printf(",%d", gtk_event_controller_handle_event(key, e));
    } else {
      e->touch.sequence = GUINT_TO_POINTER(i == 4 || i == 9 ? 1 : 2);
      e->touch.x = i == 4 || i == 9 ? 10 : i == 7 ? 10 : i == 6 ? 30 : 20;
      e->touch.y = i == 7 ? 30 : 10;
      e->touch.time = i * 10;
      gtk_event_controller_handle_event(GTK_EVENT_CONTROLLER(z), e);
      gtk_event_controller_handle_event(GTK_EVENT_CONTROLLER(r), e);
      double x = 0, y = 0;
      if (gtk_gesture_is_recognized(z)) {
        gtk_gesture_get_bounding_box_center(z, &x, &y);
      }
      printf(",%d,%d,%g,%g,%g,%d,%d", gtk_gesture_is_active(z),
             gtk_gesture_is_recognized(z), x, y,
             gtk_gesture_zoom_get_scale_delta(GTK_GESTURE_ZOOM(z)),
             (int)(gtk_gesture_rotate_get_angle_delta(GTK_GESTURE_ROTATE(r)) * 1000),
             gtk_gesture_get_last_updated_sequence(z) == e->touch.sequence);
    }
    gdk_event_free(e);
  }
  for (int i = 0; i < 4; i++) {
    GdkEvent *e = gdk_event_new(GDK_TOUCHPAD_PINCH);
    e->any.window = g_object_ref(gtk_widget_get_window(w));
    gdk_event_set_device(e, dev);
    e->touchpad_pinch.phase = i == 3 ? 2 : i ? 1 : 0;
    e->touchpad_pinch.n_fingers = 2;
    e->touchpad_pinch.angle_delta = i ? 0.25 : 0;
    e->touchpad_pinch.scale = 1 + i * 0.5;
    gtk_event_controller_handle_event(GTK_EVENT_CONTROLLER(z), e);
    gtk_event_controller_handle_event(GTK_EVENT_CONTROLLER(r), e);
    printf(",%d,%d,%g,%g", gtk_gesture_is_active(z), gtk_gesture_is_recognized(z),
           gtk_gesture_zoom_get_scale_delta(GTK_GESTURE_ZOOM(z)),
           gtk_gesture_rotate_get_angle_delta(GTK_GESTURE_ROTATE(r)));
    gdk_event_free(e);
  }
  puts("]");
}
