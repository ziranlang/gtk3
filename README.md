# GTK 3 views for ZX

Import `ziran/gtk3/view`. `gtk3_cell_intersects(x,y,width,height,ax,ay,aw,ah,nx,ny,nw,nh)` returns 1 for positive-area overlap with the allocated icon or name rectangle and 0 otherwise. Use bin-window coordinates throughout. Empty renderers and padding between renderers do not count. A file browser or photo picker can supply its measured allocations directly.

The behavior reference is [GTK 3.24.49 gtkiconview.c](https://github.com/GNOME/gtk/blob/3.24.49/gtk/gtkiconview.c) (LGPL-2.1-or-later). This independent BSD implementation uses ZX values. The SDK UI and raster packages do not own GTK renderer selection. Linking GTK would require a host display and GObject. No GTK code or binary ABI is included.
