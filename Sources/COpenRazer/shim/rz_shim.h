/* SPDX-License-Identifier: GPL-2.0-or-later
 * Stand-ins for the few Linux kernel pieces OpenRazer's mouse settings code uses,
 * so it can run in a Mac app. USB requests go to IOKit (see glue.c). */
#ifndef RZ_SHIM_H
#define RZ_SHIM_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <assert.h>
#undef static_assert
#define static_assert(c) _Static_assert(c, #c)

typedef uint8_t u8, __u8;  typedef uint16_t u16, __u16, __be16; typedef uint32_t u32, __u32;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32, __s32; typedef uint64_t u64;
typedef unsigned int uint; typedef unsigned long ulong; typedef int gfp_t;

#define LINUX_VERSION_CODE 0x070000
#define KERNEL_VERSION(a,b,c) (((a) << 16) + ((b) << 8) + (c))
#define kzalloc_obj(...) calloc(1, sizeof(__VA_ARGS__))
#define default_gfp(...) 0
#define __printf(a,b) __attribute__((format(printf, a, b)))
#define __must_check
#define GFP_KERNEL 0
#define MODULE_AUTHOR(x)
#define MODULE_DESCRIPTION(x)
#define MODULE_VERSION(x)
#define MODULE_LICENSE(x)
#ifndef EREMOTEIO
#define EREMOTEIO 121
#endif
#define PAGE_SIZE 4096
#ifndef ENOTSUPP
#define ENOTSUPP 524
#endif

struct usb_device;
struct device { void *drvdata; struct device *parent; struct usb_device *usb; };
struct device_attribute { int unused; };
struct usb_device { struct { u16 idVendor, idProduct; } descriptor; void *io; void *sim; };
struct hid_device { struct device dev; };
struct mutex { int unused; };
struct hrtimer { int unused; };
struct input_dev { int unused; };

#define to_usb_device(d) ((d)->usb)
#define dev_get_drvdata(d) ((d)->drvdata)
#define mutex_lock(m) ((void)(m))
#define mutex_unlock(m) ((void)(m))
#define mutex_init(m) ((void)(m))

void rz_log(const char *fmt, ...) __printf(1, 2);
#define printk(...) rz_log(__VA_ARGS__)
#define dev_warn(d, ...) rz_log(__VA_ARGS__)
#define dev_err(d, ...) rz_log(__VA_ARGS__)
#define dev_info(d, ...) rz_log(__VA_ARGS__)
#define dev_dbg(d, ...) ((void)0)
#define hid_warn(d, ...) rz_log(__VA_ARGS__)
#define hid_err(d, ...) rz_log(__VA_ARGS__)
#define hid_info(d, ...) rz_log(__VA_ARGS__)
#define hid_dbg(d, ...) ((void)0)
#define KERN_WARNING ""
#define KERN_ERR ""
#define KERN_INFO ""
#define KERN_ALERT ""
#define KERN_DEBUG ""
#define KERN_NOTICE ""
#define WARN_ON(c) (c)
#define WARN_ONCE(c, ...) (c)
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#define min(a,b) ((a) < (b) ? (a) : (b))
#define max(a,b) ((a) > (b) ? (a) : (b))
#define min_t(t,a,b) min((t)(a),(t)(b))
#define max_t(t,a,b) max((t)(a),(t)(b))
#define clamp(v,lo,hi) min(max((v),(lo)),(hi))
#define clamp_t(t,v,lo,hi) clamp((t)(v),(t)(lo),(t)(hi))
#define cpu_to_be16(x) __builtin_bswap16((u16)(x))
#define be16_to_cpu(x) __builtin_bswap16((u16)(x))
void rz_sleep(unsigned long us); /* skipped when simulating */
#define msleep(ms) rz_sleep((ms) * 1000)
#define fsleep(us) rz_sleep(us)
#define usleep_range(a,b) rz_sleep(a)
#define get_random_bytes(p,n) arc4random_buf((p),(n))

int sysfs_emit(char *buf, const char *fmt, ...) __printf(2, 3);
int kstrtou8(const char *s, unsigned int base, u8 *res);
int kstrtou16(const char *s, unsigned int base, u16 *res);
int kstrtouint(const char *s, unsigned int base, unsigned int *res);
int kstrtoint(const char *s, unsigned int base, int *res);
int kstrtobool(const char *s, bool *res);

#define HID_REQ_GET_REPORT 0x01
#define HID_REQ_SET_REPORT 0x09
#define USB_TYPE_CLASS (0x01 << 5)
#define USB_RECIP_INTERFACE 0x01
#define USB_DIR_OUT 0
#define USB_DIR_IN 0x80
#define USB_CTRL_SET_TIMEOUT 5000
#define USB_CTRL_GET_TIMEOUT 5000
int usb_control_msg_send(struct usb_device *u, u8 ep, u8 req, u8 type, u16 value, u16 index, const void *data, u16 size, int timeout, gfp_t g);
int usb_control_msg_recv(struct usb_device *u, u8 ep, u8 req, u8 type, u16 value, u16 index, void *data, u16 size, int timeout, gfp_t g);
#endif
