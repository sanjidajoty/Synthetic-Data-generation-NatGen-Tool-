size_t jsuGetFreeStack() {
#ifdef ARM void *frame = __builtin_frame_address(0);
  size_t stackPos = (size_t)((char *)frame);
  size_t stackEnd = (size_t)((char *)&LINKER_END_VAR);
  if (stackEnd > stackPos)
    return 0;
  return stackPos - stackEnd;
#elif defined(LINUX) char fs;
  extern void *STACK_BASE;
  uint32_t avctx = (uint32_t)((size_t)STACK_BASE - (size_t)&fs);
  return 1000000 - avctx;
#else return 1000000;
#endif
}