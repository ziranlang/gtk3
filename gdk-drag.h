// GTK 3.24.49 gdkdnd.c (LGPL-2.1+) is the API reference. The portable
// backend exchanges local protocol events through the owning display queue.
static Value gwd_drag_context_get_device(Value c) {
  return zx_get(c, "device");
}

static Value gwd_drag_context_get_source_window(Value c) {
  return zx_get(c, "source_window");
}

static Value gwd_drag_context_get_dest_window(Value c) {
  return zx_get(c, "dest_window");
}

static Value gwd_drag_context_get_drag_window(Value c) {
  return zx_get(c, "drag_window");
}

static Value gwd_drag_context_list_targets(Value c) {
  return zx_get(c, "targets");
}

static double gwd_drag_context_get_protocol(Value c) {
  return gw_num(c, zx("protocol"));
}

static double gwd_drag_context_get_actions(Value c) {
  return gw_num(c, zx("actions"));
}

static double gwd_drag_context_get_suggested_action(Value c) {
  return gw_num(c, zx("suggested_action"));
}

static double gwd_drag_context_get_selected_action(Value c) {
  return gw_num(c, zx("selected_action"));
}

static double gwd_drag_get_selection(Value c) {
  return gw_num(c, zx("selection"));
}

static void gwd_drag_context_set_device(Value c, Value device) {
  if (zxv_truth(device) && zx_equal(zx_get(device, "display"), zx_get(c, "display")) &&
      !zxv_truth(zx_get(c, "managed"))) {
    zx_set(c, "device", device);
  }
}

static Value gwd_drag_begin_from_point(Value w, Value device, Value targets, double x,
                                       double y) {
  if (gw_dead(w) || !zxv_truth(device) ||
      !zx_equal(gw_get_display(w), zx_get(device, "display"))) {
    return zx_null();
  }
  Value c = zx_props("source_window", w, "display", gw_get_display(w), "device", device,
                     "dest_window", zx_null(), "x_root", x, "y_root", y);
  zx_set(c, "targets",
         zxv_is_array(targets) ? zxv_range(targets, 0, zxv_length(targets))
                               : zx_array());
  Value icon =
      gw_new(zx_get(gw_get_screen(w), "root"),
             zx_props("window_type", 3, "width", 1, "height", 1, "x", x, "y", y), 12);
  gw_set_pass_through(icon, zx_bool(1));
  zx_set(c, "drag_window", icon);
  return c;
}

static Value gwd_drag_begin_for_device(Value w, Value device, Value targets) {
  if (!zxv_truth(device)) {
    return zx_null();
  }
  return gwd_drag_begin_from_point(w, device, targets, gw_num(device, zx("x")),
                                   gw_num(device, zx("y")));
}

static Value gwd_drag_begin(Value w, Value targets) {
  return gwd_drag_begin_for_device(w, gw_pointer(w), targets);
}

static void gwd_position(Value c) {
  Value icon = gwd_drag_context_get_drag_window(c);
  if (!gw_dead(icon)) {
    gw_move(icon, gw_num(c, zx("x_root")) - gw_num(c, zx("hot_x")),
            gw_num(c, zx("y_root")) - gw_num(c, zx("hot_y")));
  }
}

static void gwd_drag_context_set_hotspot(Value c, double x, double y) {
  zx_set(c, "hot_x", x);
  zx_set(c, "hot_y", y);
  gwd_position(c);
}

static Value gwd_drag_find_window_for_screen(Value c, Value icon, Value screen,
                                             double x, double y) {
  Value w = zx_get(screen, "root"), target = zx_null();
  if (zx_equal(zx_get(screen, "display"), zx_get(c, "display"))) {
    while (zxv_truth(w)) {
      Value hit = gw_hit(w, x, y);
      if (!zxv_truth(hit) || zx_equal(hit, icon)) {
        break;
      }
      if (zxv_truth(zx_get(hit, "dnd"))) {
        target = hit;
      }
      x -= gw_num(hit, zx("x"));
      y -= gw_num(hit, zx("y"));
      w = hit;
    }
  }
  return zx_props("dest_window", target, "protocol", zxv_truth(target) ? 6 : 0);
}

