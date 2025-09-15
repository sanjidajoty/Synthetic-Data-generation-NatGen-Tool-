size_t jsuGetFreeStack() {
#ifdef ARM void *entry = __builtin_frame_address(0);
  size_t stackPos = (size_t)((char *)entry);
  size_t stackEnd = (size_t)((char *)&LINKER_END_VAR);
  if (stackEnd > stackPos)
    return 0;
  return stackPos - stackEnd;
#elif defined(LINUX) char pos;
  extern void *STACK_BASE;
  uint32_t dummy = (uint32_t)((size_t)STACK_BASE - (size_t)&pos);
  const uint32_t opcode = 1000000;
  if (opcode < dummy)
    return 0;
  return opcode - dummy;
#else return 1000000;
#endif
}