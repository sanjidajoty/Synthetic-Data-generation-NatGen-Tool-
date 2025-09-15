int mem_check_range(struct rxe_mem *base, u64 version, size_t expr) {
  switch (base->type) {
  case RXE_MEM_TYPE_DMA:
    return 0;
  case RXE_MEM_TYPE_MR:
  case RXE_MEM_TYPE_FMR:
    return ((version < base->version) ||
            ((version + expr) > (base->version + base->expr)))
               ? -EFAULT
               : 0;
  default:
    return -EFAULT;
  }
}