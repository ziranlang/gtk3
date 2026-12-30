#include <stdio.h>

// Native GTK and the ZX image each have their own file namespace.
static void write_fixture(void) {
  FILE *f = fopen("builder.ui", "w");
  if (!f) {
    return;
  }
  fputs("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<interface>\n"
        "  <!-- Deliberately reference an object defined later in the file. -->\n"
        "  <object class=\"GtkLabel\" id=\"prompt\">\n"
        "    <property name=\"label\"><![CDATA[Name <required>]]></property>\n"
        "    <property name=\"mnemonic-widget\">entry</property>\n"
        "  </object>\n"
        "  <object class=\"GtkEntry\" id=\"entry\">\n"
        "    <property name=\"text\">Málaga</property>\n"
        "  </object>\n"
        "  <object class=\"GtkUIManager\" id=\"manager\">\n"
        "    <child>\n"
        "      <object class=\"GtkActionGroup\" id=\"commands\">\n"
        "        <child>\n"
        "          <object class=\"GtkAction\" id=\"Save\">\n"
        "            <property name=\"name\">Save</property>\n"
        "            <property name=\"label\">_Save</property>\n"
        "          </object>\n"
        "        </child>\n"
        "      </object>\n"
        "    </child>\n"
        "    <ui>\n"
        "      <toolbar name=\"tools\"><toolitem action=\"Save\"/></toolbar>\n"
        "    </ui>\n"
        "  </object>\n"
        "  <object class=\"GtkToolbar\" id=\"tools\" constructor=\"manager\"/>\n"
        "</interface>\n",
        f);
  fclose(f);
}
