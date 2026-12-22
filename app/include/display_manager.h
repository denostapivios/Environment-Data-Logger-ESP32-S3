#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include "i_display.h"
#include "log_entry.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize display manager with abstract display interface
 */
void display_manager_init(i_display_t *display);

/**
 * @brief Update display with current LogEntry record
 * @param entry Pointer to valid LogEntry
 */
void display_update(const LogEntry *entry);

#ifdef __cplusplus
}
#endif

#endif // DISPLAY_MANAGER_H
