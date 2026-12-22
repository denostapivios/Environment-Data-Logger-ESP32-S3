#include "display_manager.h"
#include "time_formatter.h"
#include <stdio.h>

static i_display_t *s_display = NULL;

void display_manager_init(i_display_t *display)
{
    s_display = display;
    if (s_display != NULL && s_display->init != NULL) {
        s_display->init(s_display->user_data);
    }
}

void display_update(const LogEntry *entry)
{
    if (s_display == NULL || entry == NULL) {
        return;
    }

    if (s_display->is_available != NULL && !s_display->is_available(s_display->user_data)) {
        return;
    }

    if (s_display->clear != NULL) {
        s_display->clear(s_display->user_data);
    }

    char time_buf[10];
    time_format_hms(entry->timestamp, time_buf, sizeof(time_buf));

    char line_buf[24];

    // Pages 0-1: Large centered clock (8 chars * 12 px = 96 px -> col 16)
    if (s_display->draw_string_2x != NULL) {
        s_display->draw_string_2x(s_display->user_data, 16, 0, time_buf);
    } else if (s_display->draw_string != NULL) {
        snprintf(line_buf, sizeof(line_buf), "TIME: %s", time_buf);
        s_display->draw_string(s_display->user_data, 0, 0, line_buf);
    }

    if (s_display->draw_string != NULL) {
        // Page 3: TEMP
        snprintf(line_buf, sizeof(line_buf), "TEMP: %.1f C", (double)entry->temperature);
        s_display->draw_string(s_display->user_data, 0, 3, line_buf);

        // Page 5: HUM
        snprintf(line_buf, sizeof(line_buf), "HUM:  %.1f %%", (double)entry->humidity);
        s_display->draw_string(s_display->user_data, 0, 5, line_buf);

        // Page 7: PRES
        snprintf(line_buf, sizeof(line_buf), "PRES: %.1f hPa", (double)entry->pressure);
        s_display->draw_string(s_display->user_data, 0, 7, line_buf);
    }

    if (s_display->update != NULL) {
        s_display->update(s_display->user_data);
    }
}
