#include "music.h"
#include "text_util.h"
#include "ui.h"

LV_FONT_DECLARE(font_latin_16);
LV_FONT_DECLARE(font_latin_18);

static PhoneMusic current;
static bool known = false;
static lv_obj_t* page = nullptr;
static lv_obj_t* titleLabel;
static lv_obj_t* artistLabel;
static lv_obj_t* playLabel;
static lv_obj_t* buttons[5];
static int buttonCount = 0;

static void onControl(lv_event_t* e)
{
    const MusicCommand cmd = (MusicCommand)(intptr_t)lv_event_get_user_data(e);
    phoneMusicControl(cmd);
    if (cmd == MusicCommand::VolumeUp)
    {
        uiToast(LV_SYMBOL_VOLUME_MAX "  Volume +", 1200);
    }
    else if (cmd == MusicCommand::VolumeDown)
    {
        uiToast(LV_SYMBOL_VOLUME_MID "  Volume -", 1200);
    }
}

static lv_obj_t* addRow()
{
    lv_obj_t* row = lv_obj_create(page);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    return row;
}

static lv_obj_t* addControl(lv_obj_t* row, const char* symbol, MusicCommand cmd, int w, int h,
                            const lv_font_t* font)
{
    lv_obj_t* btn = uiButton(row, symbol, onControl, (void*)(intptr_t)cmd);
    lv_obj_set_size(btn, w, h);
    lv_obj_t* label = lv_obj_get_child(btn, 0);
    lv_obj_set_style_text_font(label, font, 0);
    buttons[buttonCount++] = btn;
    return label;
}

static lv_obj_t* addInfoLabel(const lv_font_t* font, uint32_t color, int lines)
{
    lv_obj_t* l = lv_label_create(page);
    lv_obj_set_size(l, lv_pct(100), lv_font_get_line_height(font) * lines);
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    return l;
}

void musicInit()
{
    page = uiCreatePage();
    lv_obj_set_style_pad_top(page, 14, 0);
    lv_obj_set_style_pad_bottom(page, 6, 0);
    lv_obj_set_style_pad_row(page, 4, 0);
    lv_obj_remove_flag(page, LV_OBJ_FLAG_SCROLLABLE);

    uiAddBackButton(page);

    titleLabel = addInfoLabel(&font_latin_18, 0xFFFFFF, 2);
    artistLabel = addInfoLabel(&font_latin_16, 0x9E9E9E, 1);

    lv_obj_t* controls = addRow();
    addControl(controls, LV_SYMBOL_PREV, MusicCommand::Previous, 64, 64, &lv_font_montserrat_28);
    playLabel = addControl(controls, LV_SYMBOL_PLAY, MusicCommand::PlayPause, 64, 64,
                           &lv_font_montserrat_28);
    addControl(controls, LV_SYMBOL_NEXT, MusicCommand::Next, 64, 64, &lv_font_montserrat_28);

    lv_obj_t* volume = addRow();
    addControl(volume, LV_SYMBOL_VOLUME_MID " -", MusicCommand::VolumeDown, 100, 52,
               &lv_font_montserrat_20);
    addControl(volume, LV_SYMBOL_VOLUME_MAX " +", MusicCommand::VolumeUp, 100, 52,
               &lv_font_montserrat_20);

    musicRefresh();
}

void musicRefresh()
{
    const bool connected = phoneConnected();
    for (int i = 0; i < buttonCount; i++)
    {
        if (connected)
        {
            lv_obj_remove_state(buttons[i], LV_STATE_DISABLED);
        }
        else
        {
            lv_obj_add_state(buttons[i], LV_STATE_DISABLED);
        }
    }

    // Chronos only sends music info when something changes on the phone, so after a
    // restart or reconnect the watch does not know what is playing until then.
    if (!connected)
    {
        known = false;
    }

    String title = "Phone not connected";
    String artist = "";
    if (connected && !known)
    {
        title = "No song info yet";
        artist = "Updates on next play/pause";
    }
    else if (connected && current.title.length() == 0)
    {
        title = "Nothing playing";
        artist = "Start music on the phone";
    }
    else if (connected)
    {
        title = toDisplayText(current.title, 80);
        artist = toDisplayText(current.artist, 40);
    }

    if (title != lv_label_get_text(titleLabel))
    {
        lv_label_set_text(titleLabel, title.c_str());
    }
    if (artist != lv_label_get_text(artistLabel))
    {
        lv_label_set_text(artistLabel, artist.c_str());
    }
    const char* play = !known ? LV_SYMBOL_PLAY LV_SYMBOL_PAUSE
                              : (current.playing ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
    if (strcmp(play, lv_label_get_text(playLabel)) != 0)
    {
        lv_label_set_text(playLabel, play);
    }
}

void musicUpdate(const PhoneMusic& m)
{
    current = m;
    known = true;
    musicRefresh();
}

bool musicPlaying()
{
    return known && current.playing && phoneConnected();
}

void musicOpen()
{
    musicRefresh();
    uiOpenPage(page);
}
