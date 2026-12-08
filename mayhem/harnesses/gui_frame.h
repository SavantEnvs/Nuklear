/* One frame of a widget-rich GUI (windows, menus, combos, popups, trees, groups, charts, sliders,
 * properties, color picker, list view, canvas primitives). All widget state lives in struct gui_state,
 * which each input zeroes, so a result depends only on that input. */
#ifndef GUI_FRAME_H
#define GUI_FRAME_H
#include "nk_events.h"

struct gui_state {
    nk_flags win_flags;
    int check, option, prop_i, combo_sel, sel[4], popup, list_rows;
    float slider, prop_f, knob;
    nk_size progress;
    struct nk_colorf color;
    char buf[64]; int buf_len;
    float pts[16];
    uint8_t shape;
    struct nk_color shape_col;
};

static void gui_state_init(struct gui_state *s, struct fz *f)
{
    int i;
    memset(s, 0, sizeof(*s));
    s->win_flags = (nk_flags)fz_u16(f) & (NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE | NK_WINDOW_CLOSABLE |
                                         NK_WINDOW_MINIMIZABLE | NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_TITLE |
                                         NK_WINDOW_SCROLL_AUTO_HIDE | NK_WINDOW_BACKGROUND);
    s->slider = 0.5f; s->prop_f = 1.0f; s->prop_i = 10; s->knob = 0.0f; s->progress = 20;
    s->color.r = 0.2f; s->color.g = 0.4f; s->color.b = 0.6f; s->color.a = 1.0f;
    s->list_rows = fz_u8(f);
    s->shape = fz_u8(f);
    for (i = 0; i < 16; ++i) s->pts[i] = (float)((int)fz_u16(f) % 640 - 64);
    s->shape_col = nk_rgba(fz_u8(f), fz_u8(f), fz_u8(f), fz_u8(f));
}

