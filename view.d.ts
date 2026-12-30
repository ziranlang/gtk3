// Generated from the ZX01 image descriptor table.
export declare function gtk_tree_view_convert_tree_to_widget_coords(
  arg0: any,
  arg1: number,
  arg2: number
): any;

export declare function gtk_tree_view_convert_widget_to_tree_coords(
  arg0: any,
  arg1: number,
  arg2: number
): any;

export declare function gtk_tree_view_convert_bin_window_to_tree_coords(
  arg0: any,
  arg1: number,
  arg2: number
): any;

export declare function gtk_tree_view_convert_tree_to_bin_window_coords(
  arg0: any,
  arg1: number,
  arg2: number
): any;

export declare function gtk_tree_view_convert_bin_window_to_widget_coords(
  arg0: any,
  arg1: number,
  arg2: number
): any;

export declare function gtk_tree_view_convert_widget_to_bin_window_coords(
  arg0: any,
  arg1: number,
  arg2: number
): any;

export declare function gdk_rectangle_equal(arg0: any, arg1: any): any;

export declare function gdk_rectangle_union(arg0: any, arg1: any): any;

export declare function gdk_rectangle_intersect(arg0: any, arg1: any): any;

export declare function gtk_icon_view_set_item_padding(arg0: any, arg1: number): void;

export declare function gtk_icon_view_get_item_padding(arg0: any): number;

export declare function gtk_icon_view_get_cell_rect(
  arg0: any,
  arg1: number,
  arg2: any
): any;

export declare function gtk_tree_view_get_background_area(
  arg0: any,
  arg1: number,
  arg2: number
): any;

export declare function gtk_icon_view_convert_widget_to_bin_window_coords(
  arg0: any,
  arg1: number,
  arg2: number
): any;

export declare function gtk3_set_scroll_offsets(
  arg0: any,
  arg1: number,
  arg2: number,
  arg3: number
): void;

export declare function gtk3_rubberband_end(arg0: any): void;

export declare function gtk3_rubberband_update(
  arg0: any,
  arg1: number,
  arg2: number
): void;

export declare function gtk3_rubberband_begin(
  arg0: any,
  arg1: number,
  arg2: number,
  arg3: any
): void;

export declare function gtk3_clear_rows(arg0: any): void;

export declare function gtk3_set_row_cells(arg0: any, arg1: number, arg2: any): void;

export declare function gtk_tree_selection_get_tree_view(arg0: any): any;

export declare function gtk_tree_selection_get_selected(arg0: any): any;

export declare function gtk_tree_selection_unselect_range(
  arg0: any,
  arg1: number,
  arg2: number
): void;

export declare function gtk_tree_selection_select_range(
  arg0: any,
  arg1: number,
  arg2: number
): void;

export declare const GTK_SELECTION_MULTIPLE: number;
export declare const GTK_SELECTION_BROWSE: number;
export declare const GTK_SELECTION_SINGLE: number;
export declare const GTK_SELECTION_NONE: number;

export declare function gtk_widget_get_size_request(arg0: any): any;

export declare function gtk_widget_set_size_request(
  arg0: any,
  arg1: number,
  arg2: number
): void;

export declare function gtk_widget_set_sensitive(arg0: any, arg1: any): void;

export declare function gtk_widget_set_visible(arg0: any, arg1: any): void;

export declare function gtk_widget_get_sensitive(arg0: any): any;

export declare function gtk_widget_get_visible(arg0: any): any;

export declare function gtk_widget_hide(arg0: any): void;

export declare function gtk_widget_show(arg0: any): void;

export declare function gtk_tree_selection_set_mode(arg0: any, arg1: number): void;

export declare function gtk_tree_selection_get_mode(arg0: any): number;

export declare function gtk_tree_selection_path_is_selected(
  arg0: any,
  arg1: number
): any;

export declare function gtk_tree_selection_get_selected_rows(arg0: any): any;

export declare function gtk_tree_selection_unselect_all(arg0: any): void;

export declare function gtk_tree_selection_select_all(arg0: any): void;

export declare function gtk_tree_selection_unselect_path(arg0: any, arg1: number): void;

export declare function gtk_tree_selection_select_path(arg0: any, arg1: number): void;

export declare function gtk_icon_view_set_selection_mode(arg0: any, arg1: number): void;

export declare function gtk_icon_view_get_selection_mode(arg0: any): number;

export declare function gtk_icon_view_path_is_selected(arg0: any, arg1: number): any;

export declare function gtk_icon_view_get_selected_items(arg0: any): any;

export declare function gtk_icon_view_unselect_all(arg0: any): void;

export declare function gtk_icon_view_select_all(arg0: any): void;

export declare function gtk_icon_view_unselect_path(arg0: any, arg1: number): void;

export declare function gtk_icon_view_select_path(arg0: any, arg1: number): void;

export declare function gtk_tree_selection_count_selected_rows(arg0: any): number;

export declare function gtk_icon_view_get_path_at_pos(
  arg0: any,
  arg1: number,
  arg2: number
): any;

export declare function gtk_tree_view_get_path_at_pos(
  arg0: any,
  arg1: number,
  arg2: number
): any;

export declare function gtk_icon_view_get_item_at_pos(
  arg0: any,
  arg1: number,
  arg2: number
): any;

export declare function gtk_tree_view_get_selection(arg0: any): any;

export declare function gtk_tree_view_new(): any;

export declare function gtk_icon_view_new(): any;

export declare function gtk3_append_row(arg0: any, arg1: any): number;

export declare function gtk3_rectangle(
  arg0: number,
  arg1: number,
  arg2: number,
  arg3: number
): any;

export declare function gtk3_cell_intersects(
  arg0: number,
  arg1: number,
  arg2: number,
  arg3: number,
  arg4: number,
  arg5: number,
  arg6: number,
  arg7: number,
  arg8: number,
  arg9: number,
  arg10: number,
  arg11: number
): number;
