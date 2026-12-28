#include "ui.h"
#include "layout.h"
#include "lvgl.h"
#include <time.h>

/* All widgets live for the lifetime of one screen, on the LVGL thread. */
enum {
    BG = 0x0d1826, CARD = 0x192a3c, INK = 0xf3f7fa, MUTED = 0xa2b8c9,
    MINT = 0x59e4bc, SKY = 0x8bc4ff, ROSE = 0xff9a94, AMBER = 0xffcf7a
};
typedef struct { lv_obj_t *box, *title, *icon; } Button;
static struct {
    App *model;
    lv_obj_t *clock, *call, *door, *lock, *photo, *no_signal;
    Button answer, end, unlock;
    lv_image_dsc_t descriptor;
} ui;

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h, int r, unsigned color)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(o, w, h);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_radius(o, r, 0);
    return o;
}

static lv_obj_t *label(lv_obj_t *parent, const char *s, unsigned color,
                       lv_align_t align, int dx, int dy, const lv_font_t *font)
{
    lv_obj_t *o = lv_label_create(parent);
    lv_obj_set_style_text_font(o, font, 0);
    lv_obj_set_style_text_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_base_dir(o, LV_BASE_DIR_AUTO, 0);
    lv_label_set_text(o, s);
    lv_obj_align(o, align, dx, dy);
    return o;
}

static lv_obj_t *status_row(lv_obj_t *panel, int y, const char *name, const char *symbol)
{
    lv_obj_t *circle = box(panel, 192, y+23, 44, 44, 22, 0x243b51);
    label(circle, symbol, SKY, LV_ALIGN_CENTER, 0, 0, &lv_font_montserrat_20);
    label(panel, name, MUTED, LV_ALIGN_TOP_RIGHT, -80, y+18, LV_FONT_DEFAULT);
    return label(panel, "", INK, LV_ALIGN_TOP_RIGHT, -80, y+49, LV_FONT_DEFAULT);
}

static void clicked(lv_event_t *event)
{
    const Command *cmd = lv_event_get_user_data(event);
    app_command(ui.model, *cmd, lv_tick_get());
}

