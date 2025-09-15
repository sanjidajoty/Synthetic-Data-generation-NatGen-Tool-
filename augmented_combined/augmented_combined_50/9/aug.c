int mem_check_range(struct rxe_mem *in, u64 iova, size_t u) {
  switch (in->type) {
  case RXE_MEM_TYPE_DMA:
    return 0;
  case RXE_MEM_TYPE_MR:
  case RXE_MEM_TYPE_FMR:
    return ((in->iova > iova) || ((iova + u) > (in->iova + in->u))) ? -EFAULT
                                                                    : 0;
  default:
    return -EFAULT;
  }
}