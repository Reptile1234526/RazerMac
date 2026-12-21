// SPDX-License-Identifier: GPL-2.0-or-later
// Runs OpenRazer's mouse settings code (upstream/razermouse_attrs.inc) against IOKit.
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOCFPlugIn.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/usb/IOUSBLib.h>
#include <stdarg.h>
#include <pthread.h>
#include "rz_shim.h"
#include "openrazer_mac.h"

// ---- Linux stand-ins ----
static char last_log[512];
void rz_log(const char *fmt, ...) {
    va_list a; va_start(a, fmt); vsnprintf(last_log, sizeof last_log, fmt, a); va_end(a);
}
const char *orz_last_log(void) { return last_log; }

int sysfs_emit(char *buf, const char *fmt, ...) {
    va_list a; va_start(a, fmt); int n = vsnprintf(buf, PAGE_SIZE, fmt, a); va_end(a);
    return n < PAGE_SIZE ? n : PAGE_SIZE - 1;
}
static int parse(const char *s, unsigned int base, long long lo, long long hi, long long *out) {
    char *end; errno = 0;
    long long v = strtoll(s, &end, base);
    if (end == s || errno) return -EINVAL;
    while (*end == '\n' || *end == ' ') end++;
    if (*end) return -EINVAL;
    if (v < lo || v > hi) return -ERANGE;
    *out = v; return 0;
}
int kstrtou8(const char *s, unsigned int b, u8 *r) { long long v; int e = parse(s, b, 0, 0xFF, &v); if (!e) *r = (u8)v; return e; }
int kstrtou16(const char *s, unsigned int b, u16 *r) { long long v; int e = parse(s, b, 0, 0xFFFF, &v); if (!e) *r = (u16)v; return e; }
int kstrtouint(const char *s, unsigned int b, unsigned int *r) { long long v; int e = parse(s, b, 0, 0xFFFFFFFFll, &v); if (!e) *r = (unsigned)v; return e; }
int kstrtoint(const char *s, unsigned int b, int *r) { long long v; int e = parse(s, b, INT32_MIN, INT32_MAX, &v); if (!e) *r = (int)v; return e; }
int kstrtobool(const char *s, bool *r) {
    if (!s || !*s) return -EINVAL;
    switch (s[0]) { case '1': case 'y': case 'Y': *r = true; return 0; case '0': case 'n': case 'N': *r = false; return 0;
    case 'o': case 'O': if (s[1] == 'n' || s[1] == 'N') { *r = true; return 0; } if (s[1] == 'f' || s[1] == 'F') { *r = false; return 0; } }
    return -EINVAL;
}

// ---- Simulated mouse ----
// Answers like a Razer mouse: a "set" command is stored, and the matching "get" (same command with the top bit set)
// returns what was stored. Values never set get plausible defaults.
static int sim_on = 0, sim_n = 0;
static uint16_t sim_pids[256];
static FILE *sim_log = NULL;
#define SIM_SLOTS 256
struct sim_state {
    u8 last[90];
    struct { u8 cls, cmd; u8 args[80]; } store[SIM_SLOTS];
    int n;
};

void rz_sleep(unsigned long us) { if (!sim_on) usleep((useconds_t)us); }

void orz_simulate(const uint16_t *pids, int n, const char *log_path) {
    if (sim_log) { fclose(sim_log); sim_log = NULL; }
    sim_n = n < 256 ? n : 256;
    for (int i = 0; i < sim_n; i++) sim_pids[i] = pids[i];
    sim_on = sim_n > 0;
    if (sim_on && log_path) sim_log = fopen(log_path, "w");
}
int orz_simulating(void) { return sim_on; }

