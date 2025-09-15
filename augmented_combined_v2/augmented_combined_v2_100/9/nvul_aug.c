int mem_check_range(struct rxe_mem *input, u64 src_out, size_t stream) {
  switch (input->type) {
  case RXE_MEM_TYPE_DMA:
    return 0;
  case RXE_MEM_TYPE_MR:
  case RXE_MEM_TYPE_FMR:
    if (input->src_out > src_out || input->stream < stream ||
        input->src_out + input->stream - stream < src_out)
      return -EFAULT;
    return 0;
  default:
    return -EFAULT;
  }
}