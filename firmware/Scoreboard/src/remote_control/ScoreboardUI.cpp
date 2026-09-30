#include "ScoreboardUI.h"

extern "C" {
LV_FONT_DECLARE(ui_font_score_100);
}

namespace {
    constexpr int32_t W = 410;
    constexpr int32_t H = 502;
    constexpr int32_t STATUS_H = 52;

    constexpr uint32_t C_BG = 0x000000;
    constexpr uint32_t C_FG = 0xF2F2F2;
    constexpr uint32_t C_MUTED = 0x9A9A9A;
    constexpr uint32_t C_SOFT = 0xB0B0B0;
    constexpr uint32_t C_LIGHT = 0xBDBDBD;
    constexpr uint32_t C_OUTLINE = 0x3A3A3A;
    constexpr uint32_t C_SURFACE = 0x1C1C1C;
    constexpr uint32_t C_TRACK = 0x2A2A2A;
    constexpr uint32_t C_EMPTY = 0x1E1E1E;
    constexpr uint32_t C_WARN = 0xF5A524;
    constexpr uint32_t C_CHARGE = 0x3DDC84;
    constexpr uint32_t C_LOWBAT = 0xFF4D4F;

    constexpr uint32_t TEAM_LEFT = 0x2FD06A;
    constexpr uint32_t TEAM_RIGHT = 0xFF4D4F;

    const lv_font_t *const F_SCORE = &ui_font_score_100;
    const lv_font_t *const F_HUGE = &lv_font_montserrat_48;
    const lv_font_t *const F_ICON = &lv_font_montserrat_36;
    const lv_font_t *const F_TITLE = &lv_font_montserrat_24;
    const lv_font_t *const F_BUTTON = &lv_font_montserrat_20;
    const lv_font_t *const F_MENU = &lv_font_montserrat_18;
    const lv_font_t *const F_BODY = &lv_font_montserrat_16;
    const lv_font_t *const F_SMALL = &lv_font_montserrat_14;

    enum MenuAction : uint8_t { ACT_SWAP, ACT_RESET, ACT_START };

    inline lv_color_t hex(uint32_t c) { return lv_color_hex(c); }

    lv_obj_t *box(lv_obj_t *parent) {
        lv_obj_t *o = lv_obj_create(parent);
        lv_obj_remove_style_all(o);
        lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
        return o;
    }

    lv_obj_t *text(lv_obj_t *parent, const char *txt, const lv_font_t *font, uint32_t color) {
        lv_obj_t *l = lv_label_create(parent);
        lv_label_set_text(l, txt);
        lv_obj_set_style_text_font(l, font, 0);
        lv_obj_set_style_text_color(l, hex(color), 0);
        return l;
    }

    void flex(lv_obj_t *o, lv_flex_flow_t flow, lv_flex_align_t main, lv_flex_align_t cross, int32_t gap) {
        lv_obj_set_flex_flow(o, flow);
        lv_obj_set_flex_align(o, main, cross, cross);
        lv_obj_set_style_pad_row(o, gap, 0);
        lv_obj_set_style_pad_column(o, gap, 0);
    }

    void fill(lv_obj_t *o, lv_color_t c, int32_t radius) {
        lv_obj_set_style_bg_color(o, c, 0);
        lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(o, radius, 0);
    }

    lv_obj_t *newScreen() {
        lv_obj_t *s = lv_obj_create(nullptr);
        lv_obj_remove_style_all(s);
        lv_obj_remove_flag(s, LV_OBJ_FLAG_SCROLLABLE);
        fill(s, hex(C_BG), 0);
        return s;
    }

    lv_obj_t *content(lv_obj_t *parent, bool belowStatus, int32_t gap) {
        lv_obj_t *c = box(parent);
        int32_t top = belowStatus ? STATUS_H : 0;
        lv_obj_set_pos(c, 0, top);
        lv_obj_set_size(c, W, H - top);
        flex(c, LV_FLEX_FLOW_COLUMN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, gap);
        return c;
    }

