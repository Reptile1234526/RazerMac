// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright (c) 2015 Terri Cain <terri@dolphincorp.co.uk>
 */

#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/usb/input.h>
#include <linux/hid.h>
#include <linux/hrtimer.h>
#include <linux/random.h>
#include <linux/version.h>

#include "razermouse_driver.h"
#include "razercommon.h"
#include "razerchromacommon.h"

/*
 * Version Information
 */
#define DRIVER_DESC "Razer Mouse Device Driver"

MODULE_AUTHOR(DRIVER_AUTHOR);
MODULE_DESCRIPTION(DRIVER_DESC);
MODULE_VERSION(DRIVER_VERSION);
MODULE_LICENSE(DRIVER_LICENSE);

/**
 * Send report to the mouse
 */
static int razer_get_report(struct hid_device *hdev, struct razer_report *request, struct razer_report *response)
{
    struct usb_device *usb_dev = hid_to_usb_dev(hdev);
    unsigned int index = 0;
    switch (usb_dev->descriptor.idProduct) {
    // These devices require longer waits to read their firmware, serial, and other setting values
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        return razer_get_usb_response(hdev, index, request, index, response, RAZER_NEW_MOUSE_RECEIVER_WAIT_US);
        break;

    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
        return razer_get_usb_response(hdev, index, request, index, response, RAZER_ATHERIS_RECEIVER_WAIT_US);
        break;

    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
        return razer_get_usb_response(hdev, index, request, index, response, RAZER_VIPER_MOUSE_RECEIVER_WAIT_US);
        break;

    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
        index = 0x03;
        return razer_get_usb_response(hdev, index, request, index, response, RAZER_VIPER_MOUSE_RECEIVER_WAIT_US);
        break;

    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
        index = 0x03;
        return razer_get_usb_response(hdev, index, request, index, response, RAZER_MOUSE_WAIT_US);
        break;

    default:
        return razer_get_usb_response(hdev, index, request, index, response, RAZER_MOUSE_WAIT_US);
    }
}

/**
 * Function to send to device, get response, and actually check the response
 */
static int __must_check razer_send_payload(struct razer_mouse_device *device, struct razer_report *request, struct razer_report *response)
{
    int retry;
    int err;

    request->crc = razer_calculate_crc(request);

    for (retry = 5; retry > 0; retry--) {
        mutex_lock(&device->lock);
        err = razer_get_report(device->hdev, request, response);
        mutex_unlock(&device->lock);
        if (err) {
            print_erroneous_report(device->hdev, response, "Invalid Report Length");
            goto retry;
        }

        /* Check the packet number, class and command are the same */
        if (response->remaining_packets != request->remaining_packets ||
            response->command_class != request->command_class ||
            response->command_id.id != request->command_id.id) {
            print_erroneous_report(device->hdev, response, "Response doesn't match request");
            err = -EINVAL;
            goto retry;
        }

        /* Some commands respond with 'busy' but succeed. Treat it as success. */
        if (response->status == RAZER_CMD_SUCCESSFUL ||
            response->status == RAZER_CMD_BUSY)
            return 0;

retry:
        hid_dbg(device->hdev,
                "Sending command failed: %d, response status: %d, retries left: %d\n",
                err, response->status, retry);

        /* otherwise try again after a delay of 10ms... */
        fsleep(10000);
    }

    if (err)
        return err;

    /* Only "valid" but failed responses should reach this */
    switch (response->status) {
    case RAZER_CMD_FAILURE:
        print_erroneous_report(device->hdev, response, "Command failed");
        return -EINVAL;
    case RAZER_CMD_NOT_SUPPORTED:
        print_erroneous_report(device->hdev, response, "Command not supported");
        return -ENOTSUPP;
    case RAZER_CMD_TIMEOUT:
        print_erroneous_report(device->hdev, response, "Command timed out");
        return -ETIMEDOUT;
    default:
        print_erroneous_report(device->hdev, response, "Unknown error");
        WARN_ONCE(1, "Unknown response status received: %d\n", response->status);
        return -EIO;
    }
}

/*
 * Specific functions for ancient devices
 *
 */
static int deathadder3_5g_set_led_state(struct razer_mouse_device *device, unsigned char led_id, bool enabled)
{
    switch (led_id) {
    case SCROLL_WHEEL_LED:
        if (enabled) {
            device->da3_5g.leds |= 0x02;
        } else {
            device->da3_5g.leds &= ~(0x02);
        }
        break;

    case LOGO_LED:
        if (enabled) {
            device->da3_5g.leds |= 0x01;
        } else {
            device->da3_5g.leds &= ~(0x01);
        }
        break;

    default:
        hid_warn(device->hdev, "razermouse: Invalid led_id on DeathAdder 3.5G\n");
        return -EINVAL;
    }

    mutex_lock(&device->lock);
    razer_send_control_msg_old_device(device->hdev, &device->da3_5g, 0x10, 0x00, sizeof(device->da3_5g), 3000);
    mutex_unlock(&device->lock);

    return 0;
}

static void deathadder3_5g_set_poll_rate(struct razer_mouse_device *device, unsigned short poll_rate)
{
    switch(poll_rate) {
    case 1000:
        device->da3_5g.poll = 1;
        break;
    case 500:
        device->da3_5g.poll = 2;
        break;
    case 125:
        device->da3_5g.poll = 3;
        break;
    default: // 500
        device->da3_5g.poll = 2;
        break;
    }

    mutex_lock(&device->lock);
    razer_send_control_msg_old_device(device->hdev, &device->da3_5g, 0x10, 0x00, sizeof(device->da3_5g), 3000);
    mutex_unlock(&device->lock);
}

static void deathadder3_5g_set_dpi(struct razer_mouse_device *device, unsigned short dpi)
{
    switch(dpi) {
    case 450:
        device->da3_5g.dpi = 4;
        break;
    case 900:
        device->da3_5g.dpi = 3;
        break;
    case 1800:
        device->da3_5g.dpi = 2;
        break;
    case 3500:
    default:
        device->da3_5g.dpi = 1;
        break;
    }

    mutex_lock(&device->lock);
    razer_send_control_msg_old_device(device->hdev, &device->da3_5g, 0x10, 0x00, sizeof(device->da3_5g), 3000);
    mutex_unlock(&device->lock);
}

static int orochi_2011_set_led_state(struct razer_mouse_device *device, unsigned char led_id, bool enabled)
{
    switch (led_id) {
    case SCROLL_WHEEL_LED:
        if (enabled) {
            device->orochi2011.led |= 0b00000001;
        } else {
            device->orochi2011.led &= 0b11111110;
        }
        break;
    case LOGO_LED:
        if (enabled) {
            device->orochi2011.led |= 0b00000010;
        } else {
            device->orochi2011.led &= 0b11111101;
        }
        break;
    default:
        hid_warn(device->hdev, "razermouse: Invalid led_id on Orochi 2011\n");
        return -EINVAL;
    }

    return 0;
}

/*
 * New functions
 */

/**
 * Read device file "version"
 *
 * Returns a string
 */
static ssize_t razer_attr_read_version(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sysfs_emit(buf, "%s\n", DRIVER_VERSION);
}

/**
 * Read device file "device_type"
 *
 * Returns friendly string of device type
 */
static ssize_t razer_attr_read_device_type(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);

    char *device_type;

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G:
        device_type = "Razer DeathAdder 3.5G";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G_BLACK:
        device_type = "Razer DeathAdder 3.5G Black";
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
        device_type = "Razer Mamba 2012 (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
        device_type = "Razer Mamba 2012 (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
        device_type = "Razer Mamba (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
        device_type = "Razer Mamba (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
        device_type = "Razer Mamba Tournament Edition";
        break;

    case USB_DEVICE_ID_RAZER_ABYSSUS:
        device_type = "Razer Abyssus 2014";
        break;

    case USB_DEVICE_ID_RAZER_ABYSSUS_1800:
        device_type = "Razer Abyssus 1800";
        break;

    case USB_DEVICE_ID_RAZER_ABYSSUS_2000:
        device_type = "Razer Abyssus 2000";
        break;

    case USB_DEVICE_ID_RAZER_IMPERATOR:
        device_type = "Razer Imperator 2012";
        break;

    case USB_DEVICE_ID_RAZER_OUROBOROS:
        device_type = "Razer Ouroboros";
        break;

    case USB_DEVICE_ID_RAZER_OROCHI_2011:
        device_type = "Razer Orochi 2011";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_2013:
        device_type = "Razer DeathAdder 2013";
        break;

    case USB_DEVICE_ID_RAZER_OROCHI_2013:
        device_type = "Razer Orochi 2013";
        break;

    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
        device_type = "Razer Orochi (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
        device_type = "Razer DeathAdder Chroma";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_HEX_RED:
        device_type = "Razer Naga Hex (Red)";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_HEX:
        device_type = "Razer Naga Hex";
        break;

    case USB_DEVICE_ID_RAZER_NAGA:
        device_type = "Razer Naga";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_2012:
        device_type = "Razer Naga 2012";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
        device_type = "Razer Naga Epic";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_2014:
        device_type = "Razer Naga 2014";
        break;

    case USB_DEVICE_ID_RAZER_TAIPAN:
        device_type = "Razer Taipan";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
        device_type = "Razer Naga Hex V2";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
        device_type = "Razer Naga Chroma";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_X:
        device_type = "Razer Naga X";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
        device_type = "Razer DeathAdder Elite";
        break;

    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
        device_type = "Razer Abyssus V2";
        break;

    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
        device_type = "Razer Diamondback Chroma";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
        device_type = "Razer DeathAdder 3500";
        break;

    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
        device_type = "Razer Lancehead (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
        device_type = "Razer Lancehead (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
        device_type = "Razer Lancehead Tournament Edition";
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
        device_type = "Razer Mamba Elite";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL:
        device_type = "Razer DeathAdder Essential";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_2021:
        device_type = "Razer DeathAdder Essential (2021)";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_TRINITY:
        device_type = "Razer Naga Trinity";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_1800:
        device_type = "Razer DeathAdder 1800";
        break;

    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
        device_type = "Razer Lancehead Wireless (Receiver)";
        break;

    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
        device_type = "Razer Lancehead Wireless (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
        device_type = "Razer Mamba Wireless (Receiver)";
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
        device_type = "Razer Mamba Wireless (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
        device_type = "Razer Abyssus Elite (D.Va Edition)";
        break;

    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
        device_type = "Razer Abyssus Essential";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_WHITE_EDITION:
        device_type = "Razer DeathAdder Essential (White Edition)";
        break;

    case USB_DEVICE_ID_RAZER_VIPER:
        device_type = "Razer Viper";
        break;

    case USB_DEVICE_ID_RAZER_VIPER_MINI:
        device_type = "Razer Viper Mini";
        break;

    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
        device_type = "Razer Viper Mini Signature Edition (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
        device_type = "Razer Viper Mini Signature Edition (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
        device_type = "Razer Viper Ultimate (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
        device_type = "Razer Viper Ultimate (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
        device_type = "Razer Viper V2 Pro (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
        device_type = "Razer Viper V2 Pro (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK:
        device_type = "Razer Basilisk";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
        device_type = "Razer Basilisk Essential";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
        device_type = "Razer Basilisk Ultimate (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
        device_type = "Razer Basilisk Ultimate (Receiver)";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_V2:
        device_type = "Razer Basilisk V2";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_V3:
        device_type = "Razer Basilisk V3";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
        device_type = "Razer DeathAdder V2";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
        device_type = "Razer DeathAdder V2 Pro (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
        device_type = "Razer DeathAdder V2 Pro (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_V3:
        device_type = "Razer DeathAdder V3";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
        device_type = "Razer DeathAdder V3 Pro (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
        device_type = "Razer DeathAdder V3 Pro (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
        device_type = "Razer DeathAdder V3 HyperSpeed (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
        device_type = "Razer DeathAdder V3 HyperSpeed (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
        device_type = "Razer HyperPolling Wireless Dongle";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
        device_type = "Razer Basilisk V3 Pro (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
        device_type = "Razer Basilisk V3 Pro (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
        device_type = "Razer Basilisk V3 35K";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
        device_type = "Razer Basilisk V3 Pro 35K (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
        device_type = "Razer Basilisk V3 Pro 35K (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
        device_type = "Razer Basilisk V3 Pro 35K Phantom Green Edition (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
        device_type = "Razer Basilisk V3 Pro 35K Phantom Green Edition (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
        device_type = "Razer DeathAdder V2 Mini";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_2000:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000_ALT:
        device_type = "Razer DeathAdder 2000";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
        device_type = "Razer DeathAdder V2 X HyperSpeed";
        break;

    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
        device_type = "Razer Atheris (Receiver)";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
        device_type = "Razer Basilisk X HyperSpeed";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
        device_type = "Razer Naga Left-Handed Edition 2020";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
        device_type = "Razer Naga Pro (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
        device_type = "Razer Naga Pro (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_VIPER_8K:
        device_type = "Razer Viper 8KHz";
        break;

    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
        device_type = "Razer Orochi V2 (Receiver)";
        break;

    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
        device_type = "Razer Orochi V2 2026 (Receiver)";
        break;

    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
        device_type = "Razer Orochi V2 (Bluetooth)";
        break;

    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
        device_type = "Razer Pro Click (Receiver)";
        break;

    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
        device_type = "Razer Pro Click (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
        device_type = "Razer Naga Epic Chroma";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
        device_type = "Razer Naga Epic Chroma Dock";
        break;

    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
        device_type = "Razer Pro Click Mini (Receiver)";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
        device_type = "Razer DeathAdder V2 Lite";
        break;

    case USB_DEVICE_ID_RAZER_COBRA:
        device_type = "Razer Cobra";
        break;

    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
        device_type = "Razer Cobra Pro (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
        device_type = "Razer Cobra Pro (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
        device_type = "Razer Cobra HyperSpeed (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
        device_type = "Razer Cobra HyperSpeed (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
        device_type = "Razer Viper V3 HyperSpeed";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
        device_type = "Razer Naga V2 HyperSpeed (Receiver)";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
        device_type = "Razer Basilisk V3 X HyperSpeed";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
        device_type = "Razer Basilisk Mobile (Receiver)";
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
        device_type = "Razer Basilisk Mobile (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
        device_type = "Razer DeathAdder V4 Pro (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
        device_type = "Razer DeathAdder V4 Pro (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
        device_type = "Razer Viper V4 Pro (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
        device_type = "Razer Viper V4 Pro (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
        device_type = "Razer Viper V3 Pro (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
        device_type = "Razer Viper V3 Pro (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
        device_type = "Razer Viper V3 Pro SE (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
        device_type = "Razer Viper V3 Pro SE (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
        device_type = "Razer Naga V2 Pro (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
        device_type = "Razer Naga V2 Pro (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
        device_type = "Razer Pro Click V2 Vertical Edition (Wireless)";
        break;

    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
        device_type = "Razer Pro Click V2 Vertical Edition (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
        device_type = "Razer Pro Click V2 (Wired)";
        break;

    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        device_type = "Razer Pro Click V2 (Wireless)";
        break;

    default:
        device_type = "Unknown Device";
    }

    return sysfs_emit(buf, "%s\n", device_type);
}

