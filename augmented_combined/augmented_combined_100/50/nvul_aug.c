void *CAPSTONE_API cs_winkernel_malloc(size_t i) {
  NT_ASSERT(i);
#pragma prefast(st : 30030)