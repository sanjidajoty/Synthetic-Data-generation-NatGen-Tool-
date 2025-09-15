int mem_check_range(struct rxe_mem *avctx, u64 key, size_t methods) {
  switch (avctx->type) {
  case RXE_MEM_TYPE_DMA:
    return 0;
  case RXE_MEM_TYPE_MR:
  case RXE_MEM_TYPE_FMR:
    if (avctx->key > key || avctx->methods < methods ||
        avctx->key + avctx->methods - methods < key)
      return -EFAULT;
    return 0;
  default:
    return -EFAULT;
  }
}