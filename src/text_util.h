#pragma once
#include <Arduino.h>

// Prepares phone text for the latin fonts in src/fonts (ASCII, Latin-1, Latin Extended-A,
// typographic quotes/dashes, euro sign). Emojis become short text like ":)" or "<3",
// everything else outside the font is dropped. maxLen = 0 means no limit.

struct EmojiText
{
    uint32_t codepoint;
    const char* text;
};

static const EmojiText EMOJI_TEXT[] = {
    {0x1F600, ":D"},      {0x1F601, ":D"},      {0x1F603, ":D"},      {0x1F604, ":D"},
    {0x1F606, "xD"},      {0x1F602, "xD"},      {0x1F923, "xD"},      {0x1F605, "^^'"},
    {0x1F642, ":)"},      {0x1F60A, ":)"},      {0x263A, ":)"},       {0x1F609, ";)"},
    {0x1F60F, ";)"},      {0x1F607, "O:)"},     {0x1F60E, "B)"},      {0x1F618, ":*"},
    {0x1F617, ":*"},      {0x1F61A, ":*"},      {0x1F60D, "<3"},      {0x1F970, "<3"},
    {0x1F60B, ":P"},      {0x1F61B, ":P"},      {0x1F61C, ";P"},      {0x1F61D, "xP"},
    {0x1F92A, "xP"},      {0x1F610, ":|"},      {0x1F611, ":|"},      {0x1F615, ":/"},
    {0x1F612, ":/"},      {0x1F641, ":("},      {0x2639, ":("},       {0x1F61E, ":("},
    {0x1F614, ":("},      {0x1F97A, ":("},      {0x1F622, ":'("},     {0x1F62D, ":'("},
    {0x1F620, ">:("},     {0x1F621, ">:("},     {0x1F624, ">:("},     {0x1F62E, ":O"},
    {0x1F632, ":O"},      {0x1F631, ":O"},      {0x1F633, "O_O"},     {0x1F62C, ":S"},
    {0x1F629, "D:"},      {0x1F62B, "D:"},      {0x1F634, "zzz"},     {0x1F914, "(hmm)"},
    {0x1F644, "(eyeroll)"}, {0x1F917, "(hug)"}, {0x1F937, "(shrug)"}, {0x2764, "<3"},
    {0x1F495, "<3"},      {0x1F496, "<3"},      {0x1F497, "<3"},      {0x1F499, "<3"},
    {0x1F49A, "<3"},      {0x1F49B, "<3"},      {0x1F49C, "<3"},      {0x1F5A4, "<3"},
    {0x1F9E1, "<3"},      {0x1F90D, "<3"},      {0x1F44D, "(y)"},     {0x1F44E, "(n)"},
    {0x1F44C, "(ok)"},    {0x2705, "(ok)"},     {0x274C, "(x)"},      {0x1F44B, "(wave)"},
    {0x1F44F, "(clap)"},  {0x1F64F, "(pray)"},  {0x1F4AA, "(strong)"}, {0x270C, "(peace)"},
    {0x1F91E, "(luck)"},  {0x1F389, "(party)"}, {0x1F382, "(cake)"},  {0x1F381, "(gift)"},
    {0x1F525, "(fire)"},  {0x1F4AF, "(100)"},   {0x2B50, "*"},        {0x2728, "*"},
    {0x2600, "(sun)"},    {0x1F37A, "(beer)"},  {0x1F37B, "(beer)"},  {0x1F4A9, "(poo)"},
};

inline bool inLatinFont(uint32_t cp)
{
    return (cp >= 0x20 && cp <= 0x7E) || (cp >= 0xA0 && cp <= 0x17F) ||
           (cp >= 0x2013 && cp <= 0x2014) || (cp >= 0x2018 && cp <= 0x201E) || cp == 0x2022 ||
           cp == 0x2026 || cp == 0x20AC || cp == '\n';
}

inline String toDisplayText(const String& in, size_t maxLen = 0)
{
    String out;
    out.reserve(in.length());
    const uint8_t* s = (const uint8_t*)in.c_str();
    const size_t n = in.length();
    size_t i = 0;
    while (i < n)
    {
        if (maxLen && out.length() >= maxLen)
        {
            out += "...";
            break;
        }

        const uint8_t c = s[i];
        size_t len = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : (c >= 0xC0) ? 2 : 1;
        if (i + len > n)
        {
            break;
        }
        uint32_t cp = (len == 1) ? c : (c & (0x3F >> (len - 1)));
        for (size_t k = 1; k < len; k++)
        {
            cp = (cp << 6) | (s[i + k] & 0x3F);
        }

        if (inLatinFont(cp))
        {
            out.concat((const char*)s + i, len);
        }
        else
        {
            for (const EmojiText& e : EMOJI_TEXT)
            {
                if (e.codepoint == cp)
                {
                    out += e.text;
                    break;
                }
            }
        }
        i += len;
    }
    return out;
}
