#include "ui_theme.h"

void ui_strip(lv_obj_t *obj)
{
    if (obj == NULL) {
        return;
    }
    lv_obj_remove_style_all(obj);
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_radius(obj, 0, 0);
    lv_obj_set_style_shadow_width(obj, 0, 0);
    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_clickable(obj, false);
    lv_obj_set_scrollable(obj, false);
}

void ui_clickable(lv_obj_t *obj)
{
    if (obj == NULL) {
        return;
    }
    lv_obj_set_clickable(obj, true);
    lv_obj_set_style_transform_pivot_x(obj, LV_PCT(50), 0);
    lv_obj_set_style_transform_pivot_y(obj, LV_PCT(50), 0);
    lv_obj_set_style_transform_scale(obj, 241, LV_STATE_PRESSED);
    lv_obj_set_style_opa(obj, (lv_opa_t)220, LV_STATE_PRESSED);
}

void ui_style_card(lv_obj_t *obj)
{
    lv_obj_set_style_bg_color(obj, ui_col(COL_CARD), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(obj, ui_col(COL_LINE), 0);
    lv_obj_set_style_border_width(obj, 1, 0);
    lv_obj_set_style_radius(obj, 21, 0);
}

void ui_style_keyboard(lv_obj_t *kb)
{
    if (kb == NULL) {
        return;
    }
    lv_obj_set_style_bg_color(kb, ui_col(COL_BG), 0);
    lv_obj_set_style_bg_opa(kb, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(kb, 1, 0);
    lv_obj_set_style_border_side(kb, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_color(kb, ui_col(COL_LINE), 0);
    lv_obj_set_style_pad_all(kb, 6, 0);
    lv_obj_set_style_pad_gap(kb, 5, 0);
    lv_obj_set_style_text_font(kb, &lv_font_montserrat_16, LV_PART_ITEMS);
    lv_obj_set_style_text_color(kb, ui_col(COL_INK), LV_PART_ITEMS);
    lv_obj_set_style_bg_color(kb, ui_col(COL_CARD), LV_PART_ITEMS);
    lv_obj_set_style_bg_opa(kb, LV_OPA_COVER, LV_PART_ITEMS);
    lv_obj_set_style_border_width(kb, 1, LV_PART_ITEMS);
    lv_obj_set_style_border_color(kb, ui_col(COL_LINE), LV_PART_ITEMS);
    lv_obj_set_style_radius(kb, 9, LV_PART_ITEMS);
    lv_obj_set_style_shadow_width(kb, 0, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(kb, ui_col(0x2A3318), LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_text_color(kb, ui_col(COL_LIME), LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(kb, ui_col(COL_LIME), LV_PART_ITEMS | LV_STATE_PRESSED);
    lv_obj_set_style_text_color(kb, ui_col(COL_LIME_INK), LV_PART_ITEMS | LV_STATE_PRESSED);
    lv_obj_set_style_transform_scale(kb, 246, LV_PART_ITEMS | LV_STATE_PRESSED);
}

/* Voyage keyboard (figma .panel .desk-keyboard): navy deck with a brass top edge, parchment
   keys with a rope edge, navy special keys with brass edges, coral when pressed. */
void ui_style_keyboard_voyage(lv_obj_t *kb)
{
    if (kb == NULL) {
        return;
    }
    static lv_font_t kb_font;

    /* Fredoka letters; the key symbols (backspace, enter, arrows) come from Montserrat */
    if (kb_font.get_glyph_dsc == NULL) {
        kb_font = ui_font_fredoka_16;
        kb_font.fallback = &lv_font_montserrat_16;
    }
    ui_style_keyboard(kb);
    lv_obj_set_style_bg_color(kb, ui_col(0x1A5570), 0);
    lv_obj_set_style_bg_grad_color(kb, ui_col(COL_V_NIGHT), 0);
    lv_obj_set_style_bg_grad_dir(kb, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_border_width(kb, 3, 0);
    lv_obj_set_style_border_color(kb, ui_col(COL_V_BRASS), 0);
    lv_obj_set_style_text_font(kb, &kb_font, LV_PART_ITEMS);
    lv_obj_set_style_text_color(kb, ui_col(COL_V_DEEP), LV_PART_ITEMS);
    lv_obj_set_style_bg_color(kb, ui_col(COL_V_PARCH), LV_PART_ITEMS);
    lv_obj_set_style_border_color(kb, ui_col(COL_V_ROPE), LV_PART_ITEMS);
    lv_obj_set_style_shadow_width(kb, 1, LV_PART_ITEMS);
    lv_obj_set_style_shadow_spread(kb, 0, LV_PART_ITEMS);
    lv_obj_set_style_shadow_offset_y(kb, 2, LV_PART_ITEMS);
    lv_obj_set_style_shadow_color(kb, ui_col(COL_V_ROPE_DK), LV_PART_ITEMS);
    lv_obj_set_style_shadow_opa(kb, LV_OPA_COVER, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(kb, ui_col(0x2A6680), LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_text_color(kb, ui_col(COL_V_BRASS_HI), LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_border_color(kb, ui_col(COL_V_BRASS), LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(kb, ui_col(COL_V_CORAL), LV_PART_ITEMS | LV_STATE_PRESSED);
    lv_obj_set_style_text_color(kb, ui_col(COL_V_CREAM), LV_PART_ITEMS | LV_STATE_PRESSED);
}

void ui_style_textarea(lv_obj_t *ta)
{
    if (ta == NULL) {
        return;
    }
    /* Voyage field (figma): light parchment fill, rope outline, sea-deep text, coral caret. */
    lv_obj_set_height(ta, 43);
    lv_obj_set_style_bg_color(ta, ui_col(0xFFFDF4), 0);
    lv_obj_set_style_bg_opa(ta, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(ta, 2, 0);
    lv_obj_set_style_border_color(ta, ui_col(COL_V_ROPE), 0);
    lv_obj_set_style_border_opa(ta, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(ta, 10, 0);
    lv_obj_set_style_pad_hor(ta, 14, 0);
    lv_obj_set_style_text_font(ta, &ui_font_dm_14, 0);
    lv_obj_set_style_text_color(ta, ui_col(COL_V_DEEP), 0);
    lv_obj_set_style_text_color(ta, ui_col(COL_V_MUTED), LV_PART_TEXTAREA_PLACEHOLDER);
    /* Caret only on the focused box; coral to match the figma focus caret. */
    lv_obj_set_style_border_width(ta, 0, LV_PART_CURSOR);
    lv_obj_set_style_border_width(ta, 2, LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_border_side(ta, LV_BORDER_SIDE_LEFT, LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_border_color(ta, ui_col(COL_V_CORAL), LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_border_opa(ta, LV_OPA_COVER, LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_pad_left(ta, 0, LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(ta, LV_OPA_TRANSP, LV_PART_CURSOR | LV_STATE_FOCUSED);
}

void ui_style_primary_button(lv_obj_t *btn)
{
    if (btn == NULL) {
        return;
    }
    lv_obj_set_style_radius(btn, 15, 0);
    lv_obj_set_style_bg_color(btn, ui_col(COL_LIME), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0xC4E55C), LV_STATE_PRESSED);
    lv_obj_set_style_opa(btn, LV_OPA_COVER, LV_STATE_PRESSED);
    lv_obj_set_style_transform_scale(btn, 246, LV_STATE_PRESSED);
}

void ui_style_outline_button(lv_obj_t *btn)
{
    if (btn == NULL) {
        return;
    }
    lv_obj_set_style_radius(btn, 15, 0);
    lv_obj_set_style_bg_color(btn, ui_col(COL_CARD), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_border_color(btn, ui_col(COL_LINE), 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x22261D), LV_STATE_PRESSED);
    lv_obj_set_style_border_color(btn, lv_color_hex(0x3E4627), LV_STATE_PRESSED);
    lv_obj_set_style_opa(btn, (lv_opa_t)180, LV_STATE_DISABLED);
}

void ui_style_crew_button(lv_obj_t *btn)
{
    if (btn == NULL) {
        return;
    }
    lv_obj_set_style_radius(btn, 11, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_TRANSP, LV_STATE_PRESSED);
}

/* --------------------------------------------------------------------------
 * Voyage theme
 * -------------------------------------------------------------------------- */

/* figma .panel::before chart grid: 1px lines every 26px at ~3% navy. Drawn in the root's own
   draw event (one callback, no objects) so the grid costs no LVGL heap. */
static void backdrop_grid_cb(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_target_obj(e);
    lv_layer_t *layer = lv_event_get_layer(e);
    lv_area_t a;
    lv_draw_line_dsc_t d;
    int32_t v;

    lv_obj_get_coords(obj, &a);
    lv_draw_line_dsc_init(&d);
    d.color = ui_col(0x115467);
    d.opa = (lv_opa_t)7;
    d.width = 1;
    for (v = 25; v < 480; v += 26) {
        d.p1.x = a.x1;
        d.p2.x = a.x2;
        d.p1.y = d.p2.y = a.y1 + v;
        lv_draw_line(layer, &d);
        d.p1.y = a.y1;
        d.p2.y = a.y2;
        d.p1.x = d.p2.x = a.x1 + v;
        lv_draw_line(layer, &d);
    }
}

void ui_voyage_backdrop(lv_obj_t *root)
{
    if (root == NULL) {
        return;
    }
    lv_obj_set_style_bg_color(root, ui_col(COL_V_PAPER), 0);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);
    (void)lv_obj_remove_event_cb(root, backdrop_grid_cb);
    lv_obj_add_event_cb(root, backdrop_grid_cb, LV_EVENT_DRAW_MAIN, NULL);
}

void ui_voyage_backdrop_remove(lv_obj_t *root)
{
    if (root != NULL) {
        (void)lv_obj_remove_event_cb(root, backdrop_grid_cb);
    }
}

/* Shared voyage styles: one lv_style_t per look, added to every object that uses it, instead
   of ~10 local style properties per object (each local property is a small allocation in
   the ESP32's internal RAM). */
static lv_style_t s_st_plank;
static lv_style_t s_st_coral;
static lv_style_t s_st_coral_pr;
static lv_style_t s_st_parch;
static lv_style_t s_st_parch_pr;
static lv_style_t s_st_medal;
static lv_style_t s_st_porthole;
static lv_style_t s_st_plaque;
static bool s_voyage_styles_ready;

static void drop_edge(lv_style_t *st, uint32_t col, int32_t y)
{
    /* figma "box-shadow: 0 Npx 0 colour": a hard offset edge under the object */
    lv_style_set_shadow_width(st, 1);
    lv_style_set_shadow_offset_y(st, y);
    lv_style_set_shadow_spread(st, 0);
    lv_style_set_shadow_color(st, ui_col(col));
    lv_style_set_shadow_opa(st, LV_OPA_COVER);
}

static void voyage_styles_init(void)
{
    if (s_voyage_styles_ready) {
        return;
    }
    s_voyage_styles_ready = true;

    lv_style_init(&s_st_plank);
    lv_style_set_bg_color(&s_st_plank, ui_col(COL_V_PARCH));
    lv_style_set_bg_grad_color(&s_st_plank, ui_col(COL_V_PARCH_2));
    lv_style_set_bg_grad_dir(&s_st_plank, LV_GRAD_DIR_VER);
    lv_style_set_bg_opa(&s_st_plank, LV_OPA_COVER);
    lv_style_set_border_width(&s_st_plank, 2);
    lv_style_set_border_color(&s_st_plank, ui_col(COL_V_ROPE));
    lv_style_set_radius(&s_st_plank, 12);
    drop_edge(&s_st_plank, COL_V_ROPE_DK, 3);

    lv_style_init(&s_st_coral);
    lv_style_set_radius(&s_st_coral, 99);
    lv_style_set_bg_color(&s_st_coral, ui_col(0xE0684D));
    lv_style_set_bg_grad_color(&s_st_coral, ui_col(COL_V_CORAL));
    lv_style_set_bg_grad_dir(&s_st_coral, LV_GRAD_DIR_VER);
    lv_style_set_bg_opa(&s_st_coral, LV_OPA_COVER);
    lv_style_set_border_width(&s_st_coral, 2);
    lv_style_set_border_color(&s_st_coral, ui_col(COL_V_CORAL_DK));
    lv_style_set_text_color(&s_st_coral, ui_col(COL_V_CREAM));
    drop_edge(&s_st_coral, 0x7D2F20, 3);
    lv_style_init(&s_st_coral_pr);
    lv_style_set_bg_color(&s_st_coral_pr, ui_col(0xC95038));
    lv_style_set_bg_grad_color(&s_st_coral_pr, ui_col(0xB8472F));
    lv_style_set_opa(&s_st_coral_pr, LV_OPA_COVER);
    lv_style_set_transform_scale(&s_st_coral_pr, 246);

    lv_style_init(&s_st_parch);
    lv_style_set_radius(&s_st_parch, 12);
    lv_style_set_bg_color(&s_st_parch, ui_col(COL_V_PARCH));
    lv_style_set_bg_grad_dir(&s_st_parch, LV_GRAD_DIR_NONE);
    lv_style_set_bg_opa(&s_st_parch, LV_OPA_COVER);
    lv_style_set_border_width(&s_st_parch, 2);
    lv_style_set_border_color(&s_st_parch, ui_col(COL_V_ROPE));
    lv_style_set_text_color(&s_st_parch, ui_col(COL_V_NAVY));
    drop_edge(&s_st_parch, COL_V_ROPE_DK, 3);
    lv_style_init(&s_st_parch_pr);
    lv_style_set_bg_color(&s_st_parch_pr, ui_col(0xF1E4C4));
    lv_style_set_opa(&s_st_parch_pr, LV_OPA_COVER);
    lv_style_set_transform_scale(&s_st_parch_pr, 246);

    lv_style_init(&s_st_medal);
    lv_style_set_radius(&s_st_medal, LV_RADIUS_CIRCLE);
    lv_style_set_bg_color(&s_st_medal, ui_col(0x1F6D8A));
    lv_style_set_bg_grad_color(&s_st_medal, ui_col(0x153F59));
    lv_style_set_bg_grad_dir(&s_st_medal, LV_GRAD_DIR_VER);
    lv_style_set_bg_opa(&s_st_medal, LV_OPA_COVER);
    lv_style_set_border_width(&s_st_medal, 2);
    lv_style_set_border_color(&s_st_medal, ui_col(COL_V_BRASS));

    lv_style_init(&s_st_porthole);
    lv_style_set_border_width(&s_st_porthole, 3);
    drop_edge(&s_st_porthole, COL_V_ROPE_DK, 3);

    lv_style_init(&s_st_plaque);
    lv_style_set_radius(&s_st_plaque, 10);
    lv_style_set_bg_color(&s_st_plaque, ui_col(0x1D6F8F));
    lv_style_set_bg_grad_color(&s_st_plaque, ui_col(COL_V_NIGHT));
    lv_style_set_bg_grad_dir(&s_st_plaque, LV_GRAD_DIR_VER);
    lv_style_set_bg_opa(&s_st_plaque, LV_OPA_COVER);
    lv_style_set_border_width(&s_st_plaque, 2);
    lv_style_set_border_color(&s_st_plaque, ui_col(COL_V_BRASS));
    drop_edge(&s_st_plaque, COL_V_ROPE_DK, 3);
}

/* ui_strip() leaves bg_opa/border/radius/shadow as *local* properties, and local properties
   win over added styles, so clear those before adding a shared voyage style. */
static void clear_strip_locals(lv_obj_t *obj)
{
    (void)lv_obj_remove_local_style_prop(obj, LV_STYLE_BG_OPA, 0);
    (void)lv_obj_remove_local_style_prop(obj, LV_STYLE_BORDER_WIDTH, 0);
    (void)lv_obj_remove_local_style_prop(obj, LV_STYLE_RADIUS, 0);
    (void)lv_obj_remove_local_style_prop(obj, LV_STYLE_SHADOW_WIDTH, 0);
}

static void drop_voyage_button_styles(lv_obj_t *btn)
{
    lv_obj_remove_style(btn, &s_st_coral, 0);
    lv_obj_remove_style(btn, &s_st_coral_pr, LV_STATE_PRESSED);
    lv_obj_remove_style(btn, &s_st_parch, 0);
    lv_obj_remove_style(btn, &s_st_parch_pr, LV_STATE_PRESSED);
}

void ui_style_plank(lv_obj_t *obj)
{
    if (obj == NULL) {
        return;
    }
    voyage_styles_init();
    clear_strip_locals(obj);
    lv_obj_add_style(obj, &s_st_plank, 0);
}

void ui_style_coral_button(lv_obj_t *btn)
{
    if (btn == NULL) {
        return;
    }
    voyage_styles_init();
    drop_voyage_button_styles(btn);
    clear_strip_locals(btn);
    lv_obj_add_style(btn, &s_st_coral, 0);
    lv_obj_add_style(btn, &s_st_coral_pr, LV_STATE_PRESSED);
}

void ui_style_parch_button(lv_obj_t *btn)
{
    if (btn == NULL) {
        return;
    }
    voyage_styles_init();
    drop_voyage_button_styles(btn);
    clear_strip_locals(btn);
    lv_obj_add_style(btn, &s_st_parch, 0);
    lv_obj_add_style(btn, &s_st_parch_pr, LV_STATE_PRESSED);
}

void ui_style_brass_medal(lv_obj_t *obj)
{
    if (obj == NULL) {
        return;
    }
    voyage_styles_init();
    clear_strip_locals(obj);
    lv_obj_add_style(obj, &s_st_medal, 0);
}

void ui_style_porthole(lv_obj_t *btn)
{
    if (btn == NULL) {
        return;
    }
    ui_style_brass_medal(btn);
    lv_obj_add_style(btn, &s_st_porthole, 0);
}

void ui_style_navy_plaque(lv_obj_t *obj)
{
    if (obj == NULL) {
        return;
    }
    voyage_styles_init();
    clear_strip_locals(obj);
    lv_obj_add_style(obj, &s_st_plaque, 0);
}

void ui_style_voyage_switch(lv_obj_t *track, lv_obj_t *knob, bool on)
{
    /* figma: track 46x26, 2px border, 3px padding -> 36x16 inner; knob 16, travel 20. */
    if (track != NULL) {
        lv_obj_set_size(track, 46, 26);
        lv_obj_set_style_radius(track, 99, 0);
        lv_obj_set_style_border_width(track, 2, 0);
        lv_obj_set_style_border_color(track, ui_col(on ? COL_V_BRASS : COL_V_ROPE), 0);
        lv_obj_set_style_bg_color(track, ui_col(on ? COL_V_NAVY : 0xCBB894), 0);
        lv_obj_set_style_bg_opa(track, LV_OPA_COVER, 0);
    }
    if (knob != NULL) {
        lv_obj_set_size(knob, 16, 16);
        lv_obj_set_style_radius(knob, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(knob, ui_col(on ? COL_V_BRASS_HI : COL_V_PARCH), 0);
        lv_obj_set_style_bg_opa(knob, LV_OPA_COVER, 0);
        lv_obj_align(knob, LV_ALIGN_LEFT_MID, on ? 23 : 3, 0);
    }
}

lv_obj_t *ui_voyage_caps(lv_obj_t *parent, const char *text, uint32_t col)
{
    lv_obj_t *lab = lv_label_create(parent);

    lv_obj_set_clickable(lab, false);
    lv_obj_set_style_text_font(lab, &ui_font_home_brand, 0);
    lv_obj_set_style_text_color(lab, ui_col(col), 0);
    lv_obj_set_style_text_letter_space(lab, 2, 0);
    lv_label_set_text(lab, text);
    return lab;
}

lv_obj_t *ui_voyage_section(lv_obj_t *parent, const char *text)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_t *rule;

    ui_strip(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, 14);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 8, 0);
    (void)ui_voyage_caps(row, text, COL_V_RUST);
    rule = lv_line_create(row);
    {
        static const lv_point_precise_t pts[2] = { { 0, 0 }, { 400, 0 } };
        lv_line_set_points(rule, pts, 2);
    }
    lv_obj_set_flex_grow(rule, 1);
    lv_obj_set_style_line_width(rule, 2, 0);
    lv_obj_set_style_line_color(rule, ui_col(COL_V_ROPE), 0);
    lv_obj_set_style_line_opa(rule, (lv_opa_t)115, 0);
    lv_obj_set_style_line_dash_width(rule, 6, 0);
    lv_obj_set_style_line_dash_gap(rule, 5, 0);
    return row;
}
