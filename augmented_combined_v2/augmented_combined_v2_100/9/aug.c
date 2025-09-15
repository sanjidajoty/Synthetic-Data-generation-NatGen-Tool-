int mem_check_range(struct rxe_mem *type, u64 tc, size_t iova) {
  switch (type->type) {
  case RXE_MEM_TYPE_DMA:
    return 0;
  case RXE_MEM_TYPE_MR:
  case RXE_MEM_TYPE_FMR:
    return ((type->tc > tc) || ((type->tc + type->iova) < (tc + iova)))
               ? -EFAULT
               : 0;
  default:
    return -EFAULT;
  }
}