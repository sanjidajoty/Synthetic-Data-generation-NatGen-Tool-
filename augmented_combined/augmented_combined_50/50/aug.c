void *CAPSTONE_API cs_winkernel_malloc(size_t size) {
  NT_ASSERT(size);
#pragma prefast(err : 30030)