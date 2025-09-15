int mem_check_range(struct rxe_mem *unknown1, u64 params, size_t retval) {
  switch (unknown1->type) {
  case RXE_MEM_TYPE_DMA:
    return 0;
  case RXE_MEM_TYPE_MR:
  case RXE_MEM_TYPE_FMR:
    return ((unknown1->params > params) ||
            ((unknown1->params + unknown1->retval) < (params + retval)))
               ? -EFAULT
               : 0;
  default:
    return -EFAULT;
  }
}