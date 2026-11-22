#include "ui_scr.h"

#include "deck/deck.h"
#include "ui_priv.h"
#include "ui_theme.h"

#include <stddef.h>
#include <stdio.h>

static lv_obj_t *s_track;
static lv_obj_t *s_artist;
static lv_obj_t *s_bar;
static lv_obj_t *s_t0;
static lv_obj_t *s_t1;
static lv_obj_t *s_play;
static uint32_t s_seq;
static deck_id_t s_id_player;

static void poll_music(void);

static void on_play(lv_event_t *e)
{
    (void)e;
    (void)deck_action(s_id_player, DECK_ACT_TOGGLE_PLAY, NULL);
    poll_music();
}

static void on_skip(lv_event_t *e)
{
    int dir = (int)(intptr_t)lv_event_get_user_data(e);
    deck_act_arg_t arg = { .i = dir };
    (void)deck_action(s_id_player, DECK_ACT_SKIP, &arg);
    poll_music();
}

static void fmt_time(char *buf, size_t n, uint16_t sec)
{
    snprintf(buf, n, "%u:%02u", sec / 60, sec % 60);
}

static void enter_music(lv_obj_t *root)
{
    lv_obj_t *art;
    lv_obj_t *center;
    lv_obj_t *prog;
    lv_obj_t *times;
    lv_obj_t *ctrl;
    lv_obj_t *main_btn;

    s_id_player = deck_create(DECK_TYPE_PLAYER, "Sounds");
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    ui_title_bar(root, "NOW PLAYING", "Sounds");

    art = lv_obj_create(root);
    ui_strip(art);
    lv_obj_set_size(art, 184, 184);
    lv_obj_set_style_radius(art, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(art, ui_col(COL_ICON_BG), 0);
    lv_obj_set_style_bg_opa(art, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(art, 14, 0);
    lv_obj_set_style_border_color(art, ui_col(0x232520), 0);
    lv_obj_set_style_margin_top(art, 8, 0);
    lv_obj_align(art, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_align(art, LV_ALIGN_TOP_MID, 0);

    center = lv_obj_create(art);
    ui_strip(center);
    lv_obj_set_size(center, 74, 74);
    lv_obj_set_style_radius(center, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(center, ui_col(COL_LIME), 0);
    lv_obj_set_style_bg_opa(center, LV_OPA_COVER, 0);
    lv_obj_center(center);
    ui_icon(center, &ui_ico_music, 35, COL_LIME_INK);
    lv_obj_center(lv_obj_get_child(center, 0));

    {
        lv_obj_t *info = lv_obj_create(root);
        ui_strip(info);
        lv_obj_set_width(info, lv_pct(100));
        lv_obj_set_height(info, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(info, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(info, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_row(info, 4, 0);
        ui_label(info, "DESK RADIO", &ui_font_dm_11, COL_LIME);
        s_track = ui_label(info, "Slow Sunday", &ui_font_sg_22, COL_INK);
        s_artist = ui_label(info, "Lo-Fi Fruits Music", &ui_font_dm_14, COL_MUTED);
    }

    prog = lv_obj_create(root);
    ui_strip(prog);
    lv_obj_set_size(prog, 340, 4);
    lv_obj_set_style_radius(prog, 4, 0);
    lv_obj_set_style_bg_color(prog, ui_col(COL_TRACK), 0);
    lv_obj_set_style_bg_opa(prog, LV_OPA_COVER, 0);
    lv_obj_set_style_margin_top(prog, 12, 0);
    s_bar = lv_obj_create(prog);
    ui_strip(s_bar);
    lv_obj_set_size(s_bar, 170, 4);
    lv_obj_set_style_radius(s_bar, 4, 0);
    lv_obj_set_style_bg_color(s_bar, ui_col(COL_LIME), 0);
    lv_obj_set_style_bg_opa(s_bar, LV_OPA_COVER, 0);
    lv_obj_align(s_bar, LV_ALIGN_LEFT_MID, 0, 0);

    times = lv_obj_create(root);
    ui_strip(times);
    lv_obj_set_size(times, 340, 18);
    lv_obj_set_flex_flow(times, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(times, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    s_t0 = ui_label(times, "1:42", &ui_font_dm_11, 0x676B61);
    s_t1 = ui_label(times, "3:18", &ui_font_dm_11, 0x676B61);

    ctrl = lv_obj_create(root);
    ui_strip(ctrl);
    lv_obj_set_width(ctrl, lv_pct(100));
    lv_obj_set_height(ctrl, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_top(ctrl, 16, 0);
    lv_obj_set_flex_flow(ctrl, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ctrl, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(ctrl, 21, 0);
    {
        lv_obj_t *prev = ui_icon_btn(ctrl, &ui_ico_back, on_skip, (void *)(intptr_t)-1);
        lv_obj_set_size(prev, 42, 42);
        lv_obj_set_style_radius(prev, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(prev, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(prev, 0, 0);
    }

    main_btn = lv_button_create(ctrl);
    ui_strip(main_btn);
    ui_clickable(main_btn);
    lv_obj_set_size(main_btn, 60, 60);
    lv_obj_set_style_radius(main_btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(main_btn, ui_col(COL_LIME), 0);
    lv_obj_set_style_bg_opa(main_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(main_btn, lv_color_hex(0xC4E55C), LV_STATE_PRESSED);
    lv_obj_set_style_opa(main_btn, LV_OPA_COVER, LV_STATE_PRESSED);
    lv_obj_set_style_transform_scale(main_btn, 246, LV_STATE_PRESSED);
    s_play = ui_icon(main_btn, &ui_ico_play, 31, COL_LIME_INK);
    lv_obj_center(s_play);
    lv_obj_add_event_cb(main_btn, on_play, LV_EVENT_SHORT_CLICKED, NULL);
    {
        lv_obj_t *next = ui_icon_btn(ctrl, &ui_ico_chevron, on_skip, (void *)(intptr_t)1);
        lv_obj_set_size(next, 42, 42);
        lv_obj_set_style_radius(next, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(next, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(next, 0, 0);
    }

    s_seq = 0;
    poll_music();
}

static void poll_music(void)
{
    deck_obj_t pl;
    char buf[8];
    int32_t w;

    if (s_track == NULL || !deck_get_obj(s_id_player, &pl) || pl.seq == s_seq) {
        return;
    }
    s_seq = pl.seq;
    lv_label_set_text(s_track, pl.attr.player.track);
    lv_label_set_text(s_artist, pl.attr.player.artist);
    lv_image_set_src(s_play, pl.attr.player.playing ? &ui_ico_pause : &ui_ico_play);
    fmt_time(buf, sizeof(buf), pl.attr.player.pos_s);
    lv_label_set_text(s_t0, buf);
    fmt_time(buf, sizeof(buf), pl.attr.player.len_s);
    lv_label_set_text(s_t1, buf);
    if (pl.attr.player.len_s == 0) {
        w = 0;
    } else {
        w = (int32_t)((340u * pl.attr.player.pos_s) / pl.attr.player.len_s);
    }
    lv_obj_set_width(s_bar, w);
}

static void exit_music(void)
{
    s_track = NULL;
    s_artist = NULL;
    s_bar = NULL;
    s_t0 = NULL;
    s_t1 = NULL;
    s_play = NULL;
}

void scr_music_reg(void)
{
    static const ui_scr_ops_t ops = {
        .state = STATE_MUSIC,
        .on_entry = enter_music,
        .on_do = poll_music,
        .on_exit = exit_music,
    };
    ui_scr_reg(&ops);
}
