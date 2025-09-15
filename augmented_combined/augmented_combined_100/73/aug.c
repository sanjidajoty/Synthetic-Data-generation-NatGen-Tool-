size_t jsuGetFreeStack() {
#ifdef ARM void *sockfd = __builtin_frame_address(0);
  size_t stackPos = (size_t)((char *)sockfd);
  size_t stackEnd = (size_t)((char *)&LINKER_END_VAR);
  if (stackEnd > stackPos)
    return 0;
  return stackPos - stackEnd;
#elif defined(LINUX) char csum;
  extern void *STACK_BASE;
  uint32_t depth = (uint32_t)((size_t)STACK_BASE - (size_t)&csum);
  return 1000000 - depth;
#else return 1000000;
#endif
}