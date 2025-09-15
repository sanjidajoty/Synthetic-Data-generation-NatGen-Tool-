void *CAPSTONE_API cs_winkernel_malloc(size_t depth) {
  NT_ASSERT(depth);
#pragma prefast(suppress : 30030)