static void gui_frame(struct nk_context *ctx, struct gui_state *s)
{
    static const char *items[] = { "Apple", "Banana", "Cherry", "Durian \xe2\x82\xac", "Elderberry" };
    if (nk_begin(ctx, "Widgets", nk_rect(10, 10, 360, 460), s->win_flags | NK_WINDOW_TITLE)) {
        nk_menubar_begin(ctx);
        nk_layout_row_begin(ctx, NK_STATIC, 25, 2);
        nk_layout_row_push(ctx, 45);
        if (nk_menu_begin_label(ctx, "MENU", NK_TEXT_LEFT, nk_vec2(120, 200))) {
            nk_layout_row_dynamic(ctx, 25, 1);
            nk_menu_item_label(ctx, "Hide", NK_TEXT_LEFT);
            nk_progress(ctx, &s->progress, 100, NK_MODIFIABLE);
            nk_slider_int(ctx, 0, &s->prop_i, 100, 1);
            nk_menu_end(ctx);
        }
        nk_layout_row_push(ctx, 60);
        if (nk_menu_begin_label(ctx, "ADVANCED", NK_TEXT_LEFT, nk_vec2(200, 300))) {
            nk_layout_row_dynamic(ctx, 25, 1);
            if (nk_tree_push(ctx, NK_TREE_NODE, "Sub", NK_MINIMIZED)) {
                nk_menu_item_label(ctx, "Item", NK_TEXT_RIGHT);
                nk_tree_pop(ctx);
            }
            nk_menu_end(ctx);
        }
        nk_layout_row_end(ctx);
        nk_menubar_end(ctx);

        nk_layout_row_dynamic(ctx, 25, 2);
        if (nk_button_label(ctx, "Popup")) s->popup = 1;
        nk_checkbox_label(ctx, "check", &s->check);
        if (nk_option_label(ctx, "a", s->option == 0)) s->option = 0;
        if (nk_option_label(ctx, "b", s->option == 1)) s->option = 1;
        nk_layout_row_dynamic(ctx, 25, 1);
        nk_slider_float(ctx, 0, &s->slider, 1.0f, 0.01f);
        nk_property_int(ctx, "#int:", -1000, &s->prop_i, 1000, 1, 1);
        nk_property_float(ctx, "#float:", -10.0f, &s->prop_f, 10.0f, 0.1f, 0.2f);
        nk_labelf(ctx, NK_TEXT_LEFT, "value %d %.3f", s->prop_i, s->prop_f);
        nk_label_wrap(ctx, "A fairly long label that wraps across several lines of the window.");
        nk_combobox(ctx, items, 5, &s->combo_sel, 25, nk_vec2(200, 200));
        nk_edit_string(ctx, NK_EDIT_FIELD, s->buf, &s->buf_len, (int)sizeof(s->buf), nk_filter_default);
        if (nk_tree_push(ctx, NK_TREE_TAB, "Tree", NK_MAXIMIZED)) {
            nk_layout_row_dynamic(ctx, 20, 2);
            nk_selectable_label(ctx, "s0", NK_TEXT_LEFT, &s->sel[0]);
            nk_selectable_label(ctx, "s1", NK_TEXT_CENTERED, &s->sel[1]);
            nk_layout_row_dynamic(ctx, 60, 1);
            nk_knob_float(ctx, 0.0f, &s->knob, 10.0f, 0.5f, NK_DOWN, 30.0f);
            nk_tree_pop(ctx);
        }
        nk_layout_row_dynamic(ctx, 100, 1);
        if (nk_chart_begin(ctx, NK_CHART_LINES, 16, -100.0f, 600.0f)) {
            int i;
            nk_chart_add_slot(ctx, NK_CHART_COLUMN, 16, 0.0f, 600.0f);
            for (i = 0; i < 16; ++i) { nk_chart_push_slot(ctx, s->pts[i], 0); nk_chart_push_slot(ctx, s->pts[15 - i], 1); }
            nk_chart_end(ctx);
        }
        nk_layout_row_dynamic(ctx, 120, 1);
        s->color = nk_color_picker(ctx, s->color, NK_RGBA);
        nk_layout_row_dynamic(ctx, 25, 1);
        nk_color_pick(ctx, &s->color, NK_RGB);
        nk_layout_row_dynamic(ctx, 100, 1);
        if (nk_group_begin(ctx, "Group", NK_WINDOW_BORDER | NK_WINDOW_TITLE)) {
            struct nk_list_view lv;
            nk_layout_row_dynamic(ctx, 60, 1);
            if (nk_list_view_begin(ctx, &lv, "list", NK_WINDOW_BORDER, 18, s->list_rows)) {
                int i;
                nk_layout_row_dynamic(ctx, 18, 1);
                for (i = 0; i < lv.count; ++i) nk_labelf(ctx, NK_TEXT_LEFT, "row %d", lv.begin + i);
                nk_list_view_end(&lv);
            }
            nk_group_end(ctx);
        }
        if (nk_contextual_begin(ctx, 0, nk_vec2(120, 120), nk_window_get_bounds(ctx))) {
            nk_layout_row_dynamic(ctx, 25, 1);
            nk_contextual_item_label(ctx, "ctx item", NK_TEXT_CENTERED);
            nk_contextual_end(ctx);
        }
        if (nk_widget_is_hovered(ctx)) nk_tooltip(ctx, "tooltip text");
        if (s->popup) {
            if (nk_popup_begin(ctx, NK_POPUP_STATIC, "About", NK_WINDOW_CLOSABLE, nk_rect(20, 100, 220, 120))) {
                nk_layout_row_dynamic(ctx, 25, 1);
                nk_label(ctx, "Nuklear popup", NK_TEXT_LEFT);
                if (nk_button_label(ctx, "OK")) { s->popup = 0; nk_popup_close(ctx); }
                nk_popup_end(ctx);
            } else s->popup = 0;
        }
    }
    nk_end(ctx);

    if (nk_begin(ctx, "Canvas", nk_rect(200, 200, 300, 300), NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE | NK_WINDOW_NO_SCROLLBAR)) {
        struct nk_command_buffer *c = nk_window_get_canvas(ctx);
        const float *p = s->pts;
        nk_stroke_line(c, p[0], p[1], p[2], p[3], 1.0f + (s->shape & 3), s->shape_col);
        /* sizes and radii are non-negative, as a widget layout would produce */
        nk_fill_rect(c, nk_rect(p[4], p[5], fabsf(p[6]) / 4, fabsf(p[7]) / 4), (float)(s->shape & 7), s->shape_col);
        nk_stroke_rect(c, nk_rect(p[8], p[9], fabsf(p[10]) / 4, fabsf(p[11]) / 4), (float)(s->shape >> 5), 2.0f, s->shape_col);
        nk_fill_circle(c, nk_rect(p[12], p[13], fabsf(p[14]) / 4, fabsf(p[15]) / 4), s->shape_col);
        nk_stroke_circle(c, nk_rect(p[1], p[0], fabsf(p[3]) / 4, fabsf(p[2]) / 4), 1.0f, s->shape_col);
#ifndef GUI_NO_ARCS /* the rawfb backend does not implement arc commands (it asserts) */
        nk_fill_arc(c, p[4], p[6], fabsf(p[8]) / 8, 0.0f, (float)(s->shape) / 40.0f, s->shape_col);
        nk_stroke_arc(c, p[5], p[7], fabsf(p[9]) / 8, 0.0f, (float)(s->shape) / 40.0f, 1.0f, s->shape_col);
#endif
        nk_fill_triangle(c, p[0], p[1], p[2], p[3], p[4], p[5], s->shape_col);
        nk_stroke_triangle(c, p[6], p[7], p[8], p[9], p[10], p[11], 1.0f, s->shape_col);
        nk_stroke_curve(c, p[0], p[1], p[4], p[5], p[8], p[9], p[12], p[13], 1.0f, s->shape_col);
        nk_fill_polygon(c, p, 2 + (s->shape % 7), s->shape_col);
        nk_stroke_polygon(c, p, 2 + (s->shape % 7), 1.0f, s->shape_col);
        nk_stroke_polyline(c, p, 2 + (s->shape % 7), 1.0f, s->shape_col);
        nk_fill_rect_multi_color(c, nk_rect(p[2], p[3], 80, 40), s->shape_col, nk_rgb(255, 0, 0), nk_rgb(0, 255, 0), nk_rgb(0, 0, 255));
        nk_draw_text(c, nk_rect(p[10], p[11], 120, 20), "canvas text", 11, ctx->style.font, nk_rgb(0, 0, 0), s->shape_col);
    }
    nk_end(ctx);
}
#endif
