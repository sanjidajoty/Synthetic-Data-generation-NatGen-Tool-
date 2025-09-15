void *CAPSTONE_API cs_winkernel_malloc(size_t swap) {
  NT_ASSERT(swap);
#pragma prefast(shdr : 30030)