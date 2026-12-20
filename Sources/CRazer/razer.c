#include "razer.h"
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOCFPlugIn.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/usb/IOUSBLib.h>
#include <string.h>
#include <unistd.h>

#define REPORT_LEN 90
#define ARGS 8
#define CRC 88

static io_service_t find_service(void) {
    CFMutableDictionaryRef m = IOServiceMatching("IOUSBHostDevice");
    if (!m) return 0;
    int vid = 0x1532, pid = 0x008A;
    CFNumberRef v = CFNumberCreate(NULL, kCFNumberIntType, &vid);
    CFNumberRef p = CFNumberCreate(NULL, kCFNumberIntType, &pid);
    CFDictionarySetValue(m, CFSTR("idVendor"), v);
    CFDictionarySetValue(m, CFSTR("idProduct"), p);
    CFRelease(v);
    CFRelease(p);
    return IOServiceGetMatchingService(kIOMainPortDefault, m);
}

int vm_present(void) {
    io_service_t s = find_service();
    if (!s) return 0;
    IOObjectRelease(s);
    return 1;
}

static IOUSBDeviceInterface182 **open_device(io_service_t s) {
    IOCFPlugInInterface **plug = NULL;
    SInt32 score = 0;
    if (IOCreatePlugInInterfaceForService(s, kIOUSBDeviceUserClientTypeID, kIOCFPlugInInterfaceID,
                                          &plug, &score) != KERN_SUCCESS || !plug) return NULL;
    IOUSBDeviceInterface182 **dev = NULL;
    (*plug)->QueryInterface(plug, CFUUIDGetUUIDBytes(kIOUSBDeviceInterfaceID182), (LPVOID *)&dev);
    IODestroyPlugInInterface(plug);
    return dev;
}

static IOReturn control(IOUSBDeviceInterface182 **dev, int in, uint8_t *buf, UInt32 *got) {
    IOUSBDevRequestTO r = {0};
    r.bmRequestType = USBmakebmRequestType(in ? kUSBIn : kUSBOut, kUSBClass, kUSBInterface);
    r.bRequest = in ? 0x01 : 0x09; // GET_REPORT / SET_REPORT
    r.wValue = 0x0300;             // feature report, id 0
    r.wIndex = 0;                  // interface 0
    r.wLength = REPORT_LEN;
    r.pData = buf;
    r.noDataTimeout = 500;
    r.completionTimeout = 500;
    IOReturn e = (*dev)->DeviceRequestTO(dev, &r);
    if (got) *got = r.wLenDone;
    return e;
}

int vm_send(uint8_t transaction, uint8_t cls, uint8_t cmd, uint8_t size,
            const uint8_t *args, uint8_t *reply) {
    if (size > 80) return VM_BAD_REPLY;
    io_service_t s = find_service();
    if (!s) return VM_NOT_FOUND;
    IOUSBDeviceInterface182 **dev = open_device(s);
    IOObjectRelease(s);
    if (!dev) return VM_USB_ERROR;

    uint8_t out[REPORT_LEN] = {0}, in[REPORT_LEN];
    out[1] = transaction;
    out[5] = size;
    out[6] = cls;
    out[7] = cmd;
    if (args) memcpy(out + ARGS, args, size);
    for (int i = 2; i < CRC; i++) out[CRC] ^= out[i];

    int result = VM_USB_ERROR;
    for (int attempt = 0; attempt < 5; attempt++) {
        if (attempt) usleep(10000);
        uint8_t tx[REPORT_LEN];
        memcpy(tx, out, REPORT_LEN);
        if (control(dev, 0, tx, NULL) != kIOReturnSuccess) { result = VM_USB_ERROR; continue; }
        usleep(2000);
        UInt32 got = 0;
        memset(in, 0, sizeof in);
        if (control(dev, 1, in, &got) != kIOReturnSuccess) { result = VM_USB_ERROR; continue; }
        if (got != REPORT_LEN || in[6] != cls || in[7] != cmd) { result = VM_BAD_REPLY; continue; }
        if (in[0] == 0x02) { // success
            if (reply) memcpy(reply, in + ARGS, 80);
            result = VM_OK;
            break;
        }
        if (in[0] == 0x03 || in[0] == 0x05) { result = VM_REJECTED; break; }
        result = VM_BUSY;
    }
    (*dev)->Release(dev);
    return result;
}
