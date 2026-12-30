import { write_fixture } from "./builder-fixture.c";
import * as g from "ziran/gtk3/view";
import { print } from "ziran";

const b = g.gtk_builder_new();
const xml =
  "<interface><requires lib='gtk+' version='3.20'/><object class='GtkBox' id='root'><property name='orientation'>vertical</property><property name='spacing'>7</property><child><object class='GtkLabel' id='title'><property name='label'>Hé &amp; &#x41;</property><property name='visible'>yes</property></object><packing><property name='padding'>5</property></packing></child></object></interface>";
print(g.gtk_builder_add_from_string(b, xml, -1));
const root = g.gtk_builder_get_object(b, "root"),
  title = g.gtk_builder_get_object(b, "title");
print(
  g.gtk_builder_get_objects(b).length,
  g.gtk_orientable_get_orientation(root),
  g.gtk_box_get_spacing(root),
  g.gtk_buildable_get_name(title),
  g.gtk_label_get_text(title),
  g.gtk_widget_get_visible(title) ? 1 : 0,
  g.gtk_box_query_child_packing(root, title).padding
);
const u = g.gtk_ui_manager_new(),
  group = g.gtk_action_group_new("group"),
  a = g.gtk_action_new("Open", "_Open", null, null);
g.gtk_action_group_add_action(group, a);
g.gtk_action_group_add_action(group, g.gtk_action_new("File", "File", null, null));
g.gtk_ui_manager_insert_action_group(u, group, 0);
print(g.gtk_ui_manager_get_ui(u));
const id = g.gtk_ui_manager_add_ui_from_string(
  u,
  "<ui><menubar name='bar'><menu action='File'><menuitem action='Open'/><separator/><placeholder name='extra'/></menu></menubar><toolbar name='tools'><toolitem action='Open'/></toolbar></ui>",
  -1
);
g.gtk_ui_manager_ensure_update(u);
print(
  id,
  g.gtk_ui_manager_get_action(u, "/bar/File/Open") === a ? 1 : 0,
  g.gtk_ui_manager_get_widget(u, "/ui/bar/File") ? 1 : 0,
  g.gtk_ui_manager_get_toplevels(u, 5).length,
  g.gtk_ui_manager_get_add_tearoffs(u) ? 1 : 0
);
print(g.gtk_action_get_proxies(a).length);
print(g.gtk_ui_manager_get_ui(u));
const next = g.gtk_ui_manager_new_merge_id(u);
print(next);
g.gtk_ui_manager_add_ui(u, next, "/bar/File/extra", "second", "Open", 32, false);
print(g.gtk_ui_manager_get_ui(u));
g.gtk_ui_manager_remove_ui(u, next);
print(g.gtk_ui_manager_get_ui(u));
g.gtk_ui_manager_remove_ui(u, id);
print(g.gtk_ui_manager_get_ui(u));
const selected = g.gtk_builder_new();
g.gtk_builder_set_translation_domain(selected, "example");
print(
  g.gtk_builder_get_translation_domain(selected),
  g.gtk_builder_add_objects_from_string(selected, xml, -1, ["title"]),
  g.gtk_builder_get_objects(selected).length,
  g.gtk_builder_get_object(selected, "root") ? 1 : 0
);
const data = g.gtk_builder_new_from_string(
  "<interface><object class='GtkListStore' id='store'><columns><column type='gchararray'/><column type='gint'/></columns><data><row><col id='0'>Apple</col><col id='1'>19</col></row></data></object></interface>",
  -1
);
const model = g.gtk_builder_get_object(data, "store"),
  it = g.gtk_tree_model_get_iter_first(model);
print(
  g.gtk_tree_model_get_value(model, it, 0),
  g.gtk_tree_model_get_value(model, it, 1)
);
print(
  g.gtk_builder_add_from_string(
    b,
    "<interface><object class='Invalid'/></interface>",
    -1
  ),
  g.gtk_builder_add_from_string(b, "<interface></bad>", -1),
  g.gtk_ui_manager_add_ui_from_string(u, "<ui><bad/></ui>", -1)
);
const signals = g.gtk_builder_new_from_string(
  "<interface><object class='GtkButton' id='constructor'><signal name='clicked' handler='picked'/></object></interface>",
  -1
);

function picked(button: any, data: any) {
  print(g.gtk_buildable_get_name(button), data);
}

g.gtk_builder_add_callback_symbols(signals, ["picked", picked]);
g.gtk_builder_connect_signals(signals, "connected");
g.gtk_button_clicked(g.gtk_builder_get_object(signals, "constructor"));
const ext = g.gtk_builder_new(),
  box = g.gtk_box_new(0, 0);
const tpl =
  "<interface><template class='GtkBox' parent='GtkContainer'><property name='spacing'>12</property><child><object class='GtkButton' id='go'/></child></template></interface>";
const ok = g.gtk_builder_extend_with_template(
  ext,
  box,
  g.gtk_builder_get_type_from_name(ext, "GtkBox"),
  tpl,
  tpl.length
);
print(
  ok,
  g.gtk_box_get_spacing(box),
  g.gtk_builder_get_object(ext, "GtkBox") === box ? 1 : 0,
  g.gtk_builder_get_object(ext, "go") ? 1 : 0
);
const app = g.gtk_application_new(null, 0);
g.gtk_builder_set_application(ext, app);
print(g.gtk_builder_get_application(ext) === app ? 1 : 0);
print(
  g.gtk_builder_value_from_string_type(ext, "gint", "0x2a"),
  g.gtk_builder_value_from_string_type(ext, "GtkOrientation", "vertical"),
  g.gtk_builder_value_from_string(ext, { value_type: "gboolean" }, "True") ? 1 : 0
);
write_fixture();
const file = "builder.ui";
const loaded = g.gtk_builder_new_from_file(file),
  prompt = g.gtk_builder_get_object(loaded, "prompt"),
  entry = g.gtk_builder_get_object(loaded, "entry"),
  manager = g.gtk_builder_get_object(loaded, "manager");
print(
  g.gtk_label_get_text(prompt),
  g.gtk_entry_get_text(entry),
  g.gtk_label_get_mnemonic_widget(prompt) === entry ? 1 : 0,
  g.gtk_ui_manager_get_widget(manager, "/tools") ===
    g.gtk_builder_get_object(loaded, "tools")
    ? 1
    : 0,
  g.gtk_ui_manager_get_action(manager, "/tools/Save") ===
    g.gtk_builder_get_object(loaded, "Save")
    ? 1
    : 0
);
const part = g.gtk_builder_new();
const count = g.gtk_builder_add_objects_from_file(part, file, ["entry"]);
print(count, g.gtk_builder_get_objects(part).length);
