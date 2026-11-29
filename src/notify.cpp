#include "notify.h"
#include "config.h"
#include "pins.h"
#include "rtc.h"
#include "text_util.h"
#include <Preferences.h>
#include <lvgl.h>

LV_FONT_DECLARE(font_latin_14);
LV_FONT_DECLARE(font_latin_16);

static constexpr uint32_t POPUP_TIMEOUT_MS = 10000;
static constexpr char SEP = '\x1F'; // never part of sanitized text

struct Note
{
    uint32_t seq = 0;
    String time;
    String app;
    String title;
    String message;
};

static Note notes[NOTIFY_MAX];
static uint32_t nextSeq = 1;
static Preferences prefs;

static lv_obj_t* popup = nullptr;
static lv_timer_t* closeTimer = nullptr;
static lv_obj_t* listScreen = nullptr;
static lv_obj_t* returnScreen = nullptr;

// ---------- Storage ----------

static String slotKey(int i)
{
    return "n" + String(i);
}

static void saveSlot(int i)
{
    const Note& n = notes[i];
    if (n.seq == 0)
    {
        prefs.remove(slotKey(i).c_str());
        return;
    }
    String s = String(n.seq) + SEP + n.time + SEP + n.app + SEP + n.title + SEP + n.message;
    prefs.putString(slotKey(i).c_str(), s);
}

static void loadSlot(int i)
{
    const String key = slotKey(i);
    if (!prefs.isKey(key.c_str()))
    {
        return;
    }
    const String s = prefs.getString(key.c_str());
    String parts[5];
    int start = 0;
    for (int p = 0; p < 5; p++)
    {
        int end = (p < 4) ? s.indexOf(SEP, start) : s.length();
        if (end < 0)
        {
            return;
        }
        parts[p] = s.substring(start, end);
        start = end + 1;
    }
    notes[i].seq = parts[0].toInt();
    notes[i].time = parts[1];
    notes[i].app = parts[2];
    notes[i].title = parts[3];
    notes[i].message = parts[4];
}

// Slot indices of all stored notes, newest first
static int sortedSlots(int* out)
{
    int n = 0;
    for (int i = 0; i < NOTIFY_MAX; i++)
    {
        if (notes[i].seq)
        {
            out[n++] = i;
        }
    }
    for (int a = 1; a < n; a++)
    {
        for (int b = a; b > 0 && notes[out[b]].seq > notes[out[b - 1]].seq; b--)
        {
            int t = out[b];
            out[b] = out[b - 1];
            out[b - 1] = t;
        }
    }
    return n;
}

static int slotOfSeq(uint32_t seq)
{
    for (int i = 0; i < NOTIFY_MAX; i++)
    {
        if (notes[i].seq == seq)
        {
            return i;
        }
    }
    return -1;
}

// ---------- Popup ----------

static void closePopup()
{
    if (closeTimer)
    {
        lv_timer_delete(closeTimer);
        closeTimer = nullptr;
    }
    if (popup)
    {
        lv_obj_delete_async(popup); // may be called from the popup's own click event
        popup = nullptr;
    }
}

static void onTimeout(lv_timer_t*)
{
    closeTimer = nullptr; // one-shot timer, LVGL deletes it itself
    closePopup();
}

static void onPopupTap(lv_event_t*)
{
    closePopup();
}

static lv_obj_t* addLabel(lv_obj_t* parent, const String& text, const lv_font_t* font,
                          uint32_t color, bool oneLine = false)
{
    lv_obj_t* l = lv_label_create(parent);
    lv_label_set_text(l, text.c_str());
    lv_obj_set_width(l, lv_pct(100));
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    if (oneLine)
    {
        lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
        lv_obj_set_height(l, font->line_height);
    }
    else
    {
        lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    }
    return l;
}

static void showPopup(const Note& n)
{
    closePopup();

    popup = lv_obj_create(lv_layer_top());
    lv_obj_set_size(popup, LCD_WIDTH - 20, LCD_HEIGHT - 40);
    lv_obj_center(popup);
    lv_obj_set_style_bg_color(popup, lv_color_hex(0x1E1E1E), 0);
    lv_obj_set_style_border_color(popup, lv_color_hex(0x2196F3), 0);
    lv_obj_set_style_border_width(popup, 2, 0);
    lv_obj_set_style_radius(popup, 24, 0);
    lv_obj_set_style_pad_all(popup, 16, 0);
    lv_obj_set_flex_flow(popup, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(popup, 6, 0);
    lv_obj_remove_flag(popup, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(popup, onPopupTap, LV_EVENT_CLICKED, nullptr);

    addLabel(popup, n.app + "  " + n.time, &font_latin_14, 0x2196F3);
    addLabel(popup, n.title, &font_latin_16, 0xFFFFFF);
    addLabel(popup, n.message, &font_latin_14, 0xBDBDBD);

    closeTimer = lv_timer_create(onTimeout, POPUP_TIMEOUT_MS, nullptr);
    lv_timer_set_repeat_count(closeTimer, 1);
}

// ---------- List ----------

static void buildList(void* = nullptr);

static void onBack(lv_event_t*)
{
    lv_indev_wait_release(lv_indev_active());
    lv_screen_load(returnScreen);
}

static void onRowTap(lv_event_t* e)
{
    int slot = slotOfSeq((uint32_t)(uintptr_t)lv_event_get_user_data(e));
    if (slot >= 0)
    {
        showPopup(notes[slot]);
    }
}

static void onDelete(lv_event_t* e)
{
    int slot = slotOfSeq((uint32_t)(uintptr_t)lv_event_get_user_data(e));
    if (slot >= 0)
    {
        notes[slot] = Note();
        saveSlot(slot);
    }
    lv_async_call(buildList, nullptr); // rebuilding deletes the button of this event
}

static void onClearAll(lv_event_t*)
{
    for (int i = 0; i < NOTIFY_MAX; i++)
    {
        if (notes[i].seq)
        {
            notes[i] = Note();
            saveSlot(i);
        }
    }
    lv_async_call(buildList, nullptr);
}

static lv_obj_t* addButton(lv_obj_t* parent, const char* text, lv_event_cb_t cb, void* data)
{
    lv_obj_t* btn = lv_button_create(parent);
    lv_obj_set_height(btn, 52);
    lv_obj_set_ext_click_area(btn, 6);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, data);
    lv_obj_t* l = lv_label_create(btn);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_20, 0);
    lv_obj_center(l);
    return btn;
}

