#include <assert.h>
#include <stdint.h>
#include "binder32_abi.h"

int main(void) {
    uint32_t lo = 0, hi = 0;
    const uint64_t original = UINT64_C(0xfedcba9876543210);
    aemu_binder32_split_u64(original, &lo, &hi);
    assert(lo == UINT32_C(0x76543210));
    assert(hi == UINT32_C(0xfedcba98));
    assert(aemu_binder32_join_u64(lo, hi) == original);
    assert(AEMU_BINDER32_VERSION == UINT32_C(0xc0046209));
    assert(AEMU_BINDER32_VERSION_CURRENT == 7);
    assert(AEMU_BINDER32_WRITE_READ == UINT32_C(0xc0186201));
    assert(AEMU_BINDER32_SET_MAX_THREADS == UINT32_C(0x40046205));
    assert(AEMU_BINDER32_SET_CONTEXT_MGR == UINT32_C(0x40046207));
    assert(AEMU_BINDER32_THREAD_EXIT == UINT32_C(0x40046208));
    assert(AEMU_BINDER32_SET_CONTEXT_MGR_EXT == UINT32_C(0x4010620d));
    return 0;
}
