int mem_check_range(struct rxe_mem *fs, u64 iova, size_t r) {
  switch (fs->type) {
  case RXE_MEM_TYPE_DMA:
    return 0;
  case RXE_MEM_TYPE_MR:
  case RXE_MEM_TYPE_FMR:
    if (fs->iova > iova || r > fs->r || fs->iova + fs->r - r < iova)
      return -EFAULT;
    return 0;
  default:
    return -EFAULT;
  }
}