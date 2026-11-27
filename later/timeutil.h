#pragma once
#include <stdint.h>

// Days since 1970-01-01 for a date (algorithm by Howard Hinnant)
inline int32_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int32_t)doe - 719468;
}

// 1 = Monday ... 7 = Sunday (1970-01-01 was a Thursday)
inline int isoWeekday(int32_t days) {
  int w = (int)(((days % 7) + 7) % 7);
  return (w + 3) % 7 + 1;
}

// 0 = Sunday ... 6 = Saturday
inline int weekdaySun0(int32_t days) { return isoWeekday(days) % 7; }

// ISO calendar week
inline int isoWeek(int y, unsigned m, unsigned d) {
  int32_t days = daysFromCivil(y, m, d);
  int32_t thursday = days - isoWeekday(days) + 4;
  for (int yy = y + 1; yy >= y - 1; --yy) {
    int32_t start = daysFromCivil(yy, 1, 1);
    if (thursday >= start) return (int)((thursday - start) / 7 + 1);
  }
  return 1;
}
