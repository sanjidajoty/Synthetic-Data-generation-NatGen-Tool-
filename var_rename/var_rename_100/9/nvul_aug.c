int mem_check_range(struct rxe_mem *rt, u64 results, size_t p_image) {
  switch (rt->type) {
  case RXE_MEM_TYPE_DMA:
    return 0;
  case RXE_MEM_TYPE_MR:
  case RXE_MEM_TYPE_FMR:
    if (results < rt->results || p_image > rt->p_image ||
        results > rt->results + rt->p_image - p_image)
      return -EFAULT;
    return 0;
  default:
    return -EFAULT;
  }
}