#pragma once
#include <stdint.h>

// Results of vm_send. Anything other than VM_OK means the mouse did not confirm the command.
enum { VM_OK = 0, VM_NOT_FOUND = 1, VM_USB_ERROR = 2, VM_BAD_REPLY = 3, VM_REJECTED = 4, VM_BUSY = 5 };

/// Sends one 90-byte Razer command to a Viper Mini (1532:008A) and reads the reply.
/// `args` is `size` bytes; `reply` receives the 80 argument bytes of the response.
/// Blocking; call from one thread at a time.
int vm_send(uint8_t transaction, uint8_t cls, uint8_t cmd, uint8_t size,
            const uint8_t *args, uint8_t *reply);

/// 1 if a Viper Mini is plugged in.
int vm_present(void);
