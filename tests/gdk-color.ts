import * as fixture from "./gdk-color-fixture.c";
import { print } from "ziran";

export function main() {
  const g: any = fixture;
  const cases: any[] = [
    // GDK_CASES
  ];
  for (const row of cases) {
    for (const rgba of [true, false]) {
      const expected = row[rgba ? 1 : 2];
      const v = rgba ? g.gdk_rgba_parse(row[0]) : g.gdk_color_parse(row[0]);
      if (v === null && expected === null) {
        continue;
      }
      if (!v || !expected) {
        throw new Error(JSON.stringify([row, v]));
      }
      const copy = rgba ? g.gdk_rgba_copy(v) : g.gdk_color_copy(v);
      const actual = [
        copy.red,
        copy.green,
        copy.blue,
        rgba ? copy.alpha : copy.pixel,
        rgba ? g.gdk_rgba_to_string(copy) : g.gdk_color_to_string(copy),
        rgba ? g.gdk_rgba_hash(copy) : g.gdk_color_hash(copy)
      ];
      for (let i = 0; i < 6; i++) {
        if (
          i < 4 ? Math.abs(actual[i] - expected[i]) > 1e-14 : actual[i] !== expected[i]
        ) {
          throw new Error(JSON.stringify([row, actual]));
        }
      }
      if (rgba) {
        if (!g.gdk_rgba_equal(copy, v)) {
          throw new Error(row[0]);
        }
        copy.alpha += 0.1;
        if (g.gdk_rgba_equal(copy, v)) {
          throw new Error(row[0]);
        }
        g.gdk_rgba_free(copy);
      } else {
        copy.pixel = 27;
        if (!g.gdk_color_equal(copy, v) || g.gdk_color_hash(copy) !== expected[5]) {
          throw new Error(row[0]);
        }
        copy.red ^= 1;
        if (g.gdk_color_equal(copy, v)) {
          throw new Error(row[0]);
        }
        g.gdk_color_free(copy);
      }
      if (copy.red !== undefined || v.red === undefined) {
        throw new Error(row[0]);
      }
    }
  }
  print(cases.length);
}