/**
 * Read device file "get_firmware_version"
 *
 * Returns a string
 */
static ssize_t razer_attr_read_firmware_version(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    request = razer_chroma_standard_get_firmware_version();

    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_OROCHI_2011:  // Orochi 2011 doesn't have FW
        return sysfs_emit(buf, "v%d.%d\n", 9, 99);
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G: // DA don't think supports fw, its proper old
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G_BLACK:
        return sysfs_emit(buf, "v%d.%d\n", 0x01, 0x00);
        break;

    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
        request.transaction_id.id = 0x3f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_ABYSSUS_1800:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_2012:
    case USB_DEVICE_ID_RAZER_IMPERATOR:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_TAIPAN:
    case USB_DEVICE_ID_RAZER_NAGA_HEX_RED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2013:
    case USB_DEVICE_ID_RAZER_DEATHADDER_1800:
    case USB_DEVICE_ID_RAZER_OROCHI_2013:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_NAGA_2014:
    case USB_DEVICE_ID_RAZER_NAGA_HEX:
    case USB_DEVICE_ID_RAZER_ABYSSUS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000_ALT:
    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_ABYSSUS_2000:
    case USB_DEVICE_ID_RAZER_NAGA_TRINITY:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_WHITE_EDITION:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_2021:
    case USB_DEVICE_ID_RAZER_COBRA:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: firmware_version not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return sysfs_emit(buf, "v%d.%d\n", response.arguments[0], response.arguments[1]);
}

/**
 * Write device file "test"
 *
 * Writes the colour segments on the mouse.
 */
