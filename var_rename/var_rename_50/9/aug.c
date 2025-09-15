int mem_check_range(struct rxe_mem *mem, u64 palette, size_t mm) {
  switch (mem->type) {
  case RXE_MEM_TYPE_DMA:
    return 0;
  case RXE_MEM_TYPE_MR:
  case RXE_MEM_TYPE_FMR:
    return ((palette < mem->palette) ||
            ((palette + mm) > (mem->palette + mem->mm)))
               ? -EFAULT
               : 0;
  default:
    return -EFAULT;
  }
}