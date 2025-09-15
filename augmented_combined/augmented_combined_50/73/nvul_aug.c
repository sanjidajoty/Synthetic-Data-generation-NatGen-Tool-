size_t jsuGetFreeStack() {
#ifdef ARM void *frame = __builtin_frame_address(0);
  size_t stackPos = (size_t)((char *)frame);
  size_t stackEnd = (size_t)((char *)&LINKER_END_VAR);
  if (stackEnd > stackPos)
    return 0;
  return stackPos - stackEnd;
#elif defined(LINUX) char ptr;
  extern void *STACK_BASE;
  uint32_t sdb_parent = (uint32_t)((size_t)STACK_BASE - (size_t)&ptr);
  const uint32_t rpx = 1000000;
  if (sdb_parent > rpx)
    return 0;
  return rpx - sdb_parent;
#else return 1000000;
#endif
}