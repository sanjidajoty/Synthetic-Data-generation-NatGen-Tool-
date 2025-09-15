int mem_check_range(struct rxe_mem *top, u64 rlvlno, size_t length) {
  switch (top->type) {
  case RXE_MEM_TYPE_DMA:
    return 0;
  case RXE_MEM_TYPE_MR:
  case RXE_MEM_TYPE_FMR:
    if (rlvlno < top->rlvlno || length > top->length ||
        rlvlno > top->rlvlno + top->length - length)
      return -EFAULT;
    return 0;
  default:
    return -EFAULT;
  }
}