static void sim_default(u8 *r, u8 cls, u8 cmd, uint16_t pid) {
    u8 *a = r + 8;
    switch (cls << 8 | cmd) {
    case 0x0081: a[0] = 1; a[1] = 0; break;                                   // firmware 1.0
    case 0x0082: snprintf((char *)a, 22, "SIM%04X0000000000", pid); break;      // serial
    case 0x0085: a[0] = 0x01; break;                                          // 1000 Hz
    case 0x0485: a[1] = 0x03; a[2] = 0x20; a[3] = 0x03; a[4] = 0x20; break;     // 800 DPI
    case 0x0486: a[1] = 1; a[2] = 1; a[3] = 1; a[4] = 0x03; a[5] = 0x20; a[6] = 0x03; a[7] = 0x20; break; // one stage, 800
    case 0x0780: a[1] = 200; break;                                           // battery about 78%
    case 0x0784: a[1] = 0; break;                                             // not charging
    case 0x0783: a[0] = 0x01; a[1] = 0x2C; break;                             // sleep after 300 s
    case 0x0781: a[0] = 0x26; break;                                          // low battery about 15%
    case 0x0F84: case 0x0383: a[2] = 255; break;                              // brightness
    default: break;
    }
}

static int sim_control(struct usb_device *u, u8 req, u16 value, u16 index, void *data, u16 size) {
    struct sim_state *s = u->sim;
    if (!s) return -ENODEV;
    uint16_t pid = u->descriptor.idProduct;
    if (req == HID_REQ_SET_REPORT) {
        u8 *d = data;
        if (sim_log) {
            fprintf(sim_log, "%04X > idx %u val %04X:", pid, index, value);
            for (int i = 0; i < size && i < 90; i++) fprintf(sim_log, " %02X", d[i]);
            fprintf(sim_log, "\n");
        }
        if (size != 90) return 0; // the oldest mice's own format: accept it
        memcpy(s->last, d, 90);
        u8 cls = d[6], cmd = d[7];
        if (!(cmd & 0x80)) {
            int i = s->n < SIM_SLOTS ? s->n++ : SIM_SLOTS - 1;
            if (s->n == SIM_SLOTS) { memmove(&s->store[0], &s->store[1], sizeof(s->store[0]) * (SIM_SLOTS - 1)); i = SIM_SLOTS - 1; }
            s->store[i].cls = cls; s->store[i].cmd = cmd; memcpy(s->store[i].args, d + 8, 80);
        }
        return 0;
    }
    // GET_REPORT: answer the last request.
    u8 r[90]; memcpy(r, s->last, 90);
    r[0] = 0x02; // success
    u8 cls = r[6], cmd = r[7];
    if (cmd & 0x80) {
        // The request's leading non-zero bytes say which value is wanted (storage, LED and so on).
        int k = 0; for (int i = 0; i < 3; i++) if (r[8 + i]) k = i + 1;
        int found = 0;
        for (int i = s->n - 1; i >= 0 && !found; i--) {
            if (s->store[i].cls == cls && s->store[i].cmd == (cmd & 0x7F) && !memcmp(s->store[i].args, r + 8, k)) {
                memcpy(r + 8, s->store[i].args, 80); found = 1;
            }
        }
        if (!found) sim_default(r, cls, cmd, pid);
    }
    memcpy(data, r, size < 90 ? size : 90);
    return 0;
}

typedef IOUSBDeviceInterface182 **usbdev;
static int control(struct usb_device *u, u8 req, u8 type, u16 value, u16 index, void *data, u16 size, int timeout) {
    if (u->sim) return sim_control(u, req, value, index, data, size);
    usbdev dev = (usbdev)u->io;
    if (!dev) return -ENODEV;
    IOUSBDevRequestTO r = {0};
    r.bmRequestType = type; r.bRequest = req; r.wValue = value; r.wIndex = index;
    r.wLength = size; r.pData = data; r.noDataTimeout = timeout; r.completionTimeout = timeout;
    IOReturn e = (*dev)->DeviceRequestTO(dev, &r);
    if (e != kIOReturnSuccess) return e == kIOReturnNoDevice || e == kIOReturnNotResponding ? -ENODEV : -EIO;
    return r.wLenDone == size ? 0 : -EREMOTEIO;
}
int usb_control_msg_send(struct usb_device *u, u8 ep, u8 req, u8 type, u16 value, u16 index, const void *data, u16 size, int timeout, gfp_t g) {
    u8 copy[512]; if (size > sizeof copy) return -EINVAL;
    memcpy(copy, data, size);
    return control(u, req, type, value, index, copy, size, timeout);
}
int usb_control_msg_recv(struct usb_device *u, u8 ep, u8 req, u8 type, u16 value, u16 index, void *data, u16 size, int timeout, gfp_t g) {
    return control(u, req, type, value, index, data, size, timeout);
}

