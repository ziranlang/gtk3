import * as g from "ziran/gtk3/gdk";
import { test_host, test_open } from "./gdk-display-service.c";
import { print } from "ziran";

export function main() {
  const host = test_host();
  if (!test_open()) {
    throw new Error("open failed");
  }
  const d = g.gdk_display_open({ host });
  const m = g.gdk_display_get_primary_monitor(d);
  const r = g.gdk_monitor_get_geometry(m);
  print([r.width, r.height, g.gdk_monitor_get_scale_factor(m)].join(" "));
  g.gdk_display_close(d);
  host(["close", 0, 0, null]);
}
