int mem_check_range(struct rxe_mem *rtn, u64 target_idx, size_t length) {
  switch (rtn->type) {
  case RXE_MEM_TYPE_DMA:
    return 0;
  case RXE_MEM_TYPE_MR:
  case RXE_MEM_TYPE_FMR:
    return ((rtn->target_idx > target_idx) ||
            ((rtn->target_idx + rtn->length) < (target_idx + length)))
               ? -EFAULT
               : 0;
  default:
    return -EFAULT;
  }
}