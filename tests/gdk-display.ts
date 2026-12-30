import * as g from "ziran/gtk3/gdk";
import { print } from "ziran";

function line(values: any[]) {
  print(values.join(" "));
}

function pixel(p: any) {
  line([p.mask, p.shift, p.precision]);
}

export function main() {
  const d = g.gdk_display_open({
    width_mm: 339,
    height_mm: 191,
    resolution: 96,
    monitors: [{ width: 1280, height: 720, width_mm: 339, height_mm: 190 }]
  });
  const s = g.gdk_screen_get_default(),
    m = g.gdk_display_get_primary_monitor(d);
  const r = g.gdk_monitor_get_geometry(m);
  line([
    g.gdk_display_get_n_screens(d),
    g.gdk_screen_get_number(s),
    g.gdk_screen_get_n_monitors(s),
    g.gdk_screen_get_primary_monitor(s),
    g.gdk_monitor_is_primary(m) ? 1 : 0,
    r.x,
    r.y,
    r.width,
    r.height,
    g.gdk_monitor_get_scale_factor(m),
    g.gdk_screen_get_width_mm(s),
    g.gdk_screen_get_height_mm(s),
    g.gdk_monitor_get_width_mm(m),
    g.gdk_monitor_get_height_mm(m)
  ]);
  line([
    g.gdk_display_get_default_screen(d) === s ? 1 : 0,
    g.gdk_screen_get_display(s) === d ? 1 : 0,
    g.gdk_monitor_get_display(m) === d ? 1 : 0,
    g.gdk_display_get_monitor_at_point(d, -300, 2000) === m ? 1 : 0,
    g.gdk_screen_get_monitor_at_window(s, g.gdk_screen_get_root_window(s)),
    g.gdk_visual_get_best_depth(),
    g.gdk_visual_get_best_type()
  ]);
  const leader = g.gdk_display_get_default_group(d);
  line([
    g.gdk_window_get_window_type(leader),
    g.gdk_window_get_parent(leader) === g.gdk_screen_get_root_window(s) ? 1 : 0,
    g.gdk_window_is_visible(leader) ? 1 : 0,
    g.gdk_screen_is_composited(s) ? 1 : 0
  ]);
  const v = g.gdk_visual_get_system();
  line([
    g.gdk_visual_get_depth(v),
    g.gdk_visual_get_visual_type(v),
    g.gdk_visual_get_byte_order(v),
    g.gdk_visual_get_colormap_size(v),
    g.gdk_visual_get_bits_per_rgb(v),
    g.gdk_visual_get_depth(g.gdk_screen_get_rgba_visual(s)),
    g.gdk_visual_get_best_with_depth(16) === null ? 1 : 0,
    g.gdk_visual_get_best_with_type(g.GDK_VISUAL_DIRECT_COLOR) !== null ? 1 : 0,
    g.gdk_visual_get_best_with_both(32, g.GDK_VISUAL_TRUE_COLOR) !== null ? 1 : 0
  ]);
  pixel(g.gdk_visual_get_red_pixel_details(v));
  pixel(g.gdk_visual_get_green_pixel_details(v));
  pixel(g.gdk_visual_get_blue_pixel_details(v));
  const before = g.gdk_screen_get_resolution(s);
  g.gdk_screen_set_resolution(s, 111.5);
  const after = g.gdk_screen_get_resolution(s);
  g.gdk_screen_set_resolution(s, -8);
  line([before, after, g.gdk_screen_get_resolution(s)]);
  const manager = g.gdk_display_manager_get(),
    other = g.gdk_display_manager_open_display(manager, g.gdk_display_get_name(d));
  g.gdk_display_manager_set_default_display(manager, other);
  line([
    other !== d ? 1 : 0,
    g.gdk_display_get_default() === other ? 1 : 0,
    g.gdk_display_manager_list_displays(manager).length
  ]);
  g.gdk_display_close(other);
  line([
    g.gdk_display_is_closed(other) ? 1 : 0,
    g.gdk_display_get_default() === d ? 1 : 0
  ]);
}