static Button action(lv_obj_t *parent, int x, int w, unsigned bg, unsigned fg,
                     const char *text, const char *icon, Command *cmd)
{
    Button b;
    b.box = lv_button_create(parent);
    lv_obj_remove_style_all(b.box);
    lv_obj_set_size(b.box, w, 74);
    lv_obj_set_pos(b.box, x, 382);
    lv_obj_set_style_radius(b.box, 16, 0);
    lv_obj_set_style_bg_opa(b.box, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(b.box, lv_color_hex(bg), 0);
    lv_obj_set_style_bg_color(b.box, lv_color_darken(lv_color_hex(bg), LV_OPA_30), LV_STATE_PRESSED);
    lv_obj_set_style_opa(b.box, LV_OPA_50, LV_STATE_DISABLED);
    b.title = label(b.box, text, fg, LV_ALIGN_CENTER, -16, 0, LV_FONT_DEFAULT);
    b.icon = label(b.box, icon, fg, LV_ALIGN_CENTER, 59, 0, &lv_font_montserrat_20);
    lv_obj_add_event_cb(b.box, clicked, LV_EVENT_CLICKED, cmd);
    return b;
}

void ui_create(App *model, const char *mode, const Frame *buffer)
{
    static Command commands[] = { CMD_END, CMD_ANSWER, CMD_UNLOCK };
    ui.model = model;
    lv_obj_t *screen = lv_screen_active();
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_base_dir(screen, LV_BASE_DIR_LTR, 0);
    lv_obj_set_style_bg_color(screen, lv_color_hex(BG), 0);
    lv_obj_t *panel = box(screen, 0, 0, PANEL_W, PANEL_H, 0, BG);

    ui.clock = label(panel, "--:--", INK, LV_ALIGN_TOP_LEFT, 24, 24, &lv_font_montserrat_28);
    lv_obj_t *tag = box(panel, 134, 23, 132, 34, 17, 0x153b3e);
    label(tag, mode, MINT, LV_ALIGN_CENTER, 0, 0, LV_FONT_DEFAULT);
    label(panel, "آیفون تصویری", INK, LV_ALIGN_TOP_RIGHT, -86, 14, LV_FONT_DEFAULT);
    label(panel, "ورودی اصلی", MUTED, LV_ALIGN_TOP_RIGHT, -86, 43, LV_FONT_DEFAULT);
    lv_obj_t *home = box(panel, 728, 16, 48, 48, 15, 0x20384f);
    label(home, LV_SYMBOL_HOME, SKY, LV_ALIGN_CENTER, 0, 0, &lv_font_montserrat_20);

    lv_obj_t *view = box(panel, 24, 88, PREVIEW_W, PREVIEW_H, 16, CARD);
    lv_obj_set_style_clip_corner(view, true, 0);
    ui.no_signal = label(view, "تصویر دوربین در دسترس نیست", MUTED, LV_ALIGN_CENTER, 0, 0, LV_FONT_DEFAULT);
    ui.descriptor = (lv_image_dsc_t){
        .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,
                    .w = PREVIEW_W, .h = PREVIEW_H, .stride = PREVIEW_W * 2 },
        .data_size = sizeof(*buffer), .data = (const uint8_t *)buffer
    };
    ui.photo = lv_image_create(view);
    lv_image_set_src(ui.photo, &ui.descriptor);
    lv_obj_add_flag(ui.photo, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *status = box(panel, 520, 88, 256, 270, 16, CARD);
    box(status, 20, 89, 216, 1, 0, 0x2d4256);
    box(status, 20, 179, 216, 1, 0, 0x2d4256);
    ui.call = status_row(status, 0, "وضعیت تماس", LV_SYMBOL_CALL);
    ui.door = status_row(status, 90, "حسگر در", LV_SYMBOL_EYE_OPEN);
    ui.lock = status_row(status, 180, "قفل برقی", LV_SYMBOL_CHARGE);

    ui.end = action(panel, 24, 232, 0x64313d, 0xffd0ca, "پایان تماس", LV_SYMBOL_CLOSE, &commands[0]);
    ui.answer = action(panel, 272, 232, 0x17564c, 0x99ffe0, "پاسخ", LV_SYMBOL_CALL, &commands[1]);
    ui.unlock = action(panel, 520, 256, MINT, 0x0a3230, "باز کردن در", LV_SYMBOL_RIGHT, &commands[2]);
}

static void paint(lv_obj_t *field, const char *text, unsigned color)
{
    lv_label_set_text(field, text);
    lv_obj_set_style_text_color(field, lv_color_hex(color), 0);
}

static void refresh_clock(uint32_t now)
{
    static uint32_t last;
    static bool started;
    if (started && now - last < 1000) return;
    started = true;
    last = now;
    char digits[8];
    time_t wall = time(NULL);
    struct tm tm;
    if (localtime_r(&wall, &tm) && strftime(digits, sizeof(digits), "%H:%M", &tm))
        lv_label_set_text(ui.clock, digits);
}

void ui_render(uint32_t now, FrameStatus camera)
{
    static int old_call = -1, old_door = -1, old_lock = -1;
    const App *a = ui.model;
    refresh_clock(now);
    if (camera != FRAME_UNCHANGED) {
        lv_obj_set_flag(ui.photo, LV_OBJ_FLAG_HIDDEN, camera == FRAME_OFFLINE);
        lv_obj_set_flag(ui.no_signal, LV_OBJ_FLAG_HIDDEN, camera == FRAME_NEW);
        if (camera == FRAME_NEW) lv_obj_invalidate(ui.photo);
    }
    int call = (int)a->call + (a->audio_error ? 3 : 0);
    if (call != old_call) {
        old_call = call;
        if (a->audio_error) paint(ui.call, a->call == RINGING ? "زنگ بدون صدا" : "خطای صدا", ROSE);
        else if (a->call == RINGING) paint(ui.call, "زنگ ورودی", AMBER);
        else if (a->call == TALKING) paint(ui.call, "در حال مکالمه", MINT);
        else paint(ui.call, "آماده", INK);
        lv_obj_set_state(ui.answer.box, LV_STATE_DISABLED, a->call != RINGING);
        lv_obj_set_state(ui.end.box, LV_STATE_DISABLED, a->call == IDLE);
        lv_label_set_text(ui.end.title, a->call == RINGING ? "رد تماس" : "پایان تماس");
    }
    if ((int)a->door != old_door) {
        old_door = (int)a->door;
        if (a->door == DOOR_UNKNOWN) paint(ui.door, "نامشخص", AMBER);
        else if (a->door == DOOR_OPEN) paint(ui.door, "در باز است", MINT);
        else paint(ui.door, "در بسته است", INK);
    }
    bool busy = app_pulse_busy(a, now);
    int lock = busy ? 3 : (int)a->lock;
    if (lock != old_lock) {
        old_lock = lock;
        if (a->lock == LOCK_FAILED) paint(ui.lock, "خطای فرمان", ROSE);
        else if (a->lock == LOCK_ACCEPTED) paint(ui.lock, "فرمان پذیرفته شد", MINT);
        else paint(ui.lock, "بدون فرمان", INK);
        lv_obj_set_state(ui.unlock.box, LV_STATE_DISABLED, busy);
        lv_label_set_text(ui.unlock.title, busy ? "ارسال شد" : "باز کردن در");
    }
}
