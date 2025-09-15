int mem_check_range(struct rxe_mem *mem, u64 iova, size_t length) {
  switch (mem->type) {
  case RXE_MEM_TYPE_DMA:
    return 0;
  case RXE_MEM_TYPE_MR:
  case RXE_MEM_TYPE_FMR:
    if (mem->iova > iova || mem->length < length ||
        mem->iova + mem->length - length < iova)
      return -EFAULT;
    return 0;
  default:
    return -EFAULT;
  }
}