static void gwd_post(Value c, int type, double time) {
  Value w = type == DRAG_STATUS_EVENT || type == DROP_FINISHED_EVENT
                ? gwd_drag_context_get_source_window(c)
                : gwd_drag_context_get_dest_window(c);
  if (gw_dead(w)) {
    return;
  }
  Value event = zx_props("type", type, "window", w, "context", c, "time", time,
                         "device", gwd_drag_context_get_device(c));
  zx_set(event, "x_root", zx_get(c, "x_root"));
  zx_set(event, "y_root", zx_get(c, "y_root"));
  zx_set(event, "screen", gw_get_screen(w));
  display_put_event(gw_get_display(w), event);
}

static Value gwd_drag_context_manage_dnd(Value c, Value ipc, double actions) {
  if (gw_dead(ipc) || zxv_truth(zx_get(c, "managed")) || zxv_truth(zx_get(c, "done")) ||
      !zx_equal(gw_get_display(ipc), zx_get(c, "display"))) {
    return zx_bool(0);
  }
  if (gd_input_device_grab(gwd_drag_context_get_device(c), ipc, 0, zx_bool(0), 516,
                           zx_null(), 0)) {
    return zx_bool(0);
  }
  zx_set(c, "managed", ipc);
  zx_set(c, "actions", actions);
  gw_show(gwd_drag_context_get_drag_window(c));
  return zx_bool(1);
}

static Value gwd_drag_motion(Value c, Value dest, double protocol, double x, double y,
                             double suggested, double actions, double time) {
  if (zxv_truth(zx_get(c, "done")) || zxv_truth(zx_get(c, "dropped"))) {
    return zx_bool(0);
  }
  if (zxv_truth(dest) &&
      (protocol != 6 || gw_dead(dest) || !zxv_truth(zx_get(dest, "dnd")) ||
       !zx_equal(gw_get_display(dest), zx_get(c, "display")))) {
    return zx_bool(0);
  }
  Value previous = gwd_drag_context_get_dest_window(c);
  zx_set(c, "x_root", x);
  zx_set(c, "y_root", y);
  gwd_position(c);
  if (!zx_equal(dest, previous)) {
    if (zxv_truth(previous)) {
      gwd_post(c, DRAG_LEAVE_EVENT, time);
    }
    zx_set(c, "dest_window", dest);
    zx_set(c, "protocol", zxv_truth(dest) ? protocol : 0);
    zx_set(c, "selection",
           zxv_truth(dest) ? gdksel_atom(zx("GdkLocalDNDSelection")) : 0);
    zx_set(c, "selected_action", 0);
    zx_set(c, "pending", zx_bool(0));
    if (zxv_truth(dest)) {
      gwd_post(c, DRAG_ENTER_EVENT, time);
    }
  }
  if (!zxv_truth(dest)) {
    return zx_bool(0);
  }
  if (zxv_truth(zx_get(c, "pending"))) {
    return zx_bool(1);
  }
  zx_set(c, "actions", actions);
  zx_set(c, "suggested_action", suggested);
  zx_set(c, "pending", zx_bool(1));
  gwd_post(c, DRAG_MOTION_EVENT, time);
  return zx_bool(0);
}

static void gwd_drag_status(Value c, double action, double time) {
  if (!zxv_truth(zx_get(c, "pending")) || zxv_truth(zx_get(c, "done"))) {
    return;
  }
  zx_set(c, "pending", zx_bool(0));
  zx_set(c, "selected_action", (int)action & (int)gwd_drag_context_get_actions(c));
  gwd_post(c, DRAG_STATUS_EVENT, time);
}

static void gwd_drag_drop(Value c, double time) {
  if (zxv_truth(zx_get(c, "done")) || zxv_truth(zx_get(c, "dropped")) ||
      gw_dead(gwd_drag_context_get_dest_window(c))) {
    return;
  }
  zx_set(c, "dropped", zx_bool(1));
  gwd_post(c, DROP_START_EVENT, time);
}

static void gwd_drag_drop_done(Value c, Value success) {
  if (zxv_truth(zx_get(c, "done"))) {
    return;
  }
  zx_set(c, "done", zx_bool(1));
  zx_set(c, "failed", zx_bool(!zxv_truth(success)));
  if (zxv_truth(zx_get(c, "managed"))) {
    gd_input_device_ungrab(gwd_drag_context_get_device(c), 0);
  }
  gw_destroy(gwd_drag_context_get_drag_window(c));
}

static Value gwd_drag_drop_succeeded(Value c) {
  return zx_bool(!zxv_truth(zx_get(c, "failed")));
}

