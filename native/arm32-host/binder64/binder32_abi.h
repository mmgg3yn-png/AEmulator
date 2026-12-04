/* Linux Android Binder UAPI subset for a 32-bit ARM guest.
 * This defines the guest ABI only; it is not itself a connected Binder driver.
 */
#ifndef AEMU_BINDER32_ABI_H
#define AEMU_BINDER32_ABI_H
#include <stdint.h>
#include <stddef.h>

#define AEMU_BINDER32_TYPE 'b'
#define AEMU_BINDER32_IOC(nr) ((uint32_t)(AEMU_BINDER32_TYPE << 8) | (uint32_t)(nr))
#define AEMU_BINDER32_IOC_SIZE(nr, dir, size) ((uint32_t)(((dir) << 30) | ((uint32_t)(size) << 16) | AEMU_BINDER32_IOC(nr)))
#define AEMU_BINDER32_IOC_NONE 0u
#define AEMU_BINDER32_IOC_WRITE 1u
#define AEMU_BINDER32_IOC_READ 2u
#define AEMU_BINDER32_IOC_READWRITE 3u

#define AEMU_BINDER32_VERSION AEMU_BINDER32_IOC_SIZE(9, AEMU_BINDER32_IOC_READWRITE, 4)
#define AEMU_BINDER32_WRITE_READ AEMU_BINDER32_IOC_SIZE(1, AEMU_BINDER32_IOC_READWRITE, 24)
#define AEMU_BINDER32_SET_MAX_THREADS AEMU_BINDER32_IOC_SIZE(5, AEMU_BINDER32_IOC_WRITE, 4)
#define AEMU_BINDER32_SET_CONTEXT_MGR AEMU_BINDER32_IOC_SIZE(7, AEMU_BINDER32_IOC_WRITE, 4)
#define AEMU_BINDER32_THREAD_EXIT AEMU_BINDER32_IOC_SIZE(8, AEMU_BINDER32_IOC_WRITE, 4)
#define AEMU_BINDER32_SET_CONTEXT_MGR_EXT AEMU_BINDER32_IOC_SIZE(13, AEMU_BINDER32_IOC_WRITE, 16)
#define AEMU_BINDER32_VERSION_CURRENT 7 /* BINDER_CURRENT_PROTOCOL_VERSION with BINDER_IPC_32BIT */

typedef uint32_t aemu_binder32_uintptr_t;
typedef uint32_t aemu_binder32_size_t;
typedef struct { int32_t protocol_version; } aemu_binder32_version;
typedef struct {
    int32_t write_size, write_consumed;
    aemu_binder32_uintptr_t write_buffer;
    int32_t read_size, read_consumed;
    aemu_binder32_uintptr_t read_buffer;
} aemu_binder32_write_read;

typedef struct {
    uint32_t handle_or_ptr;
    uint32_t cookie;
    uint32_t code;
    uint32_t flags;
    int32_t sender_pid;
    uint32_t sender_euid;
    aemu_binder32_size_t data_size;
    aemu_binder32_size_t offsets_size;
    union {
        struct { aemu_binder32_uintptr_t buffer, offsets; } ptr;
        uint8_t buf[8];
    } data;
} aemu_binder32_transaction_data;

typedef struct {
    uint32_t type;
    uint32_t flags;
    uint32_t binder_or_handle;
    uint32_t cookie;
} aemu_binder32_flat_object;

#if defined(__cplusplus)
#define AEMU_B32_ASSERT static_assert
#else
#define AEMU_B32_ASSERT _Static_assert
#endif
AEMU_B32_ASSERT(sizeof(aemu_binder32_version) == 4, "binder_version ABI");
AEMU_B32_ASSERT(sizeof(aemu_binder32_write_read) == 24, "binder_write_read ABI");
AEMU_B32_ASSERT(offsetof(aemu_binder32_write_read, write_buffer) == 8, "write_buffer offset");
AEMU_B32_ASSERT(offsetof(aemu_binder32_write_read, read_buffer) == 20, "read_buffer offset");
AEMU_B32_ASSERT(sizeof(aemu_binder32_transaction_data) == 40, "binder_transaction_data ABI");
AEMU_B32_ASSERT(offsetof(aemu_binder32_transaction_data, data_size) == 24, "data_size offset");
AEMU_B32_ASSERT(offsetof(aemu_binder32_transaction_data, data) == 32, "transaction data union offset");
AEMU_B32_ASSERT(sizeof(aemu_binder32_flat_object) == 16, "flat_binder_object ABI");

static inline uint64_t aemu_binder32_join_u64(uint32_t lo, uint32_t hi) {
    return ((uint64_t)hi << 32) | (uint64_t)lo;
}
static inline void aemu_binder32_split_u64(uint64_t value, uint32_t *lo, uint32_t *hi) {
    if (lo) *lo = (uint32_t)value;
    if (hi) *hi = (uint32_t)(value >> 32);
}
#endif
