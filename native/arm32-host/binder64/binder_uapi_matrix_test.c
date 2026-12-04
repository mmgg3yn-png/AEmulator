/* Conformance matrix for the two Android Binder UAPI modes.
 *
 * BINDER_IPC_32BIT changes the guest-visible UAPI. It is NOT implied merely
 * because the host executable is ELF32. The API-37 daemon currently speaks
 * the 64-bit Binder command ABI used by native/guest64/37/bclient.c.
 */
#include <assert.h>
#include <stdint.h>
#include "binder32_abi.h"

#define UAPI_IOC(dir, type, nr, size) \
    (((uint32_t)(dir) << 30) | ((uint32_t)(size) << 16) | \
     ((uint32_t)(type) << 8) | (uint32_t)(nr))
#define UAPI_IOW(type, nr, size) UAPI_IOC(1u, type, nr, size)
#define UAPI_IOR(type, nr, size) UAPI_IOC(2u, type, nr, size)
#define UAPI_IOWR(type, nr, size) UAPI_IOC(3u, type, nr, size)

struct binder64_write_read {
    uint64_t write_size, write_consumed, write_buffer;
    uint64_t read_size, read_consumed, read_buffer;
};
struct binder64_transaction_data {
    uint64_t target, cookie;
    uint32_t code, flags;
    int32_t sender_pid;
    uint32_t sender_euid;
    uint64_t data_size, offsets_size;
    union { struct { uint64_t buffer, offsets; } ptr; uint8_t buf[8]; } data;
};
struct binder64_flat_object {
    uint32_t type, flags;
    uint64_t binder, cookie;
};

int main(void) {
    _Static_assert(sizeof(aemu_binder32_write_read) == 24, "BINDER_IPC_32BIT write_read");
    _Static_assert(sizeof(aemu_binder32_transaction_data) == 40, "BINDER_IPC_32BIT transaction");
    _Static_assert(sizeof(aemu_binder32_flat_object) == 16, "BINDER_IPC_32BIT flat object");
    _Static_assert(sizeof(struct binder64_write_read) == 48, "Binder64 write_read");
    _Static_assert(sizeof(struct binder64_transaction_data) == 64, "Binder64 transaction");
    _Static_assert(sizeof(struct binder64_flat_object) == 24, "Binder64 flat object");

    const uint32_t bwr32 = UAPI_IOWR('b', 1, sizeof(aemu_binder32_write_read));
    const uint32_t bwr64 = UAPI_IOWR('b', 1, sizeof(struct binder64_write_read));
    const uint32_t txn32 = UAPI_IOW('c', 0, sizeof(aemu_binder32_transaction_data));
    const uint32_t txn64 = UAPI_IOW('c', 0, sizeof(struct binder64_transaction_data));
    const uint32_t reply32 = UAPI_IOW('c', 1, sizeof(aemu_binder32_transaction_data));
    const uint32_t reply64 = UAPI_IOW('c', 1, sizeof(struct binder64_transaction_data));
    const uint32_t brtxn32 = UAPI_IOR('r', 2, sizeof(aemu_binder32_transaction_data));
    const uint32_t brtxn64 = UAPI_IOR('r', 2, sizeof(struct binder64_transaction_data));

    assert(bwr32 == UINT32_C(0xc0186201));
    assert(bwr64 == UINT32_C(0xc0306201));
    assert(txn32 == UINT32_C(0x40286300));
    assert(txn64 == UINT32_C(0x40406300));
    assert(reply32 == UINT32_C(0x40286301));
    assert(reply64 == UINT32_C(0x40406301));
    assert(brtxn32 == UINT32_C(0x80287202));
    assert(brtxn64 == UINT32_C(0x80407202));

    /* These are the constants hard-coded by the API-37 daemon and AArch64
       guest client. A 32-bit Binder ioctl stream is not wire-compatible. */
    assert(txn64 == UINT32_C(0x40406300));
    assert(reply64 == UINT32_C(0x40406301));
    assert(brtxn64 == UINT32_C(0x80407202));
    assert(txn32 != txn64 && bwr32 != bwr64);
    return 0;
}