static void addRow(const Note& n)
{
    void* seq = (void*)(uintptr_t)n.seq;

    lv_obj_t* row = lv_obj_create(listScreen);
    lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(row, lv_color_hex(0x1E1E1E), 0);
    lv_obj_set_style_border_width(row, 0, 0);
    lv_obj_set_style_radius(row, 12, 0);
    lv_obj_set_style_pad_all(row, 8, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(row, onRowTap, LV_EVENT_CLICKED, seq);

    lv_obj_t* text = lv_obj_create(row);
    lv_obj_remove_style_all(text);
    lv_obj_set_height(text, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(text, 1);
    lv_obj_set_flex_flow(text, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(text, LV_OBJ_FLAG_CLICKABLE);
    addLabel(text, n.app + "  " + n.time, &font_latin_14, 0x2196F3, true);
    addLabel(text, n.title, &font_latin_16, 0xFFFFFF, true);
    addLabel(text, n.message, &font_latin_14, 0xBDBDBD, true);

    lv_obj_t* del = addButton(row, LV_SYMBOL_CLOSE, onDelete, seq);
    lv_obj_set_size(del, 52, 52);
    lv_obj_set_style_bg_color(del, lv_color_hex(0x424242), 0);
}

static void buildList(void*)
{
    lv_obj_clean(listScreen);
    lv_obj_scroll_to_y(listScreen, 0, LV_ANIM_OFF); // the old scroll position may be past the end

    int slots[NOTIFY_MAX];
    const int count = sortedSlots(slots);

    lv_obj_t* back = addButton(listScreen, LV_SYMBOL_LEFT " Back", onBack, nullptr);
    lv_obj_set_width(back, lv_pct(100));

    if (count == 0)
    {
        lv_obj_t* empty = lv_label_create(listScreen);
        lv_label_set_text(empty, "No notifications");
        lv_obj_set_style_text_color(empty, lv_color_hex(0x9E9E9E), 0);
        return;
    }

    for (int i = 0; i < count; i++)
    {
        addRow(notes[slots[i]]);
    }

    lv_obj_t* clear = addButton(listScreen, LV_SYMBOL_TRASH " Clear all", onClearAll, nullptr);
    lv_obj_set_width(clear, lv_pct(100));
    lv_obj_set_style_bg_color(clear, lv_color_hex(0xC62828), 0);
}

// ---------- Public ----------

void notifyInit()
{
    prefs.begin("notify", false);
    nextSeq = prefs.getUInt("seq", 1);
    for (int i = 0; i < NOTIFY_MAX; i++)
    {
        loadSlot(i);
        if (notes[i].seq >= nextSeq)
        {
            nextSeq = notes[i].seq + 1;
        }
    }

    listScreen = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(listScreen, lv_color_black(), 0);
    lv_obj_set_flex_flow(listScreen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(listScreen, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_top(listScreen, 24, 0);
    lv_obj_set_style_pad_bottom(listScreen, 30, 0);
    lv_obj_set_style_pad_hor(listScreen, 12, 0);
    lv_obj_set_style_pad_row(listScreen, 8, 0);
    lv_obj_set_scroll_dir(listScreen, LV_DIR_VER);
}

void notifyAdd(const PhoneNotification& pn)
{
    int slot = -1;
    for (int i = 0; i < NOTIFY_MAX; i++)
    {
        if (notes[i].seq == 0)
        {
            slot = i;
            break;
        }
        if (slot < 0 || notes[i].seq < notes[slot].seq)
        {
            slot = i;
        }
    }

    Note& n = notes[slot];
    n.seq = nextSeq++;
    RtcTime t;
    char buf[16] = "";
    if (rtcRead(t))
    {
        snprintf(buf, sizeof(buf), "%02d.%02d. %02d:%02d", t.day, t.month, t.hour, t.minute);
    }
    n.time = buf;
    n.app = toDisplayText(pn.app, 24);
    n.title = toDisplayText(pn.title, 40);
    n.message = toDisplayText(pn.message, 180);
    saveSlot(slot);
    prefs.putUInt("seq", nextSeq);

    if (lv_screen_active() == listScreen)
    {
        buildList();
    }
    showPopup(n);
}

int notifyCount()
{
    int count = 0;
    for (const Note& n : notes)
    {
        if (n.seq)
        {
            count++;
        }
    }
    return count;
}

void notifyOpenList()
{
    returnScreen = lv_screen_active();
    buildList();
    lv_indev_wait_release(lv_indev_active());
    lv_screen_load(listScreen);
}