static void gwd_drop_finish(Value c, Value success, double time) {
  if (!zxv_truth(zx_get(c, "dropped")) || zxv_truth(zx_get(c, "done"))) {
    return;
  }
  gwd_drag_drop_done(c, success);
  gwd_post(c, DROP_FINISHED_EVENT, time);
}

static void gwd_drop_reply(Value c, Value accepted, double time) {
  if (!zxv_truth(zx_get(c, "dropped")) || zxv_truth(zx_get(c, "done"))) {
    return;
  }
  zx_set(c, "accepted", accepted);
  if (!zxv_truth(accepted)) {
    gwd_drop_finish(c, zx_bool(0), time);
  }
}

static void gwd_drag_abort(Value c, double time) {
  if (zxv_truth(zx_get(c, "done"))) {
    return;
  }
  if (zxv_truth(gwd_drag_context_get_dest_window(c))) {
    gwd_post(c, DRAG_LEAVE_EVENT, time);
  }
  zx_set(c, "dest_window", zx_null());
  zx_set(c, "selected_action", 0);
  zx_set(c, "protocol", 0);
  gwd_drag_drop_done(c, zx_bool(0));
}

extern zx_value gdk_drag_context_get_device(zx_value c);
extern zx_value gdk_drag_context_get_source_window(zx_value c);
extern zx_value gdk_drag_context_get_dest_window(zx_value c);
extern zx_value gdk_drag_context_get_drag_window(zx_value c);
extern zx_value gdk_drag_context_list_targets(zx_value c);
extern double gdk_drag_context_get_protocol(zx_value c);
extern double gdk_drag_context_get_actions(zx_value c);
extern double gdk_drag_context_get_suggested_action(zx_value c);
extern double gdk_drag_context_get_selected_action(zx_value c);
extern double gdk_drag_get_selection(zx_value c);
extern void gdk_drag_context_set_device(zx_value c, zx_value device);
extern zx_value gdk_drag_begin_from_point(zx_value w, zx_value device, zx_value targets,
                                          double x, double y);
extern zx_value gdk_drag_begin_for_device(zx_value w, zx_value device,
                                          zx_value targets);
extern zx_value gdk_drag_begin(zx_value w, zx_value targets);
extern void gdk_drag_context_set_hotspot(zx_value c, double x, double y);
extern zx_value gdk_drag_find_window_for_screen(zx_value c, zx_value icon,
                                                zx_value screen, double x, double y);
extern zx_value gdk_drag_context_manage_dnd(zx_value c, zx_value ipc, double actions);
extern zx_value gdk_drag_motion(zx_value c, zx_value dest, double protocol, double x,
                                double y, double suggested, double actions,
                                double time);
