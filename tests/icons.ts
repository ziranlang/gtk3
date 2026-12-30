import * as g from "ziran/gtk3/view";
import { print } from "ziran";

function dimensions(p: any) {
  print(p.width, p.height);
}

function sizes(s: any) {
  const a = g.gtk_icon_set_get_sizes(s);
  for (let i = 0; i < a.length; i++) {
    print("size", a[i]);
  }
}

function source(s: any) {
  print(
    g.gtk_icon_source_get_direction(s),
    g.gtk_icon_source_get_state(s),
    g.gtk_icon_source_get_size(s),
    g.gtk_icon_source_get_direction_wildcarded(s),
    g.gtk_icon_source_get_state_wildcarded(s),
    g.gtk_icon_source_get_size_wildcarded(s),
    g.gtk_icon_source_get_icon_name(s) ? 1 : 0,
    g.gtk_icon_source_get_filename(s) ? 1 : 0,
    g.gtk_icon_source_get_pixbuf(s) ? 1 : 0
  );
}

export function main() {
  const custom = g.gtk_icon_size_register("test-size", 17, 31);
  g.gtk_icon_size_register_alias("alias", custom);
  print(custom, g.gtk_icon_size_from_name("alias"));
  for (let i = 1; i <= custom; i++) {
    const d = g.gtk_icon_size_lookup(i);
    print(g.gtk_icon_size_get_name(i), d.width, d.height);
  }
  const p = { src: "picture", width: 21, height: 13 },
    s = g.gtk_icon_source_new();
  const demo = g.gtk_icon_theme_new(),
    filename = "/icons/Demo/22x22/actions/demo-action.png";
  g.gtk_icon_theme_set_screen(demo, {
    iconRoots: {
      "/icons": {
        example: "demo-action",
        icons: [
          {
            theme: "Demo",
            name: "demo-action",
            context: "Actions",
            size: 22,
            filename,
            pixbuf: p
          }
        ]
      }
    }
  });
  g.gtk_icon_theme_set_search_path(demo, ["/icons"], 1);
  g.gtk_icon_theme_set_custom_theme(demo, "Demo");
  print(
    g.gtk_icon_theme_get_example_icon_name(demo),
    g.gtk_icon_theme_has_icon(demo, "demo-action"),
    g.gtk_icon_theme_list_icons(demo, "Actions").indexOf("demo-action") >= 0 ? 1 : 0
  );
  const foundDemo = g.gtk_icon_theme_lookup_icon(demo, "demo-action-extra", 14, 24);
  print(
    g.gtk_icon_info_get_base_size(foundDemo),
    g.gtk_icon_info_get_filename(foundDemo) === filename ? 1 : 0
  );
  dimensions(g.gtk_icon_info_load_icon(foundDemo));
  source(s);
  g.gtk_icon_source_set_icon_name(s, "example");
  g.gtk_icon_source_set_direction(s, 2);
  g.gtk_icon_source_set_size(s, 6);
  g.gtk_icon_source_set_state(s, 1);
  g.gtk_icon_source_set_size_wildcarded(s, 0);
  source(s);
  const copy = g.gtk_icon_source_copy(s);
  g.gtk_icon_source_set_filename(s, "/tmp/example.png");
  source(s);
  g.gtk_icon_source_set_pixbuf(s, p);
  source(s);
  source(copy);
  const set = g.gtk_icon_set_new();
  g.gtk_icon_set_add_source(set, s);
  g.gtk_icon_source_set_size(s, 1);
  sizes(set);
  const second = g.gtk_icon_set_new_from_pixbuf(p);
  sizes(second);
  const ctx = { direction: 1, state: 0 };
  dimensions(g.gtk_icon_set_render_icon_pixbuf(second, ctx, 1));
  dimensions(g.gtk_icon_set_render_icon_pixbuf(second, ctx, 6));
  dimensions(g.gtk_icon_set_render_icon_pixbuf(second, ctx, custom));
  dimensions(g.gtk_icon_set_render_icon_pixbuf(set, ctx, 6));
  sizes(g.gtk_icon_set_copy(set));
  const f = g.gtk_icon_factory_new();
  g.gtk_icon_factory_add(f, "test-item", set);
  print(
    g.gtk_icon_factory_lookup(f, "test-item") === set ? 1 : 0,
    g.gtk_icon_factory_lookup_default("test-item") ? 1 : 0
  );
  g.gtk_icon_factory_add_default(f);
  print(g.gtk_icon_factory_lookup_default("test-item") === set ? 1 : 0);
  g.gtk_icon_factory_remove_default(f);
  print(g.gtk_icon_factory_lookup_default("test-item") ? 1 : 0);
  g.gtk_stock_add(
    [
      {
        stock_id: "sample-stock",
        label: "Sample",
        modifier: 4,
        keyval: 32,
        translation_domain: "example"
      }
    ],
    1
  );
  const ids = g.gtk_stock_list_ids();
  for (let i = 0; i < ids.length; i++) {
    const id = ids[i],
      item = g.gtk_stock_lookup(id);
    print(
      id,
      item ? item.label : "-",
      item ? item.modifier : 0,
      item ? item.keyval : 0,
      item ? item.translation_domain : "-",
      g.gtk_icon_factory_lookup_default(id) ? 1 : 0
    );
  }
  const t = g.gtk_icon_theme_new();
  g.gtk_icon_theme_set_search_path(t, ["/one", "/two"], 2);
  g.gtk_icon_theme_append_search_path(t, "/three");
  g.gtk_icon_theme_prepend_search_path(t, "/zero");
  const paths = g.gtk_icon_theme_get_search_path(t);
  for (let i = 0; i < paths.length; i++) {
    print(paths[i]);
  }
  const info = g.gtk_icon_info_new_for_pixbuf(t, p);
  print(
    g.gtk_icon_info_get_base_size(info),
    g.gtk_icon_info_get_base_scale(info),
    g.gtk_icon_info_get_builtin_pixbuf(info) === p ? 1 : 0,
    g.gtk_icon_info_is_symbolic(info),
    g.gtk_icon_info_copy(info) === info ? 1 : 0
  );
  dimensions(g.gtk_icon_info_load_icon(info));
  g.gtk_icon_theme_add_builtin_icon("zx-fixture", 22, p);
  print(
    g.gtk_icon_theme_has_icon(t, "zx-fixture"),
    g.gtk_icon_theme_get_icon_sizes(t, "zx-fixture")[0]
  );
  for (let scale = 1; scale <= 2; scale++) {
    for (let flags = 4; flags <= 20; flags += 16) {
      const found = g.gtk_icon_theme_choose_icon_for_scale(
        t,
        ["zx-nonexistent", "zx-fixture"],
        16,
        scale,
        flags
      );
      print(
        g.gtk_icon_info_get_base_size(found),
        g.gtk_icon_info_get_base_scale(found),
        g.gtk_icon_info_get_builtin_pixbuf(found) === p ? 1 : 0
      );
      dimensions(g.gtk_icon_info_load_icon(found));
    }
  }
  dimensions(g.gtk_icon_theme_load_icon(t, "zx-fixture", 14, 16));
  g.gtk_icon_info_load_icon_async(
    info,
    null,
    (sender: any, result: any) =>
      dimensions(g.gtk_icon_info_load_icon_finish(sender, result)),
    null
  );
  print("scheduled");
}