static ssize_t razer_attr_write_test(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned char enabled;
    int err;

    err = kstrtou8(buf, 0, &enabled);
    if (err < 0)
        return err;

    request = razer_chroma_standard_set_led_state(VARSTORE, LOGO_LED, enabled);
    request.transaction_id.id = 0xFF;

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "mode_none"
 *
 * No effect is activated whenever this file is written to
 */
static ssize_t razer_attr_write_matrix_effect_none(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
        request = razer_chroma_extended_matrix_effect_none(VARSTORE, ZERO_LED);
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS: // TODO: this is probably wrong?
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED: // TODO: this is probably wrong?
        request = razer_chroma_standard_matrix_effect_none();
        request.transaction_id.id = 0xFF;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
        request = razer_naga_trinity_effect_none();
        request.transaction_id.id = 0x1f;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_none not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "mode_custom"
 *
 * Sets the mouse to custom mode whenever the file is written to
 */
static ssize_t razer_attr_write_matrix_effect_custom(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2: // TODO look into this think its extended effects
        request = razer_chroma_standard_matrix_effect_custom_frame(NOSTORE);
        request.transaction_id.id = 0x3f;
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
        request = razer_chroma_extended_matrix_effect_custom_frame();
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_extended_matrix_effect_custom_frame();
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
        request = razer_chroma_standard_matrix_effect_custom_frame(NOSTORE);
        request.transaction_id.id = 0x80;
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
        request = razer_chroma_standard_matrix_effect_custom_frame(NOSTORE);
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_custom not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "mode_static"
 *
 * Set the mouse to static mode when 3 RGB bytes are written
 */
static ssize_t razer_attr_write_matrix_effect_static(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    if (count != 3) {
        dev_warn(dev, "razermouse: Static mode only accepts RGB (3byte)\n");
        return -EINVAL;
    }

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_TRINITY:
        // Some sort of mode switcher required after initialization and before color switching
        request = get_razer_report(0x0f, 0x02, 0x06);
        request.arguments[0] = 0x00;
        request.arguments[1] = 0x00;
        request.arguments[2] = 0x08;
        request.arguments[3] = 0x00;
        request.arguments[4] = 0x00;
        request.arguments[5] = 0x00;
        request.transaction_id.id = 0x1f;

        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;

        request = razer_naga_trinity_effect_static((struct razer_rgb*)&buf[0]);
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
        // Mode switcher required before color switching
        request = get_razer_report(0x0f, 0x02, 0x06);
        request.arguments[2] = 0x08;
        request.transaction_id.id = 0x1f;

        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;

        request = razer_basilisk_mobile_effect_static((struct razer_rgb*)&buf[0]);
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_extended_matrix_effect_static(VARSTORE, ZERO_LED, (struct razer_rgb*)&buf[0]);
        request.transaction_id.id = 0x1f;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_static not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "mode_wave"
 *
 * When 1 is written (as a character, 0x31) the wave effect is displayed moving up the mouse
 * if 2 is written (0x32) then the wave effect goes down
 */
static ssize_t razer_attr_write_matrix_effect_wave(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned char direction;
    int err;

    err = kstrtou8(buf, 0, &direction);
    if (err < 0)
        return err;

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_extended_matrix_effect_wave(VARSTORE, ZERO_LED, direction);
        request.transaction_id.id = 0x1f;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_wave not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "mode_spectrum"
 *
 * Spectrum effect mode is activated whenever the file is written to
 */
static ssize_t razer_attr_write_matrix_effect_spectrum(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
        request = razer_naga_trinity_effect_spectrum();
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
        request = razer_chroma_mouse_extended_matrix_effect_spectrum(VARSTORE, BACKLIGHT_LED);
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_extended_matrix_effect_spectrum(VARSTORE, ZERO_LED);
        request.transaction_id.id = 0x1f;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_spectrum not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "mode_reactive"
 *
 * Sets reactive mode when this file is written to. A speed byte and 3 RGB bytes should be written
 */
static ssize_t razer_attr_write_matrix_effect_reactive(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned char speed;
    int err;

    if (count != 4) {
        dev_warn(dev, "razermouse: Reactive only accepts Speed, RGB (4byte)\n");
        return -EINVAL;
    }

    speed = (unsigned char)buf[0];

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_mouse_extended_matrix_effect_reactive(VARSTORE, BACKLIGHT_LED, speed, (struct razer_rgb*)&buf[1]);
        request.transaction_id.id = 0x1f;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_reactive not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "mode_breath"
 *
 * Sets breathing mode by writing 1, 3 or 6 bytes
 */
static ssize_t razer_attr_write_matrix_effect_breath(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
        switch(count) {
        case 3: // Single colour mode
            request = razer_naga_trinity_effect_breathing_single((struct razer_rgb*)&buf[0]);
            request.transaction_id.id = 0x1f;
            break;

        case 6: // Dual colour mode
            request = razer_naga_trinity_effect_breathing_dual((struct razer_rgb*)&buf[0], (struct razer_rgb*)&buf[3]);
            request.transaction_id.id = 0x1f;
            break;

        default: // "Random" colour mode
            request = razer_naga_trinity_effect_breathing_random();
            request.transaction_id.id = 0x1f;
            break;
        }
        break;

    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        switch(count) {
        case 3: // Single colour mode
            request = razer_chroma_mouse_extended_matrix_effect_breathing_single(VARSTORE, BACKLIGHT_LED, (struct razer_rgb*)&buf[0]);
            request.transaction_id.id = 0x1f;
            break;

        case 6: // Dual colour mode
            request = razer_chroma_mouse_extended_matrix_effect_breathing_dual(VARSTORE, BACKLIGHT_LED, (struct razer_rgb*)&buf[0], (struct razer_rgb*)&buf[3]);
            request.transaction_id.id = 0x1f;
            break;

        default: // "Random" colour mode
            request = razer_chroma_mouse_extended_matrix_effect_breathing_random(VARSTORE, BACKLIGHT_LED);
            request.transaction_id.id = 0x1f;
            break;
        }
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_breath not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Read device file "get_serial"
 *
 * Returns a string
 */
static ssize_t razer_attr_read_device_serial(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    char serial_string[23];
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    request = razer_chroma_standard_get_serial();

    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_OROCHI_2011:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G_BLACK:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED: // Doesn't have proper serial
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
        return sysfs_emit(buf, "%s\n", device->serial);
        break;

    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
        request.transaction_id.id = 0x3f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_X:
        request.transaction_id.id = 0x08;
        break;

    case USB_DEVICE_ID_RAZER_NAGA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_ABYSSUS_1800:
    case USB_DEVICE_ID_RAZER_NAGA_2012:
    case USB_DEVICE_ID_RAZER_IMPERATOR:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_TAIPAN:
    case USB_DEVICE_ID_RAZER_NAGA_HEX_RED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2013:
    case USB_DEVICE_ID_RAZER_DEATHADDER_1800:
    case USB_DEVICE_ID_RAZER_OROCHI_2013:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_NAGA_2014:
    case USB_DEVICE_ID_RAZER_NAGA_HEX:
    case USB_DEVICE_ID_RAZER_ABYSSUS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000_ALT:
    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_ABYSSUS_2000:
    case USB_DEVICE_ID_RAZER_NAGA_TRINITY:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_WHITE_EDITION:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_2021:
    case USB_DEVICE_ID_RAZER_COBRA:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: device_serial not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    memcpy(serial_string, response.arguments, 22);
    serial_string[22] = '\0';

    return sysfs_emit(buf, "%s\n", serial_string);
}

/**
 * Read device file "get_battery"
 *
 * Returns an integer which needs to be scaled from 0-255 -> 0-100
 */
static ssize_t razer_attr_read_charge_level(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    request = razer_chroma_misc_get_battery_level();

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
        request.transaction_id.id = 0x3f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: charge_level not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return sysfs_emit(buf, "%d\n", response.arguments[1]);
}

/**
 * Read device file "is_charging"
 *
 * Returns 0 when not charging, 1 when charging
 */
static ssize_t razer_attr_read_charge_status(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    request = razer_chroma_misc_get_charging_status();

    switch (device->usb_pid) {
    // Wireless mice that don't support is_charging
    // Use AA batteries
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
        return sysfs_emit(buf, "0\n");
        break;

    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
        request.transaction_id.id = 0x3f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: charge_status not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return sysfs_emit(buf, "%d\n", response.arguments[1]);
}

/**
 * Write device file "set_charging_effect"
 *
 * Sets charging effect.
 */
static ssize_t razer_attr_write_charge_effect(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    if (count != 1) {
        dev_warn(dev, "razermouse: Incorrect number of bytes for setting the charging effect\n");
        return -EINVAL;
    }

    request = razer_chroma_misc_set_dock_charge_type(buf[0]);
    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: charge_effect not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "set_charging_colour"
 *
 * Sets charging colour using 3 RGB bytes
 */
static ssize_t razer_attr_write_charge_colour(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    // First enable static charging effect
    request = razer_chroma_misc_set_dock_charge_type(0x01);
    request.transaction_id.id = 0xFF;

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    if (count != 3) {
        dev_warn(dev, "razermouse: Charging colour mode only accepts RGB (3byte)\n");
        return -EINVAL;
    }

    request = razer_chroma_standard_set_led_rgb(NOSTORE, BATTERY_LED, (struct razer_rgb*)&buf[0]);
    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: charge_colour not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Read device file "poll_rate"
 *
 * Returns a string
 */
static ssize_t razer_attr_read_poll_rate(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned short polling_rate = 0;
    int err;

    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G_BLACK:
        switch(device->da3_5g.poll) {
        case 0x01:
            polling_rate = 1000;
            break;
        case 0x02:
            polling_rate = 500;
            break;
        case 0x03:
            polling_rate = 125;
            break;
        }
        return sysfs_emit(buf, "%d\n", polling_rate);
        break;

    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
        request = razer_chroma_misc_get_polling_rate();
        request.transaction_id.id = 0x3f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_misc_get_polling_rate();
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
        request = razer_chroma_misc_get_polling_rate2();
        request.transaction_id.id = 0x1f;

        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;

        switch(response.arguments[1]) {
        case 0x01:
            polling_rate = 8000;
            break;
        case 0x02:
            polling_rate = 4000;
            break;
        case 0x04:
            polling_rate = 2000;
            break;
        case 0x08:
            polling_rate = 1000;
            break;
        case  0x10:
            polling_rate = 500;
            break;
        case  0x40:
            polling_rate = 125;
            break;
        }

        return sysfs_emit(buf, "%d\n", polling_rate);

    case USB_DEVICE_ID_RAZER_OROCHI_2011:
    case USB_DEVICE_ID_RAZER_NAGA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_ABYSSUS_1800:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_2012:
    case USB_DEVICE_ID_RAZER_IMPERATOR:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_TAIPAN:
    case USB_DEVICE_ID_RAZER_NAGA_HEX_RED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2013:
    case USB_DEVICE_ID_RAZER_DEATHADDER_1800:
    case USB_DEVICE_ID_RAZER_OROCHI_2013:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_NAGA_2014:
    case USB_DEVICE_ID_RAZER_NAGA_HEX:
    case USB_DEVICE_ID_RAZER_ABYSSUS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000_ALT:
    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_ABYSSUS_2000:
    case USB_DEVICE_ID_RAZER_NAGA_TRINITY:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_WHITE_EDITION:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_2021:
    case USB_DEVICE_ID_RAZER_COBRA:
        request = razer_chroma_misc_get_polling_rate();
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: poll_rate not supported for this model\n");
        return -EINVAL;
    }

    // XXX Clean up this special case for Orochi
    if(device->usb_pid == USB_DEVICE_ID_RAZER_OROCHI_2011) {
        response.arguments[0] = device->orochi2011.poll;
    } else {
        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;
    }

    switch(response.arguments[0]) {
    case 0x01:
        polling_rate = 1000;
        break;
    case  0x02:
        polling_rate = 500;
        break;
    case  0x08:
        polling_rate = 125;
        break;
    }

    return sysfs_emit(buf, "%d\n", polling_rate);
}

/**
 * Write device file "poll_rate"
 *
 * Sets the poll rate
 */
static ssize_t razer_attr_write_poll_rate(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned short polling_rate;
    int err;

    err = kstrtou16(buf, 0, &polling_rate);
    if (err < 0)
        return err;

    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G_BLACK:
        deathadder3_5g_set_poll_rate(device, polling_rate);
        return count;

    case USB_DEVICE_ID_RAZER_OROCHI_2011:
        device->orochi2011.poll = polling_rate;
        request = razer_chroma_misc_set_orochi2011_poll_dpi(device->orochi2011.poll, device->orochi2011.dpi, device->orochi2011.dpi);
        request.transaction_id.id = 0xFF;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
        request = razer_chroma_misc_set_polling_rate(polling_rate);
        request.transaction_id.id = 0x3f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_misc_set_polling_rate(polling_rate);
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
        request = razer_chroma_misc_set_polling_rate2(polling_rate, 0x00);
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_ABYSSUS_1800:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_2012:
    case USB_DEVICE_ID_RAZER_IMPERATOR:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_TAIPAN:
    case USB_DEVICE_ID_RAZER_NAGA_HEX_RED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2013:
    case USB_DEVICE_ID_RAZER_DEATHADDER_1800:
    case USB_DEVICE_ID_RAZER_OROCHI_2013:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_NAGA_2014:
    case USB_DEVICE_ID_RAZER_NAGA_HEX:
    case USB_DEVICE_ID_RAZER_ABYSSUS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000_ALT:
    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_ABYSSUS_2000:
    case USB_DEVICE_ID_RAZER_NAGA_TRINITY:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_WHITE_EDITION:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_2021:
    case USB_DEVICE_ID_RAZER_COBRA:
        request = razer_chroma_misc_set_polling_rate(polling_rate);
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: poll_rate not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    // For certain devices, Razer sends each request once with 0x00 and once with 0x01
    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
        request = razer_chroma_misc_set_polling_rate2(polling_rate, 0x01);
        request.transaction_id.id = 0xFF;
        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;
        break;
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
        request = razer_chroma_misc_set_polling_rate2(polling_rate, 0x01);
        request.transaction_id.id = 0x1F;
        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;
        break;
    }

    return count;
}

/**
 * Write device file "matrix_brightness"
 *
 * Sets the brightness to the ASCII number written to this file.
 */

static ssize_t razer_attr_write_matrix_brightness(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned char brightness;
    int err;

    err = kstrtou8(buf, 0, &brightness);
    if (err < 0)
        return err;

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
        request = razer_chroma_misc_set_dock_brightness(brightness);
        request.transaction_id.id = 0xFF;
        break;
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED: // TODO: Migrate to backlight_led_brightness
        request = razer_chroma_standard_set_led_brightness(VARSTORE, BACKLIGHT_LED, brightness);
        request.transaction_id.id = 0xFF;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_extended_matrix_brightness(VARSTORE, ZERO_LED, brightness);
        request.transaction_id.id = 0x1F;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_TRINITY:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
        request = razer_chroma_extended_matrix_brightness(VARSTORE, ZERO_LED, brightness);
        request.transaction_id.id = 0x3F;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_brightness not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Read device file "matrix_brightness"
 *
 * Returns a string
 */
static ssize_t razer_attr_read_matrix_brightness(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned char brightness_index = 0x02;
    int err;

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
        request = razer_chroma_misc_get_dock_brightness();
        request.transaction_id.id = 0xFF;
        brightness_index = 0x00;
        break;
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED: // TODO: Migrate to backlight_led_brightness
        request = razer_chroma_standard_get_led_brightness(VARSTORE, BACKLIGHT_LED);
        request.transaction_id.id = 0xFF;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_extended_matrix_get_brightness(VARSTORE, ZERO_LED);
        request.transaction_id.id = 0x1F;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_TRINITY:
        request = razer_chroma_extended_matrix_get_brightness(VARSTORE, ZERO_LED);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
        request = razer_chroma_extended_matrix_get_brightness(VARSTORE, ZERO_LED);
        request.transaction_id.id = 0x1F;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_brightness not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    if (response.status != RAZER_CMD_SUCCESSFUL) {
        return 0;
    }
    // Brightness is at arg[0] for dock and arg[1] for led_brightness
    return sysfs_emit(buf, "%d\n", response.arguments[brightness_index]);
}

/**
 * Write device file "set_mouse_dpi"
 *
 * Sets the mouse DPI to the unsigned short integer written to this file.
 */
static ssize_t razer_attr_write_dpi(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned short dpi_x;
    unsigned short dpi_y;
    unsigned char dpi_x_byte;
    unsigned char dpi_y_byte;
    unsigned char varstore;
    int err;

    // So far I think imperator uses varstore
    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G_BLACK:
        if(count == 2) {
            dpi_x = (buf[0] << 8) | (buf[1] & 0xFF); // TODO make convenience function
            deathadder3_5g_set_dpi(device, dpi_x);
        } else {
            dev_warn(dev, "razermouse: DPI requires 2 bytes\n");
            return -EINVAL;
        }
        return count;
        break;

    // Damn naga hex only uses 1 byte per x, y dpi
    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_NAGA_HEX_RED:
    case USB_DEVICE_ID_RAZER_NAGA_HEX:
    case USB_DEVICE_ID_RAZER_NAGA:
    case USB_DEVICE_ID_RAZER_NAGA_2012:
    case USB_DEVICE_ID_RAZER_ABYSSUS_1800:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2013:
    case USB_DEVICE_ID_RAZER_DEATHADDER_1800:
        if(count == 1) {
            dpi_x_byte = buf[0];
            dpi_y_byte = buf[0];
        } else if (count == 2) {
            dpi_x_byte = buf[0];
            dpi_y_byte = buf[1];
        } else {
            dev_warn(dev, "razermouse: DPI requires 1 byte or 2 bytes\n");
            return -EINVAL;
        }

        request = razer_chroma_misc_set_dpi_xy_byte(dpi_x_byte, dpi_y_byte);
        request.transaction_id.id = 0xFF;
        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;
        return count;

    case USB_DEVICE_ID_RAZER_OROCHI_2011:
        if(count == 1) {
            dpi_x_byte = buf[0];
            dpi_y_byte = buf[0];
        } else if (count == 2) {
            dpi_x_byte = buf[0];
            dpi_y_byte = buf[1];
        } else {
            dev_warn(dev, "razermouse: DPI requires 1 byte or 2 bytes\n");
            return -EINVAL;
        }
        device->orochi2011.dpi = dpi_x_byte;

        request = razer_chroma_misc_set_orochi2011_poll_dpi(device->orochi2011.poll, dpi_x_byte, dpi_y_byte);
        request.transaction_id.id = 0xFF;
        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;
        return count;

    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_OROCHI_2013:
    case USB_DEVICE_ID_RAZER_IMPERATOR:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
        varstore = VARSTORE;
        break;

    default:
        varstore = NOSTORE;
        break;
    }

    if (count != 2 && count != 4) {
        dev_warn(dev, "razermouse: DPI requires 2 bytes or 4 bytes\n");
        return -EINVAL;
    }

    if (count == 2) {
        dpi_x = (buf[0] << 8) | (buf[1] & 0xFF); // TODO make convenience function
        request = razer_chroma_misc_set_dpi_xy(varstore, dpi_x, dpi_x);

    } else if(count == 4) {
        dpi_x = (buf[0] << 8) | (buf[1] & 0xFF); // Apparently the char buffer is rubbish, as buf[1] somehow can equal FFFFFF80????
        dpi_y = (buf[2] << 8) | (buf[3] & 0xFF);

        request = razer_chroma_misc_set_dpi_xy(varstore, dpi_x, dpi_y);
    }

    switch(device->usb_pid) { // New devices set the device ID properly
    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
        request.transaction_id.id = 0x3f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_IMPERATOR:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_TAIPAN:
    case USB_DEVICE_ID_RAZER_OROCHI_2013:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_NAGA_2014:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000_ALT:
    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_ABYSSUS_2000:
    case USB_DEVICE_ID_RAZER_NAGA_TRINITY:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_WHITE_EDITION:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_2021:
    case USB_DEVICE_ID_RAZER_COBRA:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: dpi not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Read device file "dpi"
 *
 * Gets the mouse DPI to the unsigned short integer written to this file.
 */
static ssize_t razer_attr_read_dpi(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned short dpi_x;
    unsigned short dpi_y;
    int err;

    // So far I think imperator uses varstore
    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G_BLACK:
        switch(device->da3_5g.dpi) {
        case 0x04:
            dpi_x = 450;
            break;
        case 0x03:
            dpi_x = 900;
            break;
        case 0x02:
            dpi_x = 1800;
            break;
        case 0x01:
        default:
            dpi_x = 3500;
            break;
        }
        return sysfs_emit(buf, "%u\n", dpi_x);
        break;

    case USB_DEVICE_ID_RAZER_OROCHI_2011:
        return sysfs_emit(buf, "%u:%u\n", device->orochi2011.dpi, device->orochi2011.dpi);
        break;

    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_NAGA_HEX_RED:
    case USB_DEVICE_ID_RAZER_NAGA_HEX:
    case USB_DEVICE_ID_RAZER_NAGA:
    case USB_DEVICE_ID_RAZER_NAGA_2012:
    case USB_DEVICE_ID_RAZER_ABYSSUS_1800:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2013:
    case USB_DEVICE_ID_RAZER_DEATHADDER_1800:
        request = razer_chroma_misc_get_dpi_xy_byte();
        request.transaction_id.id = 0xFF;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_misc_get_dpi_xy(NOSTORE);
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_OROCHI_2013:
    case USB_DEVICE_ID_RAZER_IMPERATOR:
        request = razer_chroma_misc_get_dpi_xy(VARSTORE);
        request.transaction_id.id = 0xFF;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
        request = razer_chroma_misc_get_dpi_xy(NOSTORE);
        request.transaction_id.id = 0x3f;
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_TAIPAN:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_NAGA_2014:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000_ALT:
    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_ABYSSUS_2000:
    case USB_DEVICE_ID_RAZER_NAGA_TRINITY:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_WHITE_EDITION:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_2021:
    case USB_DEVICE_ID_RAZER_COBRA:
        request = razer_chroma_misc_get_dpi_xy(NOSTORE);
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: dpi not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    // Byte, Byte for DPI not Short, Short
    if (device->usb_pid == USB_DEVICE_ID_RAZER_NAGA_HEX ||
        device->usb_pid == USB_DEVICE_ID_RAZER_NAGA_HEX_RED ||
        device->usb_pid == USB_DEVICE_ID_RAZER_NAGA ||
        device->usb_pid == USB_DEVICE_ID_RAZER_NAGA_2012 ||
        device->usb_pid == USB_DEVICE_ID_RAZER_DEATHADDER_2013 ||
        device->usb_pid == USB_DEVICE_ID_RAZER_NAGA_EPIC ||
        device->usb_pid == USB_DEVICE_ID_RAZER_ABYSSUS_1800) { // NagaHex is crap uses only byte for dpi
        dpi_x = response.arguments[0];
        dpi_y = response.arguments[1];
    } else {
        dpi_x = (response.arguments[1] << 8) | (response.arguments[2] & 0xFF); // Apparently the char buffer is rubbish, as buf[1] somehow can equal FFFFFF80????
        dpi_y = (response.arguments[3] << 8) | (response.arguments[4] & 0xFF);
    }

    return sysfs_emit(buf, "%u:%u\n", dpi_x, dpi_y);
}

/**
 * Write device file "scroll_mode"
 *
 * Sets the scroll mode of the mouse.
 */
static ssize_t razer_attr_write_scroll_mode(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned int scroll_mode;
    int err;

    if (kstrtouint(buf, 0, &scroll_mode) < 0 || scroll_mode > 1)
        return -EINVAL;

    request = razer_chroma_misc_set_scroll_mode(scroll_mode);
    request.transaction_id.id = 0x1f;

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Read device file "scroll_mode"
 *
 * Gets the scroll wheel mode from the mouse.
 */
static ssize_t razer_attr_read_scroll_mode(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    request = razer_chroma_misc_get_scroll_mode();
    request.transaction_id.id = 0x1f;

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return sysfs_emit(buf, "%d\n", response.arguments[1]);
}

/**
 * Write device file "scroll_acceleration"
 *
 * Sets the scroll acceleration mode of the mouse.
 */
static ssize_t razer_attr_write_scroll_acceleration(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    bool acceleration;
    int err;

    if (kstrtobool(buf, &acceleration) < 0)
        return -EINVAL;

    request = razer_chroma_misc_set_scroll_acceleration(acceleration);
    request.transaction_id.id = 0x1f;

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Read device file "scroll_acceleration"
 *
 * Gets the scroll acceleration mode of the mouse.
 */
static ssize_t razer_attr_read_scroll_acceleration(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    request = razer_chroma_misc_get_scroll_acceleration();
    request.transaction_id.id = 0x1f;

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return sysfs_emit(buf, "%d\n", response.arguments[1]);
}

/**
 * Write device file "scroll_smart_reel"
 *
 * Sets the scroll wheel "smart reel" mode of the mouse.
 */
static ssize_t razer_attr_write_scroll_smart_reel(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    bool smart_reel;
    int err;

    if (kstrtobool(buf, &smart_reel) < 0)
        return -EINVAL;

    request = razer_chroma_misc_set_scroll_smart_reel(smart_reel);
    request.transaction_id.id = 0x1f;

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Read device file "scroll_smart_reel"
 *
 * Gets the scroll wheel "smart reel" state from the mouse.
 */
static ssize_t razer_attr_read_scroll_smart_reel(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    request = razer_chroma_misc_get_scroll_smart_reel();
    request.transaction_id.id = 0x1f;

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return sysfs_emit(buf, "%d\n", response.arguments[1]);
}

static ssize_t razer_attr_write_tilt_hwheel(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    unsigned int tilt_hwheel;
    if (kstrtouint(buf, 0, &tilt_hwheel) < 0)
        return -EINVAL;
    device->tilt_hwheel = !!tilt_hwheel;
    return count;
}

static ssize_t razer_attr_read_tilt_hwheel(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    return sysfs_emit(buf, "%u\n", device->tilt_hwheel);
}

static ssize_t razer_attr_write_tilt_repeat(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    unsigned int tilt_repeat;
    if (kstrtouint(buf, 0, &tilt_repeat) < 0)
        return -EINVAL;
    device->tilt_repeat = tilt_repeat;
    return count;
}

static ssize_t razer_attr_read_tilt_repeat(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    return sysfs_emit(buf, "%u\n", device->tilt_repeat);
}

static ssize_t razer_attr_write_tilt_repeat_delay(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    unsigned int tilt_repeat_delay;
    if (kstrtouint(buf, 0, &tilt_repeat_delay) < 0)
        return -EINVAL;
    device->tilt_repeat_delay = tilt_repeat_delay;
    return count;
}

static ssize_t razer_attr_read_tilt_repeat_delay(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    return sysfs_emit(buf, "%u\n", device->tilt_repeat_delay);
}

/**
 * Write device file "dpi_stages"
 *
 * Sets the mouse DPI stage.
 * The number of DPI stages is hard limited by RAZER_MOUSE_MAX_DPI_STAGES.
 *
 * Each DPI stage is described by 4 bytes:
 *   - 2 bytes (unsigned short) for x-axis DPI
 *   - 2 bytes (unsigned short) for y-axis DPI
 *
 * buf is expected to contain the following data:
 *   - 1 byte: active DPI stage number
 *   - n*4 bytes: n DPI stages
 *
 * The active DPI stage number is expected to be >= 1 and <= n.
 * If count is not exactly 1+n*4 then n will be rounded down and the residual
 * bytes will be ignored.
 *
 * Example: let's say you want to set the following DPI stages:
 *  (800, 800), (1800, 1800), (3600, 3200)  // (DPI X, DPI Y)
 *  And the second stage to be active.
 *
 * You have to write to this file 1 byte and 6 unsigned shorts (big endian) = 13 bytes:
 *   Active stage: 2
 *   DPIs:          | 800 | 800 | 1800 | 1800 | 3600 | 3200
 *   Bytes (hex): 02 03 20 03 02 07 08  07 08  0e 10  0c 80
 */
static ssize_t razer_attr_write_dpi_stages(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned short dpi[2 * RAZER_MOUSE_MAX_DPI_STAGES] = {0};
    unsigned char stages_count = 0;
    unsigned char active_stage;
    size_t remaining = count;
    int err;

    if (remaining < 5) {
        dev_err(dev, "razermouse: At least one DPI stage expected\n");
        return -EINVAL;
    }

    active_stage = buf[0];
    buf++;
    remaining--;

    if (active_stage < 1) {
        dev_err(dev, "razermouse: Invalid active DPI stage: %u < 1\n", active_stage);
        return -EINVAL;
    }

    while (stages_count < RAZER_MOUSE_MAX_DPI_STAGES && remaining >= 4) {
        // DPI X
        dpi[stages_count * 2]     = (buf[0] << 8) | (buf[1] & 0xFF);

        // DPI Y
        dpi[stages_count * 2 + 1] = (buf[2] << 8) | (buf[3] & 0xFF);

        stages_count += 1;
        buf += 4;
        remaining -= 4;
    }

    if (active_stage > stages_count) {
        dev_err(dev, "razermouse: Invalid active DPI stage: %u > %u\n", active_stage, stages_count);
        return -EINVAL;
    }

    request = razer_chroma_misc_set_dpi_stages(VARSTORE, stages_count, active_stage, dpi);

    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_COBRA:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: dpi_stages not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    // Always return count, otherwise some programs can enter an infinite loop.
    // Example:
    // Program writes 7 bytes to dpi_stages. 4 bytes will be parsed as
    // the first DPI stage and 3 will be left unprocessed because they are less
    // than 4. The program will try to write the 3 bytes again but this
    // function will always return 0, throwing the program into a loop.
    return count;
}

/**
 * Read device file "dpi_stages"
 *
 * Writes the DPI stages array to buf.
 *
 * Each DPI stage is described by 4 bytes:
 *   - 2 bytes (unsigned short) for x-axis DPI
 *   - 2 bytes (unsigned short) for y-axis DPI
 *
 * Always writes 1+n*4 bytes:
 *   - 1 byte: active DPI stage number, >= 0 and <= n.
 *   - n*4 bytes: n DPI stages.
 */
static ssize_t razer_attr_read_dpi_stages(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned char stages_count;
    ssize_t count;                 // bytes written
    unsigned int i;                // iterator over stages_count
    unsigned char *args;           // pointer to the next dpi value in response.arguments
    int err;

    request = razer_chroma_misc_get_dpi_stages(VARSTORE);

    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_COBRA:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: dpi_stages not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    // Response format (hex):
    // 01    varstore
    // 02    active DPI stage
    // 04    number of stages = 4
    //
    // 01    first DPI stage
    // 03 20 first stage DPI X = 800
    // 03 20 first stage DPI Y = 800
    // 00 00 reserved
    //
    // 02    second DPI stage
    // 07 08 second stage DPI X = 1800
    // 07 08 second stage DPI Y = 1800
    // 00 00 reserved
    //
    // 03    third DPI stage
    // ...

    stages_count = response.arguments[2];

    buf[0] = response.arguments[1];

    count = 1;
    args = response.arguments + 4;
    for (i = 0; i < stages_count; i++) {
        // Check that we don't read past response.data_size
        if (args + 4 > response.arguments + response.data_size) {
            break;
        }

        memcpy(buf + count, args, 4);
        count += 4;
        args += 7;
    }

    return count;
}

/**
 * Read device file "device_idle_time"
 *
 * Gets the time this device will go into powersave as a number of seconds.
 */
static ssize_t razer_attr_read_device_idle_time(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned short idle_time = 0;
    int err;

    request = razer_chroma_misc_get_idle_time();

    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: device_idle_time not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    idle_time = (response.arguments[0] << 8) | (response.arguments[1] & 0xFF);
    return sysfs_emit(buf, "%u\n", idle_time);
}

/**
 * Write device file "device_idle_time"
 *
 * Sets the idle time to the ASCII number written to this file.
 */
static ssize_t razer_attr_write_device_idle_time(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned short idle_time;
    int err;

    err = kstrtou16(buf, 0, &idle_time);
    if (err < 0)
        return err;

    request = razer_chroma_misc_set_idle_time(idle_time);

    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: device_idle_time not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Read device file "charge_low_threshold"
 */
static ssize_t razer_attr_read_charge_low_threshold(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    request = razer_chroma_misc_get_low_battery_threshold();

    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: charge_low_threshold not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return sysfs_emit(buf, "%d\n", response.arguments[0]);
}

/**
 * Write device file "charge_low_threshold"
 *
 * Sets the low battery blink threshold to the ASCII number written to this file.
 */
static ssize_t razer_attr_write_charge_low_threshold(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned char threshold;
    int err;

    err = kstrtou8(buf, 0, &threshold);
    if (err < 0)
        return err;

    request = razer_chroma_misc_set_low_battery_threshold(threshold);

    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: charge_low_threshold not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "matrix_custom_frame"
 *
 * Format
 * ROW_ID START_COL STOP_COL RGB...
 */
static ssize_t razer_attr_write_matrix_custom_frame(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    size_t offset = 0;
    unsigned char row_id, start_col, stop_col;
    size_t row_length;
    int err;

    while(offset < count) {
        if(offset + 3 > count) {
            dev_err(dev, "razermouse: Wrong Amount of data provided: Should be ROW_ID, START_COL, STOP_COL, N_RGB\n");
            return -EINVAL;
        }

        row_id = buf[offset++];
        start_col = buf[offset++];
        stop_col = buf[offset++];

        // Mouse only has 1 row, row0 (pseudo row as the command actually doesn't take rows)
        if(row_id != 0) {
            dev_err(dev, "razermouse: Row ID must be 0\n");
            return -EINVAL;
        }

        // Validate parameters
        if(start_col > stop_col) {
            dev_err(dev, "razermouse: Start column (%u) is greater than end column (%u)\n", start_col, stop_col);
            return -EINVAL;
        }

        row_length = ((stop_col + 1) - start_col) * 3;

        // Make sure we actually got the data that was promised to us
        if(count < offset + row_length) {
            dev_err(dev, "razermouse: Not enough RGB to fill row (expecting %lu bytes of RGB data, got %lu)\n", row_length, (count - 3));
            return -EINVAL;
        }

        // dev_info(dev, "razermouse: Row ID: %u, Start: %u, Stop: %u, row length: %lu\n", row_id, start_col, stop_col, row_length);

        // Offset now at beginning of RGB data

        switch (device->usb_pid) {
        case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
            request = razer_chroma_standard_matrix_set_custom_frame(row_id, start_col, stop_col, (unsigned char*)&buf[offset]);
            request.transaction_id.id = 0x3f;
            break;

        case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
        case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
        case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
        case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
        case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
        case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
        case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
        case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
        case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
        case USB_DEVICE_ID_RAZER_BASILISK:
        case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
        case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
        case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
        case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
        case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
        case USB_DEVICE_ID_RAZER_VIPER:
        case USB_DEVICE_ID_RAZER_VIPER_MINI:
        case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
        case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
            request = razer_chroma_extended_matrix_set_custom_frame(row_id, start_col, stop_col, (unsigned char*)&buf[offset]);
            request.transaction_id.id = 0x3F;
            break;

        case USB_DEVICE_ID_RAZER_BASILISK_V2:
        case USB_DEVICE_ID_RAZER_BASILISK_V3:
        case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
        case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
        case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
        case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
        case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
        case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
        case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
        case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
            request = razer_chroma_extended_matrix_set_custom_frame(row_id, start_col, stop_col, (unsigned char*)&buf[offset]);
            request.transaction_id.id = 0x1f;
            break;

        case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
        case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
            request = razer_chroma_extended_matrix_set_custom_frame(row_id, start_col, stop_col, (unsigned char*)&buf[offset]);
            request.transaction_id.id = 0x1f;
            break;

        case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
        case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
            request = razer_chroma_misc_one_row_set_custom_frame(start_col, stop_col, (unsigned char*)&buf[offset]);
            request.transaction_id.id = 0x80;
            break;

        case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
        case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
            request = razer_chroma_misc_one_row_set_custom_frame(start_col, stop_col, (unsigned char*)&buf[offset]);
            request.transaction_id.id = 0xFF;
            break;

        case USB_DEVICE_ID_RAZER_NAGA_X:
        case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
        case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
        case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
        case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
        case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
        case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
            request = razer_chroma_extended_matrix_set_custom_frame2(row_id, start_col, stop_col, (unsigned char*)&buf[offset], 0);
            request.transaction_id.id = 0x1f;
            break;

        default:
            dev_warn(dev, "razermouse: matrix_custom_frame not supported for this model\n");
            return -EINVAL;
        }

        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;

        // *3 as its 3 bytes per col (RGB)
        offset += row_length;
    }

    return count;
}

/**
 * Write device file "device_mode"
 */
static ssize_t razer_attr_write_device_mode(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    if (count != 2) {
        dev_warn(dev, "razerkbd: Device mode only takes 2 bytes.\n");
        return -EINVAL;
    }

    request = razer_chroma_standard_set_device_mode(buf[0], buf[1]);

    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_OROCHI_2011:  // Doesn't have device mode
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G: // Doesn't support device mode, exit early
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G_BLACK:
        return count;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
        request.transaction_id.id = 0x3f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_ABYSSUS_1800:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_2012:
    case USB_DEVICE_ID_RAZER_IMPERATOR:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_TAIPAN:
    case USB_DEVICE_ID_RAZER_NAGA_HEX_RED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2013:
    case USB_DEVICE_ID_RAZER_DEATHADDER_1800:
    case USB_DEVICE_ID_RAZER_OROCHI_2013:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_NAGA_2014:
    case USB_DEVICE_ID_RAZER_NAGA_HEX:
    case USB_DEVICE_ID_RAZER_ABYSSUS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000_ALT:
    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_ABYSSUS_2000:
    case USB_DEVICE_ID_RAZER_NAGA_TRINITY:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_WHITE_EDITION:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_2021:
    case USB_DEVICE_ID_RAZER_COBRA:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: device_mode not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Read device file "device_mode"
 *
 * Returns a string
 */
static ssize_t razer_attr_read_device_mode(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    request = razer_chroma_standard_get_device_mode();

    switch(device->usb_pid) {
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G: // Doesn't support device mode, exit early
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G_BLACK:
    case USB_DEVICE_ID_RAZER_OROCHI_2011:
        return sysfs_emit(buf, "%d:%d\n", 0, 0);
        break;

    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
        request.transaction_id.id = 0x3f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_ATHERIS_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_RECEIVER:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_BLUETOOTH:
    case USB_DEVICE_ID_RAZER_OROCHI_V2_2026_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_RECEIVER:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRELESS_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_PRO_WIRED_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V3_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_MINI_RECEIVER:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_MOBILE_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V4_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_SE_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_NAGA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_ABYSSUS_1800:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_NAGA_2012:
    case USB_DEVICE_ID_RAZER_IMPERATOR:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_TAIPAN:
    case USB_DEVICE_ID_RAZER_NAGA_HEX_RED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2013:
    case USB_DEVICE_ID_RAZER_DEATHADDER_1800:
    case USB_DEVICE_ID_RAZER_OROCHI_2013:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_NAGA_2014:
    case USB_DEVICE_ID_RAZER_NAGA_HEX:
    case USB_DEVICE_ID_RAZER_ABYSSUS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000_ALT:
    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_ABYSSUS_2000:
    case USB_DEVICE_ID_RAZER_NAGA_TRINITY:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_WHITE_EDITION:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_2021:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_COBRA:
    case USB_DEVICE_ID_RAZER_NAGA_V2_HYPERSPEED_RECEIVER:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: device_mode not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    buf[0] = response.arguments[0];
    buf[1] = response.arguments[1];

    return 2;
}

/**
 * Common function to handle sysfs read LED brightness for a given led
 */
static ssize_t razer_attr_read_led_brightness(struct device *dev, struct device_attribute *attr, char *buf, unsigned char led_id)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
        request = razer_chroma_standard_get_led_brightness(VARSTORE, led_id);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_COBRA:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_extended_matrix_get_brightness(VARSTORE, led_id);
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_2021:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_WHITE_EDITION:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
        request = razer_chroma_extended_matrix_get_brightness(VARSTORE, led_id);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
        request = razer_chroma_standard_get_led_brightness(VARSTORE, led_id);
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: led_brightness not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return sysfs_emit(buf, "%d\n", response.arguments[2]);
}

/**
 * Common function to handle sysfs write LED brightness for a given led
 */
static ssize_t razer_attr_write_led_brightness(struct device *dev, struct device_attribute *attr, const char *buf, size_t count, unsigned char led_id)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned char brightness;
    int err;

    err = kstrtou8(buf, 0, &brightness);
    if (err < 0)
        return err;

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
        request = razer_chroma_standard_set_led_brightness(VARSTORE, led_id, brightness);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_COBRA:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_extended_matrix_brightness(VARSTORE, led_id, brightness);
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_2021:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_WHITE_EDITION:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
        request = razer_chroma_extended_matrix_brightness(VARSTORE, led_id, brightness);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000_ALT:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
        request = razer_chroma_standard_set_led_brightness(VARSTORE, led_id, brightness);
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: led_brightness not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Read device file "scroll_led_brightness"
 */
static ssize_t razer_attr_read_scroll_led_brightness(struct device *dev, struct device_attribute *attr, char *buf)
{
    return razer_attr_read_led_brightness(dev, attr, buf, SCROLL_WHEEL_LED);
}

/**
 * Write device file "scroll_led_brightness"
 */
static ssize_t razer_attr_write_scroll_led_brightness(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_led_brightness(dev, attr, buf, count, SCROLL_WHEEL_LED);
}

/**
 * Read device file "logo_led_brightness"
 */
static ssize_t razer_attr_read_logo_led_brightness(struct device *dev, struct device_attribute *attr, char *buf)
{
    return razer_attr_read_led_brightness(dev, attr, buf, LOGO_LED);
}

/**
 * Write device file "logo_led_brightness"
 */
static ssize_t razer_attr_write_logo_led_brightness(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_led_brightness(dev, attr, buf, count, LOGO_LED);
}

/**
 * Read device file "left_led_brightness"
 */
static ssize_t razer_attr_read_left_led_brightness(struct device *dev, struct device_attribute *attr, char *buf)
{
    return razer_attr_read_led_brightness(dev, attr, buf, LEFT_SIDE_LED);
}

/**
 * Write device file "left_led_brightness"
 */
static ssize_t razer_attr_write_left_led_brightness(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_led_brightness(dev, attr, buf, count, LEFT_SIDE_LED);
}

/**
 * Read device file "right_led_brightness"
 */
static ssize_t razer_attr_read_right_led_brightness(struct device *dev, struct device_attribute *attr, char *buf)
{
    return razer_attr_read_led_brightness(dev, attr, buf, RIGHT_SIDE_LED);
}

/**
 * Write device file "right_led_brightness"
 */
static ssize_t razer_attr_write_right_led_brightness(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_led_brightness(dev, attr, buf, count, RIGHT_SIDE_LED);
}

/**
 * Read device file "backlight_led_brightness"
 */
static ssize_t razer_attr_read_backlight_led_brightness(struct device *dev, struct device_attribute *attr, char *buf)
{
    return razer_attr_read_led_brightness(dev, attr, buf, BACKLIGHT_LED);
}

/**
 * Write device file "backlight_led_brightness"
 */
static ssize_t razer_attr_write_backlight_led_brightness(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_led_brightness(dev, attr, buf, count, BACKLIGHT_LED);
}

/**
 * Common function to handle sysfs write matrix_effect_wave for a given led
 */
static ssize_t razer_attr_write_matrix_effect_wave_common(struct device *dev, struct device_attribute *attr, const char *buf, size_t count, unsigned char led_id)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned char direction;
    int err;

    err = kstrtou8(buf, 0, &direction);
    if (err < 0)
        return err;

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
        request = razer_chroma_extended_matrix_effect_wave(VARSTORE, led_id, direction);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_extended_matrix_effect_wave(VARSTORE, led_id, direction);
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
        request = razer_chroma_standard_matrix_effect_wave(direction);
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_wave not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "scroll_mode_wave" (for extended mouse matrix effects)
 *
 * Wave effect mode is activated whenever the file is written to
 */
static ssize_t razer_attr_write_scroll_matrix_effect_wave(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_wave_common(dev, attr, buf, count, SCROLL_WHEEL_LED);
}

/**
 * Common function to handle sysfs write matrix_effect_spectrum for a given led
 */
static ssize_t razer_attr_write_matrix_effect_spectrum_common(struct device *dev, struct device_attribute *attr, const char *buf, size_t count, unsigned char led_id)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
        request = razer_chroma_standard_set_led_state(VARSTORE, led_id, true);
        request.transaction_id.id = 0x3F;
        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;

        request = razer_chroma_standard_set_led_effect(VARSTORE, led_id, CLASSIC_EFFECT_SPECTRUM);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
        request = razer_chroma_mouse_extended_matrix_effect_spectrum(VARSTORE, led_id);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
        request = razer_chroma_extended_matrix_effect_spectrum(VARSTORE, led_id);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_COBRA:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_extended_matrix_effect_spectrum(VARSTORE, led_id);
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
        request = razer_chroma_standard_matrix_effect_spectrum();
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_spectrum not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "scroll_mode_spectrum" (for extended mouse matrix effects)
 *
 * Spectrum effect mode is activated whenever the file is written to
 */
static ssize_t razer_attr_write_scroll_matrix_effect_spectrum(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_spectrum_common(dev, attr, buf, count, SCROLL_WHEEL_LED);
}

/**
 * Common function to handle sysfs write matrix_effect_reactive for a given led
 */
static ssize_t razer_attr_write_matrix_effect_reactive_common(struct device *dev, struct device_attribute *attr, const char *buf, size_t count, unsigned char led_id)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned char speed;
    int err;

    if (count != 4) {
        dev_warn(dev, "razermouse: Reactive only accepts Speed, RGB (4byte)\n");
        return -EINVAL;
    }

    speed = (unsigned char)buf[0];

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
        request = razer_chroma_mouse_extended_matrix_effect_reactive(VARSTORE, led_id, speed, (struct razer_rgb*)&buf[1]);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
        request = razer_chroma_extended_matrix_effect_reactive(VARSTORE, led_id, speed, (struct razer_rgb*)&buf[1]);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_extended_matrix_effect_reactive(VARSTORE, led_id, speed, (struct razer_rgb*)&buf[1]);
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
        request = razer_chroma_standard_matrix_effect_reactive(speed, (struct razer_rgb*)&buf[1]);
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_reactive not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "scroll_mode_reactive" (for extended mouse matrix effects)
 *
 * Sets reactive mode when this file is written to. A speed byte and 3 RGB bytes should be written
 */
static ssize_t razer_attr_write_scroll_matrix_effect_reactive(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_reactive_common(dev, attr, buf, count, SCROLL_WHEEL_LED);
}

/**
 * Common function to handle sysfs write matrix_effect_breath for a given led
 */
static ssize_t razer_attr_write_matrix_effect_breath_common(struct device *dev, struct device_attribute *attr, const char *buf, size_t count, unsigned char led_id)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2013:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
        if (count != 3) {
            dev_warn(dev, "razermouse: Static mode only accepts RGB (3byte)\n");
            return -EINVAL;
        }
        request = razer_chroma_standard_set_led_state(VARSTORE, led_id, true);
        request.transaction_id.id = 0x3F;
        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;

        request = razer_chroma_standard_set_led_rgb(VARSTORE, led_id, (struct razer_rgb*)&buf[0]);
        request.transaction_id.id = 0x3F;
        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;

        request = razer_chroma_standard_set_led_effect(VARSTORE, led_id, CLASSIC_EFFECT_BREATHING);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_2000:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000_ALT:
        /* Mono-color breath effect */
        request = razer_chroma_standard_set_led_state(VARSTORE, led_id, true);
        request.transaction_id.id = 0x3F;
        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;

        request = razer_chroma_standard_set_led_effect(VARSTORE, led_id, CLASSIC_EFFECT_BREATHING);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
        switch(count) {
        case 3: // Single colour mode
            request = razer_chroma_mouse_extended_matrix_effect_breathing_single(VARSTORE, led_id, (struct razer_rgb*)&buf[0]);
            break;

        case 6: // Dual colour mode
            request = razer_chroma_mouse_extended_matrix_effect_breathing_dual(VARSTORE, led_id, (struct razer_rgb*)&buf[0], (struct razer_rgb*)&buf[3]);
            break;

        default: // "Random" colour mode
            request = razer_chroma_mouse_extended_matrix_effect_breathing_random(VARSTORE, led_id);
            break;
        }
        break;

    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_2021:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_WHITE_EDITION:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        switch(count) {
        case 3: // Single colour mode
            request = razer_chroma_extended_matrix_effect_breathing_single(VARSTORE, led_id, (struct razer_rgb*)&buf[0]);
            break;

        case 6: // Dual colour mode
            request = razer_chroma_extended_matrix_effect_breathing_dual(VARSTORE, led_id, (struct razer_rgb*)&buf[0], (struct razer_rgb*)&buf[3]);
            break;

        default: // "Random" colour mode
            request = razer_chroma_extended_matrix_effect_breathing_random(VARSTORE, led_id);
            break;
        }
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
        switch(count) {
        case 3: // Single colour mode
            request = razer_chroma_standard_matrix_effect_breathing_single((struct razer_rgb*)&buf[0]);
            break;

        case 6: // Dual colour mode
            request = razer_chroma_standard_matrix_effect_breathing_dual((struct razer_rgb*)&buf[0], (struct razer_rgb*)&buf[3]);
            break;

        default: // "Random" colour mode
            request = razer_chroma_standard_matrix_effect_breathing_random();
            break;
        }
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_breath not supported for this model\n");
        return -EINVAL;
    }

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_2013:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000_ALT:
    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_WHITE_EDITION:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_2021:
    case USB_DEVICE_ID_RAZER_COBRA:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
        request.transaction_id.id = 0x3f;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_breath not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "scroll_mode_breath" (for extended mouse matrix effects)
 *
 * Sets breathing mode by writing 1, 3 or 6 bytes
 */
static ssize_t razer_attr_write_scroll_matrix_effect_breath(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_breath_common(dev, attr, buf, count, SCROLL_WHEEL_LED);
}

/**
 * Common function to handle sysfs write matrix_effect_static for a given led
 */
static ssize_t razer_attr_write_matrix_effect_static_common(struct device *dev, struct device_attribute *attr, const char *buf, size_t count, unsigned char led_id)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    if (count != 3) {
        dev_warn(dev, "razermouse: Static mode only accepts RGB (3byte)\n");
        return -EINVAL;
    }

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2013:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
        request = razer_chroma_standard_set_led_state(VARSTORE, led_id, true);
        request.transaction_id.id = 0x3F;
        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;

        request = razer_chroma_standard_set_led_rgb(VARSTORE, led_id, (struct razer_rgb*)&buf[0]);
        request.transaction_id.id = 0x3F;
        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;

        request = razer_chroma_standard_set_led_effect(VARSTORE, led_id, CLASSIC_EFFECT_STATIC);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
        request = razer_chroma_mouse_extended_matrix_effect_static(VARSTORE, led_id, (struct razer_rgb*)&buf[0]);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_2021:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_WHITE_EDITION:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
        request = razer_chroma_extended_matrix_effect_static(VARSTORE, led_id, (struct razer_rgb*)&buf[0]);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_BASILISK_V3:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_extended_matrix_effect_static(VARSTORE, led_id, (struct razer_rgb*)&buf[0]);
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
        request = razer_chroma_standard_matrix_effect_static((struct razer_rgb*)&buf[0]);
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_static not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "scroll_mode_static" (for extended mouse matrix effects)
 *
 * Set the mouse to static mode when 3 RGB bytes are written
 */
static ssize_t razer_attr_write_scroll_matrix_effect_static(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_static_common(dev, attr, buf, count, SCROLL_WHEEL_LED);
}

/**
 * Common function to handle sysfs write matrix_effect_blinking for a given led
 */
static ssize_t razer_attr_write_matrix_effect_blinking_common(struct device *dev, struct device_attribute *attr, const char *buf, size_t count, unsigned char led_id)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    if (count != 3) {
        dev_warn(dev, "razermouse: Blinking mode only accepts RGB (3byte)\n");
        return -EINVAL;
    }

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2013:
        request = razer_chroma_standard_set_led_state(VARSTORE, led_id, true);
        request.transaction_id.id = 0x3F;
        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;

        request = razer_chroma_standard_set_led_rgb(VARSTORE, led_id, (struct razer_rgb*)&buf[0]);
        request.transaction_id.id = 0x3F;
        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;

        request = razer_chroma_standard_set_led_effect(VARSTORE, led_id, CLASSIC_EFFECT_BLINKING);
        request.transaction_id.id = 0x3F;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_blinking not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "scroll_matrix_effect_blinking"
 */
static ssize_t razer_attr_write_scroll_matrix_effect_blinking(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_blinking_common(dev, attr, buf, count, SCROLL_WHEEL_LED);
}

/**
 * Write device file "logo_matrix_effect_blinking"
 */
static ssize_t razer_attr_write_logo_matrix_effect_blinking(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_blinking_common(dev, attr, buf, count, LOGO_LED);
}

/**
 * Common function to handle sysfs write matrix_effect_none for a given led
 */
static ssize_t razer_attr_write_matrix_effect_none_common(struct device *dev, struct device_attribute *attr, const char *buf, size_t count, unsigned char led_id)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G:
        deathadder3_5g_set_led_state(device, led_id, false);
        return count;

    case USB_DEVICE_ID_RAZER_OROCHI_2011:
        orochi_2011_set_led_state(device, led_id, false);
        request = razer_chroma_misc_set_orochi2011_led(device->orochi2011.led);
        request.transaction_id.id = 0xFF;
        break;

    case USB_DEVICE_ID_RAZER_ABYSSUS_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_3500:
    case USB_DEVICE_ID_RAZER_DEATHADDER_CHROMA:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2013:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_2012_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA:
    case USB_DEVICE_ID_RAZER_NAGA_2012:
    case USB_DEVICE_ID_RAZER_NAGA_2014:
    case USB_DEVICE_ID_RAZER_ABYSSUS:
    case USB_DEVICE_ID_RAZER_IMPERATOR:
    case USB_DEVICE_ID_RAZER_NAGA_HEX:
    case USB_DEVICE_ID_RAZER_NAGA_HEX_RED:
    case USB_DEVICE_ID_RAZER_TAIPAN:
    case USB_DEVICE_ID_RAZER_ABYSSUS_1800:
    case USB_DEVICE_ID_RAZER_DEATHADDER_1800:
    case USB_DEVICE_ID_RAZER_ABYSSUS_2000:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_OROCHI_2013:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000_ALT:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_EPIC_CHROMA_DOCK:
        request = razer_chroma_standard_set_led_state(VARSTORE, led_id, false);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
        if (led_id == SCROLL_WHEEL_LED) {
            request = razer_chroma_standard_set_led_state(VARSTORE, led_id, false);
            request.transaction_id.id = 0x3F;
        } else {
            request = razer_chroma_standard_matrix_effect_none();
            request.transaction_id.id = 0xFF;
        }
        break;

    case USB_DEVICE_ID_RAZER_NAGA_CHROMA:
    case USB_DEVICE_ID_RAZER_NAGA_HEX_V2:
        request = razer_chroma_mouse_extended_matrix_effect_none(VARSTORE, led_id);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_ELITE:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_TE_WIRED:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_LANCEHEAD_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_2021:
    case USB_DEVICE_ID_RAZER_DEATHADDER_ESSENTIAL_WHITE_EDITION:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_RECEIVER:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS_WIRED:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ELITE_DVA_EDITION:
    case USB_DEVICE_ID_RAZER_ABYSSUS_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_VIPER:
    case USB_DEVICE_ID_RAZER_VIPER_MINI:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_VIPER_ULTIMATE_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK:
    case USB_DEVICE_ID_RAZER_BASILISK_ESSENTIAL:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_MINI:
        request = razer_chroma_extended_matrix_effect_none(VARSTORE, led_id);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_VIPER_8K:
    case USB_DEVICE_ID_RAZER_NAGA_X:
    case USB_DEVICE_ID_RAZER_NAGA_LEFT_HANDED_2020:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_ELITE:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_RECEIVER:
    case USB_DEVICE_ID_RAZER_BASILISK_ULTIMATE_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V2:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_HYPERSPEED_WIRED:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_35K:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_WIRELESS:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_PRO_35K_PHANTOM_GREEN_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V2_LITE:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_NAGA_V2_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_COBRA:
    case USB_DEVICE_ID_RAZER_BASILISK_V3_X_HYPERSPEED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRELESS:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_VERTICAL_EDITION_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRED:
    case USB_DEVICE_ID_RAZER_PRO_CLICK_V2_WIRELESS:
        request = razer_chroma_extended_matrix_effect_none(VARSTORE, led_id);
        request.transaction_id.id = 0x1f;
        break;

    case USB_DEVICE_ID_RAZER_MAMBA_WIRELESS:
    case USB_DEVICE_ID_RAZER_MAMBA_WIRED:
    case USB_DEVICE_ID_RAZER_MAMBA_TE_WIRED:
    case USB_DEVICE_ID_RAZER_DIAMONDBACK_CHROMA:
        request = razer_chroma_standard_matrix_effect_none();
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_none not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "scroll_mode_none" (for extended mouse matrix effects)
 *
 * No effect is activated whenever this file is written to
 */
static ssize_t razer_attr_write_scroll_matrix_effect_none(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_none_common(dev, attr, buf, count, SCROLL_WHEEL_LED);
}

/**
 * Common function to handle sysfs write matrix_effect_on for a given led
 */
static ssize_t razer_attr_write_matrix_effect_on_common(struct device *dev, struct device_attribute *attr, const char *buf, size_t count, unsigned char led_id)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_DEATHADDER_3_5G:
        deathadder3_5g_set_led_state(device, led_id, true);
        return count;

    case USB_DEVICE_ID_RAZER_OROCHI_2011:
        orochi_2011_set_led_state(device, led_id, true);
        request = razer_chroma_misc_set_orochi2011_led(device->orochi2011.led);
        request.transaction_id.id = 0xFF;
        break;

    case USB_DEVICE_ID_RAZER_NAGA:
    case USB_DEVICE_ID_RAZER_NAGA_2012:
    case USB_DEVICE_ID_RAZER_NAGA_2014:
    case USB_DEVICE_ID_RAZER_ABYSSUS:
    case USB_DEVICE_ID_RAZER_IMPERATOR:
    case USB_DEVICE_ID_RAZER_NAGA_HEX:
    case USB_DEVICE_ID_RAZER_NAGA_HEX_RED:
    case USB_DEVICE_ID_RAZER_TAIPAN:
    case USB_DEVICE_ID_RAZER_ABYSSUS_1800:
    case USB_DEVICE_ID_RAZER_DEATHADDER_1800:
    case USB_DEVICE_ID_RAZER_ABYSSUS_2000:
    case USB_DEVICE_ID_RAZER_OUROBOROS:
    case USB_DEVICE_ID_RAZER_OROCHI_2013:
    case USB_DEVICE_ID_RAZER_OROCHI_CHROMA:
        request = razer_chroma_standard_set_led_state(VARSTORE, led_id, true);
        request.transaction_id.id = 0x3F;
        break;

    case USB_DEVICE_ID_RAZER_DEATHADDER_2000:
    case USB_DEVICE_ID_RAZER_DEATHADDER_2000_ALT:
        /* Could also be called a mono-color static effect */
        request = razer_chroma_standard_set_led_state(VARSTORE, led_id, true);
        request.transaction_id.id = 0x3F;
        err = razer_send_payload(device, &request, &response);
        if (err)
            return err;

        request = razer_chroma_standard_set_led_effect(VARSTORE, led_id, CLASSIC_EFFECT_STATIC);
        request.transaction_id.id = 0x3F;
        break;

    default:
        dev_warn(dev, "razermouse: matrix_effect_none not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

static ssize_t razer_attr_write_logo_matrix_effect_on(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_on_common(dev, attr, buf, count, LOGO_LED);
}

static ssize_t razer_attr_write_scroll_matrix_effect_on(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_on_common(dev, attr, buf, count, SCROLL_WHEEL_LED);
}

static ssize_t razer_attr_write_backlight_matrix_effect_on(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_on_common(dev, attr, buf, count, BACKLIGHT_LED);
}

/**
 * Write device file "logo_mode_wave" (for extended mouse matrix effects)
 *
 * Wave effect mode is activated whenever the file is written to
 */
static ssize_t razer_attr_write_logo_matrix_effect_wave(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_wave_common(dev, attr, buf, count, LOGO_LED);
}

/**
 * Write device file "logo_mode_spectrum" (for extended mouse matrix effects)
 *
 * Spectrum effect mode is activated whenever the file is written to
 */
static ssize_t razer_attr_write_logo_matrix_effect_spectrum(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_spectrum_common(dev, attr, buf, count, LOGO_LED);
}

/**
 * Write device file "logo_mode_reactive" (for extended mouse matrix effects)
 *
 * Sets reactive mode when this file is written to. A speed byte and 3 RGB bytes should be written
 */
static ssize_t razer_attr_write_logo_matrix_effect_reactive(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_reactive_common(dev, attr, buf, count, LOGO_LED);
}

/**
 * Write device file "logo_mode_breath" (for extended mouse matrix effects)
 *
 * Sets breathing mode by writing 1, 3 or 6 bytes
 */
static ssize_t razer_attr_write_logo_matrix_effect_breath(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_breath_common(dev, attr, buf, count, LOGO_LED);
}

/**
 * Write device file "logo_mode_static" (for extended mouse matrix effects)
 *
 * Set the mouse to static mode when 3 RGB bytes are written
 */
static ssize_t razer_attr_write_logo_matrix_effect_static(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_static_common(dev, attr, buf, count, LOGO_LED);
}

/**
 * Write device file "logo_mode_none" (for extended mouse matrix effects)
 *
 * No effect is activated whenever this file is written to
 */
static ssize_t razer_attr_write_logo_matrix_effect_none(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_none_common(dev, attr, buf, count, LOGO_LED);
}

/**
 * Write device file "left_mode_wave" (for extended mouse matrix effects)
 *
 * Wave effect mode is activated whenever the file is written to
 */
static ssize_t razer_attr_write_left_matrix_effect_wave(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_wave_common(dev, attr, buf, count, LEFT_SIDE_LED);
}

/**
 * Write device file "right_mode_wave" (for extended mouse matrix effects)
 *
 * Wave effect mode is activated whenever the file is written to
 */
static ssize_t razer_attr_write_right_matrix_effect_wave(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_wave_common(dev, attr, buf, count, RIGHT_SIDE_LED);
}

/**
 * Write device file "left_mode_spectrum" (for extended mouse matrix effects)
 *
 * Spectrum effect mode is activated whenever the file is written to
 */
static ssize_t razer_attr_write_left_matrix_effect_spectrum(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_spectrum_common(dev, attr, buf, count, LEFT_SIDE_LED);
}

/**
 * Write device file "right_mode_spectrum" (for extended mouse matrix effects)
 *
 * Spectrum effect mode is activated whenever the file is written to
 */
static ssize_t razer_attr_write_right_matrix_effect_spectrum(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_spectrum_common(dev, attr, buf, count, RIGHT_SIDE_LED);
}

/**
 * Write device file "left_mode_reactive" (for extended mouse matrix effects)
 *
 * Sets reactive mode when this file is written to. A speed byte and 3 RGB bytes should be written
 */
static ssize_t razer_attr_write_left_matrix_effect_reactive(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_reactive_common(dev, attr, buf, count, LEFT_SIDE_LED);
}

/**
 * Write device file "right_mode_reactive" (for extended mouse matrix effects)
 *
 * Sets reactive mode when this file is written to. A speed byte and 3 RGB bytes should be written
 */
static ssize_t razer_attr_write_right_matrix_effect_reactive(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_reactive_common(dev, attr, buf, count, RIGHT_SIDE_LED);
}

/**
 * Write device file "left_mode_breath" (for extended mouse matrix effects)
 *
 * Sets breathing mode by writing 1, 3 or 6 bytes
 */
static ssize_t razer_attr_write_left_matrix_effect_breath(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_breath_common(dev, attr, buf, count, LEFT_SIDE_LED);
}

/**
 * Write device file "right_mode_breath" (for extended mouse matrix effects)
 *
 * Sets breathing mode by writing 1, 3 or 6 bytes
 */
static ssize_t razer_attr_write_right_matrix_effect_breath(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_breath_common(dev, attr, buf, count, RIGHT_SIDE_LED);
}

/**
 * Write device file "left_mode_static" (for extended mouse matrix effects)
 *
 * Set the mouse to static mode when 3 RGB bytes are written
 */
static ssize_t razer_attr_write_left_matrix_effect_static(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_static_common(dev, attr, buf, count, LEFT_SIDE_LED);
}

/**
 * Write device file "right_mode_static" (for extended mouse matrix effects)
 *
 * Set the mouse to static mode when 3 RGB bytes are written
 */
static ssize_t razer_attr_write_right_matrix_effect_static(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_static_common(dev, attr, buf, count, RIGHT_SIDE_LED);
}

/**
 * Write device file "left_mode_none" (for extended mouse matrix effects)
 *
 * No effect is activated whenever this file is written to
 */
static ssize_t razer_attr_write_left_matrix_effect_none(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_none_common(dev, attr, buf, count, LEFT_SIDE_LED);
}

/**
 * Write device file "right_mode_none" (for extended mouse matrix effects)
 *
 * No effect is activated whenever this file is written to
 */
static ssize_t razer_attr_write_right_matrix_effect_none(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_none_common(dev, attr, buf, count, RIGHT_SIDE_LED);
}

/**
 * Write device file "backlight_mode_wave" (for extended mouse matrix effects)
 *
 * Wave effect mode is activated whenever the file is written to
 */
static ssize_t razer_attr_write_backlight_matrix_effect_wave(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_wave_common(dev, attr, buf, count, BACKLIGHT_LED);
}

/**
 * Write device file "backlight_mode_spectrum" (for extended mouse matrix effects)
 *
 * Spectrum effect mode is activated whenever the file is written to
 */
static ssize_t razer_attr_write_backlight_matrix_effect_spectrum(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_spectrum_common(dev, attr, buf, count, BACKLIGHT_LED);
}

/**
 * Write device file "backlight_mode_reactive" (for extended mouse matrix effects)
 *
 * Sets reactive mode when this file is written to. A speed byte and 3 RGB bytes should be written
 */
static ssize_t razer_attr_write_backlight_matrix_effect_reactive(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_reactive_common(dev, attr, buf, count, BACKLIGHT_LED);
}

/**
 * Write device file "backlight_mode_breath" (for extended mouse matrix effects)
 *
 * Sets breathing mode by writing 1, 3 or 6 bytes
 */
static ssize_t razer_attr_write_backlight_matrix_effect_breath(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_breath_common(dev, attr, buf, count, BACKLIGHT_LED);
}

/**
 * Write device file "backlight_mode_static" (for extended mouse matrix effects)
 *
 * Set the mouse to static mode when 3 RGB bytes are written
 */
static ssize_t razer_attr_write_backlight_matrix_effect_static(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_static_common(dev, attr, buf, count, BACKLIGHT_LED);
}

/**
 * Write device file "backlight_mode_none" (for extended mouse matrix effects)
 *
 * No effect is activated whenever this file is written to
 */
static ssize_t razer_attr_write_backlight_matrix_effect_none(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return razer_attr_write_matrix_effect_none_common(dev, attr, buf, count, BACKLIGHT_LED);
}

/**
 * Read device file "hyperpolling_wireless_dongle_indicator_led_mode"
 */
static ssize_t razer_attr_read_hyperpolling_wireless_dongle_indicator_led_mode(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    request = razer_chroma_misc_get_hyperpolling_wireless_dongle_indicator_led_mode();

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
        request.transaction_id.id = 0x1F;
        break;

    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: hyperpolling_wireless_dongle_indicator_led_mode read not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return sysfs_emit(buf, "%d\n", response.arguments[0]);
}

/**
 * Write device file "hyperpolling_wireless_dongle_indicator_led_mode"
 */
static ssize_t razer_attr_write_hyperpolling_wireless_dongle_indicator_led_mode(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned char mode;
    int err;

    err = kstrtou8(buf, 0, &mode);
    if (err < 0)
        return err;

    request = razer_chroma_misc_set_hyperpolling_wireless_dongle_indicator_led_mode(mode);

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_VIPER_MINI_SE_WIRELESS:
        request.transaction_id.id = 0x1F;
        break;

    case USB_DEVICE_ID_RAZER_VIPER_V3_PRO_WIRELESS:
    case USB_DEVICE_ID_RAZER_HYPERPOLLING_WIRELESS_DONGLE:
        request.transaction_id.id = 0xFF;
        break;

    default:
        dev_warn(dev, "razermouse: hyperpolling_wireless_dongle_indicator_led_mode not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Read device file "hyperpolling_wireless_dongle_multi_indicator_led_modes"
 *
 * Returns the LED modes for the wireless dongle indicator LEDs as 3 bytes
 */
static ssize_t razer_attr_read_hyperpolling_wireless_dongle_multi_indicator_led_modes(struct device *dev, struct device_attribute *attr, char *buf)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;

    request = razer_chroma_misc_get_hyperpolling_wireless_dongle_multi_indicator_led_modes();

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
        request.transaction_id.id = 0x1F;
        break;

    default:
        dev_warn(dev, "razermouse: hyperpolling_wireless_dongle_multi_indicator_led_modes read not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    buf[0] = response.arguments[0];
    buf[1] = response.arguments[1];
    buf[2] = response.arguments[2];

    return 3;
}

/**
 * Write device file "hyperpolling_wireless_dongle_multi_indicator_led_modes"
 *
 * Sets the LED modes for the wireless dongle indicator LEDs by writing 3 bytes
 */
static ssize_t razer_attr_write_hyperpolling_wireless_dongle_multi_indicator_led_modes(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    int err;
    int i;

    if (count != 3) {
        dev_warn(dev, "razermouse: hyperpolling_wireless_dongle_multi_indicator_led_modes requires 3 bytes (mode1, mode2, mode3)\n");
        return -EINVAL;
    }

    for (i = 0; i < 3; i++) {
        if (buf[i] > 0x04) {
            dev_warn(dev, "razermouse: hyperpolling_wireless_dongle_multi_indicator_led_modes mode %d (%d) out of range\n", i + 1, buf[i]);
            return -EINVAL;
        }
    }

    request = razer_chroma_misc_set_hyperpolling_wireless_dongle_multi_indicator_led_modes(buf[0], buf[1], buf[2]);

    switch (device->usb_pid) {
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRED:
    case USB_DEVICE_ID_RAZER_DEATHADDER_V4_PRO_WIRELESS:
        request.transaction_id.id = 0x1F;
        break;

    default:
        dev_warn(dev, "razermouse: hyperpolling_wireless_dongle_multi_indicator_led_modes not supported for this model\n");
        return -EINVAL;
    }

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "hyperpolling_wireless_dongle_pair"
 */
static ssize_t razer_attr_write_hyperpolling_wireless_dongle_pair(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned short pid;
    int err;

    err = kstrtou16(buf, 0, &pid);
    if (err < 0)
        return err;

    // Step 1: Put in pairing mode
    request = razer_chroma_misc_set_hyperpolling_wireless_dongle_pair_step1(0x01);
    request.transaction_id.id = 0x1F;

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    // Step 2: Pair with PID
    request = razer_chroma_misc_set_hyperpolling_wireless_dongle_pair_step2(pid);
    request.transaction_id.id = 0x1F;

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Write device file "hyperpolling_wireless_dongle_unpair"
 */
static ssize_t razer_attr_write_hyperpolling_wireless_dongle_unpair(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    struct razer_mouse_device *device = dev_get_drvdata(dev);
    struct razer_report request = {0};
    struct razer_report response = {0};
    unsigned short pid;
    int err;

    err = kstrtou16(buf, 0, &pid);
    if (err < 0)
        return err;

    request = razer_chroma_misc_set_hyperpolling_wireless_dongle_unpair(pid);
    request.transaction_id.id = 0xFF;

    err = razer_send_payload(device, &request, &response);
    if (err)
        return err;

    return count;
}

/**
 * Set up the device driver files
 *
 * Read-only is  0444
 * Write-only is 0220
 * Read/write is 0664
 */

