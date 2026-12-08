#include "weather.h"
#include "text_util.h"
#include "ui.h"

LV_FONT_DECLARE(font_latin_16);
LV_FONT_DECLARE(font_weather_20);
LV_FONT_DECLARE(font_weather_48);

static PhoneWeather current;
static lv_obj_t* page = nullptr;

static const char* const WEEKDAYS[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

// FontAwesome glyphs (UTF-8), index = Chronos weather code
static const char* const ICONS[] = {
    "\xEF\x9B\x84", // 0 partly cloudy: cloud-sun  U+F6C4
    "\xEF\x86\x85", // 1 sunny:         sun        U+F185
    "\xEF\x8B\x9C", // 2 snow:          snowflake  U+F2DC
    "\xEF\x9C\xBD", // 3 rain:          cloud-rain U+F73D
    "\xEF\x83\x82", // 4 cloudy:        cloud      U+F0C2
    "\xEF\x83\xA7", // 5 extreme:       bolt       U+F0E7
    "\xEF\x9C\xAE", // 6 wind:          wind       U+F72E
    "\xEF\x9D\x9F", // 7 haze / fog:    smog       U+F75F
};

static const uint32_t ICON_COLORS[] = {
    0xFFE082, // partly cloudy
    0xFFCA28, // sunny
    0xE1F5FE, // snow
    0x4FC3F7, // rain
    0xB0BEC5, // cloudy
    0xFF7043, // extreme
    0xCFD8DC, // wind
    0x90A4AE, // haze / fog
};

static lv_obj_t* addText(lv_obj_t* parent, const char* text, const lv_font_t* font, uint32_t color)
{
    lv_obj_t* l = lv_label_create(parent);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    return l;
}

static lv_obj_t* addRow(lv_obj_t* parent)
{
    lv_obj_t* row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 12, 0);
    return row;
}

static void buildPage()
{
    lv_obj_clean(page);
    lv_obj_scroll_to_y(page, 0, LV_ANIM_OFF);
    uiAddBackButton(page);

    if (current.count == 0)
    {
        addText(page,
                phoneConnected()
                    ? "No weather yet.\nIt arrives with the next\nweather update in Chronos."
                    : "Phone not connected",
                &lv_font_montserrat_16, 0x9E9E9E);
        return;
    }

    const WeatherDay& today = current.days[0];
    addText(page, toDisplayText(current.city, 30).c_str(), &font_latin_16, 0xFFFFFF);

    lv_obj_t* now = lv_obj_create(page);
    lv_obj_remove_style_all(now);
    lv_obj_set_size(now, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(now, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(now, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(now, 16, 0);
    addText(now, weatherIcon(today.icon), &font_weather_48, weatherIconColor(today.icon));
    lv_label_set_text_fmt(addText(now, "", &lv_font_montserrat_48, 0xFFFFFF), "%d°", today.temp);

    lv_label_set_text_fmt(addText(page, "", &lv_font_montserrat_20, 0xBDBDBD), "H %d°   L %d°",
                          today.high, today.low);
    lv_label_set_text_fmt(addText(page, "", &lv_font_montserrat_14, 0x757575), "Updated %s",
                          current.updated.c_str());

    for (int i = 1; i < current.count; i++)
    {
        const WeatherDay& d = current.days[i];
        lv_obj_t* row = addRow(page);
        lv_obj_t* day = addText(row, WEEKDAYS[d.weekday % 7], &lv_font_montserrat_20, 0xFFFFFF);
        lv_obj_set_width(day, 56);
        lv_obj_t* icon =
            addText(row, weatherIcon(d.icon), &font_weather_20, weatherIconColor(d.icon));
        lv_obj_set_width(icon, 32);
        lv_obj_set_style_text_align(icon, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_t* temps = addText(row, "", &lv_font_montserrat_20, 0xBDBDBD);
        lv_obj_set_flex_grow(temps, 1);
        lv_obj_set_style_text_align(temps, LV_TEXT_ALIGN_RIGHT, 0);
        lv_label_set_text_fmt(temps, "%d° / %d°", d.high, d.low);
    }
}

void weatherInit()
{
    page = uiCreatePage();
}

void weatherUpdate(const PhoneWeather& w)
{
    current = w;
    if (lv_screen_active() == page)
    {
        buildPage();
    }
}

bool weatherAvailable()
{
    return current.count > 0;
}

const WeatherDay& weatherToday()
{
    return current.days[0];
}

const char* weatherIcon(uint8_t code)
{
    return code < 8 ? ICONS[code] : ICONS[4];
}

uint32_t weatherIconColor(uint8_t code)
{
    return code < 8 ? ICON_COLORS[code] : ICON_COLORS[4];
}

void weatherOpen()
{
    buildPage();
    uiOpenPage(page);
}
