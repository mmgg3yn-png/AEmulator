// ARM32-host Binder64 wire ABI, derived from the AEmulator API-37 protocol.
// Keep all guest addresses, cookies and sizes fixed at 64 bits on both host word sizes.
#ifndef AEMU_BPROTO_H
#define AEMU_BPROTO_H
#include <stdint.h>
#define OP_HELLO 1
#define OP_BCS 2
#define OP_TXN 3
#define OP_READ 4
#define F_READ 1
#define F_NONBLOCK 2
#define F_BIG 4
#define F_TXN 8
#define F_AGAIN 16
#define F_WAKE 32
#define INLINE_MAX 49152
#define BC_AEMU_FREE 0x4008633cu
struct c_hdr { uint32_t op, flags, read_size, euid; };
struct c_hello { struct c_hdr h; uint32_t pid, tid, main, pad; };
struct c_txn { struct c_hdr h; uint32_t cmd, handle, code, tflags; uint64_t data_size, offsets_size, extra_size; };
struct d_hdr {
 uint32_t br_size, flags;
 uint32_t cmd, code, tflags, sender_euid;
 int32_t sender_pid; uint32_t nfds;
 uint64_t ptr, cookie, data_size, offsets_size, id, extra_size;
};
#if defined(__cplusplus)
static_assert(sizeof(c_hdr) == 16, "c_hdr wire ABI");
static_assert(sizeof(c_txn) == 56, "c_txn wire ABI");
static_assert(sizeof(d_hdr) == 80, "d_hdr wire ABI");
#else
_Static_assert(sizeof(struct c_hdr) == 16, "c_hdr wire ABI");
_Static_assert(sizeof(struct c_txn) == 56, "c_txn wire ABI");
_Static_assert(sizeof(struct d_hdr) == 80, "d_hdr wire ABI");
#endif
#endif