// ---- The driver itself ----
#include "razermouse_attrs.inc"

typedef ssize_t (*read_fn)(struct device *, struct device_attribute *, char *);
typedef ssize_t (*write_fn)(struct device *, struct device_attribute *, const char *, size_t);
static const struct { const char *name; read_fn read; write_fn write; } settings[] = {
#include "attr_table.inc"
};
static int find(const char *name) {
    for (size_t i = 0; i < ARRAY_SIZE(settings); i++) if (!strcmp(settings[i].name, name)) return (int)i;
    return -1;
}

// ---- Devices ----
struct orz_device {
    struct usb_device usb;
    struct device usb_dev, intf_dev, attr_dev;
    struct hid_device hid;
    struct razer_mouse_device mouse;
    pthread_mutex_t lock;
};

static io_iterator_t razer_devices(void) {
    CFMutableDictionaryRef m = IOServiceMatching("IOUSBHostDevice");
    if (!m) return 0;
    io_iterator_t it = 0;
    if (IOServiceGetMatchingServices(kIOMainPortDefault, m, &it) != KERN_SUCCESS) return 0;
    return it;
}
static int int_prop(io_service_t s, CFStringRef key) {
    int out = -1;
    CFTypeRef p = IORegistryEntryCreateCFProperty(s, key, NULL, 0);
    if (p) { if (CFGetTypeID(p) == CFNumberGetTypeID()) CFNumberGetValue(p, kCFNumberIntType, &out); CFRelease(p); }
    return out;
}

int orz_list(uint16_t *pids, uint64_t *ids, int cap) {
    if (sim_on) {
        int n = sim_n < cap ? sim_n : cap;
        for (int i = 0; i < n; i++) { pids[i] = sim_pids[i]; ids[i] = 0x51300000ull + i; }
        return n;
    }
    io_iterator_t it = razer_devices(); if (!it) return 0;
    int n = 0; io_service_t s;
    while ((s = IOIteratorNext(it))) {
        uint64_t id = 0; IORegistryEntryGetRegistryEntryID(s, &id);
        int pid = int_prop(s, CFSTR("idProduct"));
        if (n < cap && pid >= 0 && int_prop(s, CFSTR("idVendor")) == USB_VENDOR_ID_RAZER) { pids[n] = (uint16_t)pid; ids[n] = id; n++; }
        IOObjectRelease(s);
    }
    IOObjectRelease(it);
    return n;
}

static void setup(orz_device *d, uint16_t pid);

