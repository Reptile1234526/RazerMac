/* SPDX-License-Identifier: GPL-2.0-or-later
 * OpenRazer's mouse settings code, running in a Mac app. */
#ifndef OPENRAZER_MAC_H
#define OPENRAZER_MAC_H
#include <stdint.h>

typedef struct orz_device orz_device;

/* Razer USB devices plugged in now. Returns how many were found (up to cap). */
int orz_list(uint16_t *pids, uint64_t *ids, int cap);
/* Opens one device by its id from orz_list. NULL if it is gone. */
orz_device *orz_open(uint16_t pid, uint64_t id);
void orz_close(orz_device *d);
/* Whether the driver has this setting at all (it may still refuse it for a given model). */
int orz_has(const char *setting, int write);
/* Reads a setting as the Linux driver would print it. Returns its length, or a negative error. */
int orz_read(orz_device *d, const char *setting, char *out, int cap);
/* Writes raw bytes to a setting. Returns the count written, or a negative error. */
int orz_write(orz_device *d, const char *setting, const uint8_t *data, int len);
/* Sends one command the driver doesn't cover (for example button remapping). reply gets 80 argument bytes. */
int orz_command(orz_device *d, uint8_t transaction, uint8_t cls, uint8_t cmd, uint8_t size, const uint8_t *args, uint8_t *reply);
/* Testing without hardware: pretend these mice are plugged in (n = 0 goes back to real USB).
 * Every message sent is written to log_path if given. */
void orz_simulate(const uint16_t *pids, int n, const char *log_path);
int orz_simulating(void);

/* The last message the driver logged, for showing errors. */
const char *orz_last_log(void);
#endif