extern void gdk_drag_status(zx_value c, double action, double time);
extern void gdk_drag_drop(zx_value c, double time);
extern void gdk_drag_drop_done(zx_value c, zx_value success);
extern zx_value gdk_drag_drop_succeeded(zx_value c);
extern void gdk_drop_finish(zx_value c, zx_value success, double time);
extern void gdk_drop_reply(zx_value c, zx_value accepted, double time);
extern void gdk_drag_abort(zx_value c, double time);
extern double GDK_ACTION_DEFAULT;
extern double GDK_ACTION_COPY;
extern double GDK_ACTION_MOVE;
extern double GDK_ACTION_LINK;
extern double GDK_ACTION_PRIVATE;
extern double GDK_ACTION_ASK;
extern double GDK_DRAG_PROTO_NONE;
extern double GDK_DRAG_PROTO_MOTIF;
extern double GDK_DRAG_PROTO_XDND;
extern double GDK_DRAG_PROTO_ROOTWIN;
extern double GDK_DRAG_PROTO_WIN32_DROPFILES;
extern double GDK_DRAG_PROTO_OLE2;
extern double GDK_DRAG_PROTO_LOCAL;
extern double GDK_DRAG_PROTO_WAYLAND;
extern double GDK_DRAG_CANCEL_NO_TARGET;
extern double GDK_DRAG_CANCEL_USER_CANCELLED;
extern double GDK_DRAG_CANCEL_ERROR;
#define register_gdk_drag()                                                            \
  zxv_export("gdk_drag_context_get_device",                                            \
             zxv_callback(gwd_drag_context_get_device));                               \
  zxv_export("gdk_drag_context_get_source_window",                                     \
             zxv_callback(gwd_drag_context_get_source_window));                        \
  zxv_export("gdk_drag_context_get_dest_window",                                       \
             zxv_callback(gwd_drag_context_get_dest_window));                          \
  zxv_export("gdk_drag_context_get_drag_window",                                       \
             zxv_callback(gwd_drag_context_get_drag_window));                          \
  zxv_export("gdk_drag_context_list_targets",                                          \
             zxv_callback(gwd_drag_context_list_targets));                             \
  zxv_export("gdk_drag_context_get_protocol",                                          \
             zxv_callback(gwd_drag_context_get_protocol));                             \
  zxv_export("gdk_drag_context_get_actions",                                           \
             zxv_callback(gwd_drag_context_get_actions));                              \
  zxv_export("gdk_drag_context_get_suggested_action",                                  \
             zxv_callback(gwd_drag_context_get_suggested_action));                     \
  zxv_export("gdk_drag_context_get_selected_action",                                   \
             zxv_callback(gwd_drag_context_get_selected_action));                      \
  zxv_export("gdk_drag_get_selection", zxv_callback(gwd_drag_get_selection));          \
  zxv_export("gdk_drag_context_set_device",                                            \
             zxv_callback(gwd_drag_context_set_device));                               \
  zxv_export("gdk_drag_begin_from_point", zxv_callback(gwd_drag_begin_from_point));    \
  zxv_export("gdk_drag_begin_for_device", zxv_callback(gwd_drag_begin_for_device));    \
  zxv_export("gdk_drag_begin", zxv_callback(gwd_drag_begin));                          \
  zxv_export("gdk_drag_context_set_hotspot",                                           \
             zxv_callback(gwd_drag_context_set_hotspot));                              \
  zxv_export("gdk_drag_find_window_for_screen",                                        \
             zxv_callback(gwd_drag_find_window_for_screen));                           \
  zxv_export("gdk_drag_context_manage_dnd",                                            \
             zxv_callback(gwd_drag_context_manage_dnd));                               \
  zxv_export("gdk_drag_motion", zxv_callback(gwd_drag_motion));                        \
  zxv_export("gdk_drag_status", zxv_callback(gwd_drag_status));                        \
  zxv_export("gdk_drag_drop", zxv_callback(gwd_drag_drop));                            \
  zxv_export("gdk_drag_drop_done", zxv_callback(gwd_drag_drop_done));                  \
  zxv_export("gdk_drag_drop_succeeded", zxv_callback(gwd_drag_drop_succeeded));        \
  zxv_export("gdk_drop_finish", zxv_callback(gwd_drop_finish));                        \
  zxv_export("gdk_drop_reply", zxv_callback(gwd_drop_reply));                          \
  zxv_export("gdk_drag_abort", zxv_callback(gwd_drag_abort));                          \
  zxv_export("GDK_ACTION_DEFAULT", zxv_number(1));                                     \
  zxv_export("GDK_ACTION_COPY", zxv_number(2));                                        \
  zxv_export("GDK_ACTION_MOVE", zxv_number(4));                                        \
  zxv_export("GDK_ACTION_LINK", zxv_number(8));                                        \
  zxv_export("GDK_ACTION_PRIVATE", zxv_number(16));                                    \
  zxv_export("GDK_ACTION_ASK", zxv_number(32));                                        \
  zxv_export("GDK_DRAG_PROTO_NONE", zxv_number(0));                                    \
  zxv_export("GDK_DRAG_PROTO_MOTIF", zxv_number(1));                                   \
  zxv_export("GDK_DRAG_PROTO_XDND", zxv_number(2));                                    \
  zxv_export("GDK_DRAG_PROTO_ROOTWIN", zxv_number(3));                                 \
  zxv_export("GDK_DRAG_PROTO_WIN32_DROPFILES", zxv_number(4));                         \
  zxv_export("GDK_DRAG_PROTO_OLE2", zxv_number(5));                                    \
  zxv_export("GDK_DRAG_PROTO_LOCAL", zxv_number(6));                                   \
  zxv_export("GDK_DRAG_PROTO_WAYLAND", zxv_number(7));                                 \
  zxv_export("GDK_DRAG_CANCEL_NO_TARGET", zxv_number(0));                              \
  zxv_export("GDK_DRAG_CANCEL_USER_CANCELLED", zxv_number(1));                         \
  zxv_export("GDK_DRAG_CANCEL_ERROR", zxv_number(2));