orz_device *orz_open(uint16_t pid, uint64_t id) {
    if (sim_on) {
        orz_device *d = calloc(1, sizeof *d);
        d->usb.sim = calloc(1, sizeof(struct sim_state));
        setup(d, pid);
        return d;
    }
    io_iterator_t it = razer_devices(); if (!it) return NULL;
    io_service_t found = 0, s;
    while ((s = IOIteratorNext(it))) {
        uint64_t sid = 0; IORegistryEntryGetRegistryEntryID(s, &sid);
        if (!found && sid == id && int_prop(s, CFSTR("idProduct")) == pid && int_prop(s, CFSTR("idVendor")) == USB_VENDOR_ID_RAZER) found = s; else IOObjectRelease(s);
    }
    IOObjectRelease(it);
    if (!found) return NULL;
    IOCFPlugInInterface **plug = NULL; SInt32 score = 0; usbdev dev = NULL;
    if (IOCreatePlugInInterfaceForService(found, kIOUSBDeviceUserClientTypeID, kIOCFPlugInInterfaceID, &plug, &score) == KERN_SUCCESS && plug) {
        (*plug)->QueryInterface(plug, CFUUIDGetUUIDBytes(kIOUSBDeviceInterfaceID182), (LPVOID *)&dev);
        IODestroyPlugInInterface(plug);
    }
    IOObjectRelease(found);
    if (!dev) return NULL;

    orz_device *d = calloc(1, sizeof *d);
    d->usb.io = dev;
    setup(d, pid);
    return d;
}

static void setup(orz_device *d, uint16_t pid) {
    d->usb.descriptor.idVendor = USB_VENDOR_ID_RAZER; d->usb.descriptor.idProduct = pid;
    d->usb_dev.usb = &d->usb;
    d->intf_dev.parent = &d->usb_dev;
    d->hid.dev.parent = &d->intf_dev;
    d->mouse.hdev = &d->hid;
    d->mouse.usb_vid = USB_VENDOR_ID_RAZER; d->mouse.usb_pid = pid;
    d->mouse.usb_interface_protocol = 2; // mouse interface
    for (int i = 0; i < 22; i++) d->mouse.serial[i] = "0123456789ABCDEF"[arc4random_uniform(16)];
    d->attr_dev.drvdata = &d->mouse;
    pthread_mutex_init(&d->lock, NULL);
}

void orz_close(orz_device *d) {
    if (!d) return;
    usbdev dev = (usbdev)d->usb.io; if (dev) (*dev)->Release(dev);
    free(d->usb.sim);
    pthread_mutex_destroy(&d->lock); free(d);
}

int orz_has(const char *name, int write) {
    int i = find(name); if (i < 0) return 0;
    return write ? settings[i].write != NULL : settings[i].read != NULL;
}

int orz_read(orz_device *d, const char *name, char *out, int cap) {
    int i = find(name); if (i < 0 || !settings[i].read) return -ENOENT;
    char buf[PAGE_SIZE] = {0}; struct device_attribute a = {0};
    last_log[0] = 0;
    pthread_mutex_lock(&d->lock);
    ssize_t n = settings[i].read(&d->attr_dev, &a, buf);
    pthread_mutex_unlock(&d->lock);
    if (n < 0) return (int)n;
    if (n >= cap) n = cap - 1;
    memcpy(out, buf, n); out[n] = 0;
    return (int)n;
}

int orz_write(orz_device *d, const char *name, const uint8_t *data, int len) {
    int i = find(name); if (i < 0 || !settings[i].write) return -ENOENT;
    char buf[PAGE_SIZE + 1] = {0}; if (len > PAGE_SIZE) return -EINVAL;
    memcpy(buf, data, len); // also NUL-terminated for settings that take text
    struct device_attribute a = {0};
    last_log[0] = 0;
    pthread_mutex_lock(&d->lock);
    ssize_t n = settings[i].write(&d->attr_dev, &a, buf, len);
    pthread_mutex_unlock(&d->lock);
    return (int)n;
}

int orz_command(orz_device *d, uint8_t transaction, uint8_t cls, uint8_t cmd, uint8_t size, const uint8_t *args, uint8_t *reply) {
    if (size > 80) return -EINVAL;
    struct razer_report req = get_razer_report(cls, cmd, size), res = {0};
    req.transaction_id.id = transaction;
    if (args) memcpy(req.arguments, args, size);
    pthread_mutex_lock(&d->lock);
    int e = razer_send_payload(&d->mouse, &req, &res);
    pthread_mutex_unlock(&d->lock);
    if (!e && reply) memcpy(reply, res.arguments, 80);
    return e;
}