    lv_obj_t *button(lv_obj_t *parent, int32_t h, int32_t radius, lv_color_t bg) {
        lv_obj_t *b = lv_button_create(parent);
        lv_obj_remove_style_all(b);
        lv_obj_remove_flag(b, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_height(b, h);
        fill(b, bg, radius);
        lv_obj_set_style_opa(b, LV_OPA_60, LV_STATE_PRESSED);
        return b;
    }

    constexpr uint32_t SPINNER_PERIOD_MS = 1000;
    constexpr int32_t SPINNER_ARC_DEG = 90;

    void spinnerRotate(void *arc, int32_t angle) {
        lv_arc_set_rotation(static_cast<lv_obj_t *>(arc), angle);
    }

    lv_obj_t *spinner(lv_obj_t *parent, int32_t size, int32_t width) {
        lv_obj_t *s = lv_arc_create(parent);
        lv_obj_set_size(s, size, size);
        lv_obj_remove_flag(s, LV_OBJ_FLAG_CLICKABLE);
        lv_arc_set_bg_angles(s, 0, 360);
        lv_arc_set_angles(s, 0, SPINNER_ARC_DEG);

        lv_obj_set_style_pad_all(s, 0, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(s, LV_OPA_TRANSP, LV_PART_MAIN);
        lv_obj_set_style_arc_width(s, width, LV_PART_MAIN);
        lv_obj_set_style_arc_color(s, hex(C_TRACK), LV_PART_MAIN);
        lv_obj_set_style_arc_width(s, width, LV_PART_INDICATOR);
        lv_obj_set_style_arc_color(s, hex(C_FG), LV_PART_INDICATOR);
        lv_obj_set_style_arc_rounded(s, true, LV_PART_INDICATOR);
        lv_obj_set_style_bg_opa(s, LV_OPA_TRANSP, LV_PART_KNOB);
        lv_obj_set_style_pad_all(s, 0, LV_PART_KNOB);

        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, s);
        lv_anim_set_exec_cb(&a, spinnerRotate);
        lv_anim_set_values(&a, 270, 270 + 360);
        lv_anim_set_duration(&a, SPINNER_PERIOD_MS);
        lv_anim_set_path_cb(&a, lv_anim_path_linear);
        lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
        lv_anim_start(&a);
        return s;
    }

    lv_obj_t *overlay(int32_t padHor) {
        lv_obj_t *o = box(lv_layer_top());
        lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_pos(o, 0, STATUS_H);
        lv_obj_set_size(o, W, H - STATUS_H);
        lv_obj_set_style_bg_color(o, hex(C_BG), 0);
        lv_obj_set_style_bg_opa(o, LV_OPA_90, 0);
        lv_obj_set_style_pad_hor(o, padHor, 0);
        lv_obj_set_style_pad_bottom(o, 44, 0);
        flex(o, LV_FLEX_FLOW_COLUMN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, 22);
        lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
        return o;
    }

    lv_obj_t *textBlock(lv_obj_t *parent, int32_t gap) {
        lv_obj_t *t = box(parent);
        lv_obj_set_size(t, lv_pct(100), LV_SIZE_CONTENT);
        flex(t, LV_FLEX_FLOW_COLUMN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, gap);
        return t;
    }

    lv_obj_t *wrapText(lv_obj_t *parent, const char *txt, const lv_font_t *font, uint32_t color) {
        lv_obj_t *l = text(parent, txt, font, color);
        lv_obj_set_width(l, lv_pct(100));
        lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
        return l;
    }

    void setVisible(lv_obj_t *o, bool visible) {
        if (!o) return;
        if (visible) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
    }
}

void ScoreboardUI::begin() {
    color_[0] = hex(TEAM_LEFT);
    color_[1] = hex(TEAM_RIGHT);

    buildLoadingOverlay();
    buildPowerOverlay();
    buildStatusBar();
    applyBattery();
    applyConnection();
}

void ScoreboardUI::buildStatusBar() {
    status_ = box(lv_layer_top());
    lv_obj_set_size(status_, W, STATUS_H);
    lv_obj_set_style_pad_top(status_, 16, 0);
    lv_obj_set_style_pad_hor(status_, 36, 0);
    flex(status_, LV_FLEX_FLOW_ROW, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, 0);

    linkOk_ = box(status_);
    lv_obj_set_size(linkOk_, LV_SIZE_CONTENT, 18);
    flex(linkOk_, LV_FLEX_FLOW_ROW, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, 3);
    for (int i = 0; i < 4; i++) {
        bar_[i] = box(linkOk_);
        lv_obj_set_size(bar_[i], 4, 6 + i * 4);
        fill(bar_[i], hex(C_FG), 1);
    }

    linkOff_ = box(status_);
    lv_obj_set_size(linkOff_, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    flex(linkOff_, LV_FLEX_FLOW_ROW, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, 8);
    lv_obj_t *wifi = box(linkOff_);
    lv_obj_set_size(wifi, 22, 20);
    lv_obj_center(text(wifi, LV_SYMBOL_WIFI, F_BODY, C_WARN));
    static lv_point_precise_t slash[2] = {{2, 2}, {20, 18}};
    lv_obj_t *ln = lv_line_create(wifi);
    lv_line_set_points(ln, slash, 2);
    lv_obj_set_style_line_width(ln, 2, 0);
    lv_obj_set_style_line_color(ln, hex(C_WARN), 0);
    lv_obj_set_style_line_rounded(ln, true, 0);
    text(linkOff_, "No connection", F_SMALL, C_WARN);

    lv_obj_t *right = box(status_);
    lv_obj_set_size(right, LV_SIZE_CONTENT, LV_SIZE_CONTENT);

    flex(right, LV_FLEX_FLOW_ROW, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, 8);
    battBolt_ = text(right, LV_SYMBOL_CHARGE, F_BODY, C_FG);
    battPct_ = text(right, "--%", F_SMALL, C_FG);

    lv_obj_t *batt = box(right);
    lv_obj_set_size(batt, 30, 16);
    lv_obj_t *shell = box(batt);
    lv_obj_set_size(shell, 26, 16);
    lv_obj_set_style_border_width(shell, 2, 0);
    lv_obj_set_style_border_color(shell, hex(C_FG), 0);
    lv_obj_set_style_radius(shell, 4, 0);
    lv_obj_t *nub = box(batt);
    lv_obj_set_pos(nub, 27, 5);
    lv_obj_set_size(nub, 3, 6);
    fill(nub, hex(C_FG), 1);
    battFill_ = box(batt);
    lv_obj_set_pos(battFill_, 4, 4);
    lv_obj_set_size(battFill_, 18, 8);
    fill(battFill_, hex(C_FG), 1);
}

void ScoreboardUI::buildLoadingOverlay() {
    loading_ = overlay(32);
    spinner(loading_, 84, 8);
    lv_obj_t *t = textBlock(loading_, 8);
    loadingTitle_ = wrapText(t, "", F_TITLE, C_FG);
    loadingSub_ = wrapText(t, "", F_BODY, C_MUTED);
}

void ScoreboardUI::buildPowerOverlay() {
    power_ = overlay(60);

    lv_obj_t *icon = box(power_);
    lv_obj_set_size(icon, 76, 76);
    fill(icon, hex(C_SURFACE), LV_RADIUS_CIRCLE);
    lv_obj_center(text(icon, LV_SYMBOL_POWER, F_ICON, C_FG));

    lv_obj_t *t = textBlock(power_, 6);
    text(t, "Hold to power off", F_TITLE, C_FG);
    text(t, "Release to cancel", F_BODY, C_MUTED);

    lv_obj_t *prog = box(power_);
    lv_obj_set_size(prog, lv_pct(100), LV_SIZE_CONTENT);
    flex(prog, LV_FLEX_FLOW_COLUMN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, 8);

    powerBar_ = lv_bar_create(prog);
    lv_obj_remove_style_all(powerBar_);
    lv_obj_set_size(powerBar_, lv_pct(100), 14);
    lv_bar_set_range(powerBar_, 0, 100);
    fill(powerBar_, hex(C_TRACK), 7);
    lv_obj_set_style_bg_color(powerBar_, hex(C_FG), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(powerBar_, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(powerBar_, 7, LV_PART_INDICATOR);

    powerLeft_ = text(prog, "", F_SMALL, C_LIGHT);
}

void ScoreboardUI::showLoading(const char *title, const char *subtitle) {
    if (!loading_ || screen_ == Screen::Charging) return;
    lv_label_set_text(loadingTitle_, title ? title : "");
    lv_label_set_text(loadingSub_, subtitle ? subtitle : "");
    setVisible(loadingSub_, subtitle && *subtitle);
    setVisible(loading_, true);
}

void ScoreboardUI::hideLoading() { setVisible(loading_, false); }

bool ScoreboardUI::loadingVisible() const {
    return loading_ && !lv_obj_has_flag(loading_, LV_OBJ_FLAG_HIDDEN);
}

void ScoreboardUI::showPowerOff(uint8_t progressPercent, uint32_t remainingMs) {
    if (!power_) return;
    if (progressPercent > 100) progressPercent = 100;
    lv_bar_set_value(powerBar_, progressPercent, LV_ANIM_OFF);
    lv_label_set_text_fmt(powerLeft_, "%lu s left", (unsigned long) ((remainingMs + 999) / 1000));
    setVisible(power_, true);
    lv_obj_move_foreground(power_);
    lv_obj_move_foreground(status_);
}

void ScoreboardUI::hidePowerOff() { setVisible(power_, false); }

bool ScoreboardUI::powerOffVisible() const {
    return power_ && !lv_obj_has_flag(power_, LV_OBJ_FLAG_HIDDEN);
}

void ScoreboardUI::resetScreenWidgets() {
    if (charge_.blinkTimer) lv_timer_delete(charge_.blinkTimer);
    game_ = {};
    menu_ = {};
    charge_ = {};
}

void ScoreboardUI::loadScreen(lv_obj_t *scr, Screen id, bool statusBar) {
    screen_ = id;
    setVisible(status_, statusBar);
    lv_screen_load_anim(scr, LV_SCR_LOAD_ANIM_NONE, 0, 0, true);
}

void ScoreboardUI::showConnecting() {
    if (screen_ == Screen::Connecting) return;
    resetScreenWidgets();
    loadScreen(buildConnecting(), Screen::Connecting, true);
}

void ScoreboardUI::showMenu() {
    if (screen_ == Screen::Menu) return;
    resetScreenWidgets();
    loadScreen(buildMenu(), Screen::Menu, true);
    applyColors();
    applyScore();
}

void ScoreboardUI::showGame(bool editMode) {
    edit_ = editMode;
    if (screen_ != Screen::Game) {
        resetScreenWidgets();
        loadScreen(buildGame(), Screen::Game, true);
        applyColors();
        applyScore();
    }
    applyEditVisibility();
}

void ScoreboardUI::showCharging() {
    hideLoading();
    hidePowerOff();
    if (screen_ == Screen::Charging) return;
    resetScreenWidgets();
    loadScreen(buildCharging(), Screen::Charging, false);
    applyBattery();
}

lv_obj_t *ScoreboardUI::buildConnecting() {
    lv_obj_t *scr = newScreen();
    lv_obj_t *c = content(scr, true, 26);
    lv_obj_set_style_pad_hor(c, 30, 0);
    lv_obj_set_style_pad_bottom(c, 44, 0);

    lv_obj_t *sp = spinner(c, 132, 6);
    lv_obj_center(text(sp, LV_SYMBOL_WIFI, F_HUGE, C_FG));

    lv_obj_t *t = textBlock(c, 12);
    wrapText(t, "Connecting to scoreboard...", &lv_font_montserrat_22, C_FG);
    lv_obj_t *hint = wrapText(t, "Make sure the scoreboard is turned on and its Wi-Fi is enabled.", F_BODY, C_SOFT);
    lv_obj_set_style_pad_hor(hint, 14, 0);
    lv_obj_set_style_text_line_space(hint, 6, 0);
    return scr;
}

lv_obj_t *ScoreboardUI::menuButton(lv_obj_t *parent, const char *symbol, const char *label, uint8_t action) {
    lv_obj_t *b = button(parent, 52, 16, hex(C_SURFACE));
    lv_obj_set_width(b, lv_pct(100));
    lv_obj_set_style_pad_left(b, 18, 0);
    flex(b, LV_FLEX_FLOW_ROW, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, 14);
    text(b, symbol, F_BUTTON, C_FG);
    text(b, label, F_MENU, C_FG);
    lv_obj_set_user_data(b, (void *) (uintptr_t) action);
    lv_obj_add_event_cb(b, menuButtonEvent, LV_EVENT_CLICKED, this);
    return b;
}

lv_obj_t *ScoreboardUI::buildMenu() {
    lv_obj_t *scr = newScreen();
    lv_obj_t *c = content(scr, true, 10);
    lv_obj_set_flex_align(c, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_top(c, 12, 0);
    lv_obj_set_style_pad_hor(c, 28, 0);
    lv_obj_set_style_pad_bottom(c, 30, 0);

    lv_obj_t *pills = box(c);
    lv_obj_set_size(pills, lv_pct(100), 54);
    flex(pills, LV_FLEX_FLOW_ROW, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, 8);
    for (int t = 0; t < 2; t++) {
        menu_.pill[t] = box(pills);
        lv_obj_set_size(menu_.pill[t], 0, 54);
        lv_obj_set_flex_grow(menu_.pill[t], 1);
        fill(menu_.pill[t], color_[t], 16);
        menu_.score[t] = text(menu_.pill[t], "0", F_TITLE, C_BG);
        lv_obj_center(menu_.score[t]);
    }

    menuButton(c, LV_SYMBOL_SHUFFLE, "Switch sides", ACT_SWAP);
    menuButton(c, LV_SYMBOL_REFRESH, "Reset score", ACT_RESET);

    lv_obj_t *spacer = box(c);
    lv_obj_set_size(spacer, 1, 0);
    lv_obj_set_flex_grow(spacer, 1);

    lv_obj_t *start = button(c, 62, 20, hex(C_FG));
    lv_obj_set_width(start, lv_pct(100));
    flex(start, LV_FLEX_FLOW_ROW, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, 12);
    text(start, LV_SYMBOL_PLAY, F_BUTTON, C_BG);
    text(start, "Start game", F_BUTTON, C_BG);
    lv_obj_set_user_data(start, (void *) (uintptr_t) ACT_START);
    lv_obj_add_event_cb(start, menuButtonEvent, LV_EVENT_CLICKED, this);
    return scr;
}

lv_obj_t *ScoreboardUI::buildGame() {
    lv_obj_t *scr = newScreen();
    lv_obj_t *c = content(scr, true, 0);
    lv_obj_set_style_pad_hor(c, 22, 0);
    lv_obj_set_style_pad_bottom(c, 36, 0);

    lv_obj_t *row = box(c);
    lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
    flex(row, LV_FLEX_FLOW_ROW, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, 16);

    for (int t = 0; t < 2; t++) {
        lv_obj_t *col = box(row);
        lv_obj_set_size(col, 0, LV_SIZE_CONTENT);
        lv_obj_set_flex_grow(col, 1);
        flex(col, LV_FLEX_FLOW_COLUMN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, 10);

        game_.plus[t] = button(col, 80, 22, color_[t]);
        lv_obj_set_width(game_.plus[t], lv_pct(100));
        lv_obj_center(text(game_.plus[t], LV_SYMBOL_PLUS, F_HUGE, C_BG));
        lv_obj_set_user_data(game_.plus[t], (void *) (uintptr_t) ((t << 1) | 1));
        lv_obj_add_event_cb(game_.plus[t], scoreButtonEvent, LV_EVENT_CLICKED, this);

        game_.score[t] = text(col, "0", F_SCORE, C_FG);

        game_.minus[t] = button(col, 80, 22, hex(C_BG));
        lv_obj_set_width(game_.minus[t], lv_pct(100));
        lv_obj_set_style_bg_opa(game_.minus[t], LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(game_.minus[t], 3, 0);
        game_.minusIcon[t] = text(game_.minus[t], LV_SYMBOL_MINUS, F_HUGE, C_FG);
        lv_obj_center(game_.minusIcon[t]);
        lv_obj_set_user_data(game_.minus[t], (void *) (uintptr_t) (t << 1));
        lv_obj_add_event_cb(game_.minus[t], scoreButtonEvent, LV_EVENT_CLICKED, this);
    }

    game_.hint = text(scr, "Hold the button to edit score", F_SMALL, C_MUTED);
    lv_obj_align(game_.hint, LV_ALIGN_BOTTOM_MID, 0, -40);
    return scr;
}

void ScoreboardUI::setEditMode(bool on) {
    edit_ = on;
    applyEditVisibility();
}

void ScoreboardUI::applyEditVisibility() {
    if (!game_.hint) return;
    for (int t = 0; t < 2; t++) {
        lv_obj_t *btns[2] = {game_.plus[t], game_.minus[t]};
        for (lv_obj_t *b: btns) {
            lv_obj_set_style_opa(b, edit_ ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
            if (edit_) lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
            else lv_obj_remove_flag(b, LV_OBJ_FLAG_CLICKABLE);
        }
    }
    setVisible(game_.hint, !edit_);
}

lv_obj_t *ScoreboardUI::buildCharging() {
    lv_obj_t *scr = newScreen();
    lv_obj_t *c = content(scr, false, 22);

    lv_obj_t *batt = box(c);
    lv_obj_set_size(batt, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    flex(batt, LV_FLEX_FLOW_COLUMN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, 0);

    lv_obj_t *cap = box(batt);
    lv_obj_set_size(cap, 44, 12);
    fill(cap, hex(C_FG), 4);

    lv_obj_t *body = box(batt);
    lv_obj_set_size(body, 118, 206);
    lv_obj_set_style_border_width(body, 5, 0);
    lv_obj_set_style_border_color(body, hex(C_FG), 0);
    lv_obj_set_style_radius(body, 22, 0);
    lv_obj_set_style_pad_all(body, 10, 0);
    flex(body, LV_FLEX_FLOW_COLUMN_REVERSE, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, 8);
    for (int i = 0; i < 5; i++) {
        charge_.block[i] = box(body);
        lv_obj_set_size(charge_.block[i], lv_pct(100), 30);
        fill(charge_.block[i], hex(C_EMPTY), 7);
    }

    lv_obj_t *t = box(c);
    lv_obj_set_size(t, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    flex(t, LV_FLEX_FLOW_COLUMN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, 6);
    charge_.pct = text(t, "--%", F_HUGE, C_FG);

    lv_obj_t *row = box(t);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    flex(row, LV_FLEX_FLOW_ROW, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, 6);
    text(row, LV_SYMBOL_CHARGE, F_BODY, C_CHARGE);
    text(row, "Charging", F_BODY, C_SOFT);

    charge_.blinkTimer = lv_timer_create(blinkTimerCb, 600, this);
    return scr;
}

void ScoreboardUI::blinkTimerCb(lv_timer_t *t) {
    auto *self = static_cast<ScoreboardUI *>(lv_timer_get_user_data(t));
    if (!self || !self->charge_.blinkObj) return;
    self->charge_.blinkOn = !self->charge_.blinkOn;
    lv_obj_set_style_bg_opa(self->charge_.blinkObj, self->charge_.blinkOn ? LV_OPA_COVER : LV_OPA_30, 0);
}

void ScoreboardUI::setScore(uint16_t left, uint16_t right) {
    score_[0] = left;
    score_[1] = right;
    applyScore();
}

void ScoreboardUI::setTeamColors(uint32_t leftHex, uint32_t rightHex) {
    setTeamColors(hex(leftHex), hex(rightHex));
}

void ScoreboardUI::setTeamColors(lv_color_t left, lv_color_t right) {
    color_[0] = left;
    color_[1] = right;
    applyColors();
}

void ScoreboardUI::setBattery(uint8_t percent, bool charging) {
    battery_ = percent > 100 ? 100 : percent;
    charging_ = charging;
    applyBattery();
}

void ScoreboardUI::setConnection(bool connected, uint8_t bars) {
    connected_ = connected;
    bars_ = bars > 4 ? 4 : bars;
    applyConnection();
}

void ScoreboardUI::applyScore() {
    for (int t = 0; t < 2; t++) {
        if (game_.score[t]) lv_label_set_text_fmt(game_.score[t], "%u", (unsigned) score_[t]);
        if (menu_.score[t]) lv_label_set_text_fmt(menu_.score[t], "%u", (unsigned) score_[t]);
    }
}

void ScoreboardUI::applyColors() {
    for (int t = 0; t < 2; t++) {
        if (game_.score[t]) {
            lv_obj_set_style_text_color(game_.score[t], color_[t], 0);
            lv_obj_set_style_bg_color(game_.plus[t], color_[t], 0);
            lv_obj_set_style_border_color(game_.minus[t], color_[t], 0);
            lv_obj_set_style_text_color(game_.minusIcon[t], color_[t], 0);
        }
        if (menu_.pill[t]) lv_obj_set_style_bg_color(menu_.pill[t], color_[t], 0);
    }
}

void ScoreboardUI::applyBattery() {
    if (battPct_) {
        lv_label_set_text_fmt(battPct_, "%u%%", (unsigned) battery_);
        int32_t w = (18 * battery_ + 50) / 100;
        lv_obj_set_width(battFill_, w < 1 ? 1 : w);
        bool low = battery_ <= 15 && !charging_;
        lv_obj_set_style_bg_color(battFill_, hex(low ? C_LOWBAT : C_FG), 0);
        setVisible(battBolt_, charging_);
    }

    if (charge_.pct) {
        lv_label_set_text_fmt(charge_.pct, "%u%%", (unsigned) battery_);
        int full = battery_ / 20;
        charge_.blinkObj = nullptr;
        for (int i = 0; i < 5; i++) {
            if (i < full) {
                fill(charge_.block[i], hex(C_CHARGE), 7);
            } else if (i == full && charging_) {
                fill(charge_.block[i], hex(C_CHARGE), 7);
                lv_obj_set_style_bg_opa(charge_.block[i], LV_OPA_30, 0);
                charge_.blinkObj = charge_.block[i];
            } else {
                fill(charge_.block[i], hex(C_EMPTY), 7);
            }
        }
    }
}

void ScoreboardUI::applyConnection() {
    if (!linkOk_) return;
    setVisible(linkOk_, connected_);
    setVisible(linkOff_, !connected_);
    for (int i = 0; i < 4; i++)
        lv_obj_set_style_bg_color(bar_[i], hex(i < bars_ ? C_FG : C_OUTLINE), 0);
}

void ScoreboardUI::scoreButtonEvent(lv_event_t *e) {
    auto *self = static_cast<ScoreboardUI *>(lv_event_get_user_data(e));
    lv_obj_t *btn = static_cast<lv_obj_t *>(lv_event_get_target(e));
    uintptr_t code = (uintptr_t) lv_obj_get_user_data(btn);
    if (!self || !self->edit_) return;
    Team team = static_cast<Team>(code >> 1);
    const TeamCallback &cb = (code & 1) ? self->onPlus_ : self->onMinus_;
    if (cb) cb(team);
}

void ScoreboardUI::menuButtonEvent(lv_event_t *e) {
    auto *self = static_cast<ScoreboardUI *>(lv_event_get_user_data(e));
    lv_obj_t *btn = static_cast<lv_obj_t *>(lv_event_get_target(e));
    if (!self) return;
    switch ((uintptr_t) lv_obj_get_user_data(btn)) {
        case ACT_SWAP: if (self->onSwap_) self->onSwap_();
            break;
        case ACT_RESET: if (self->onReset_) self->onReset_();
            break;
        case ACT_START: if (self->onStart_) self->onStart_();
            break;
    }
}
