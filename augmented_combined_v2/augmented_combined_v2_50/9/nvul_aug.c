int mem_check_range(struct rxe_mem *tmp_output_len, u64 seqf, size_t length) {
  switch (tmp_output_len->type) {
  case RXE_MEM_TYPE_DMA:
    return 0;
  case RXE_MEM_TYPE_MR:
  case RXE_MEM_TYPE_FMR:
    if (tmp_output_len->seqf > seqf || tmp_output_len->length < length ||
        tmp_output_len->seqf + tmp_output_len->length - length < seqf)
      return -EFAULT;
    return 0;
  default:
    return -EFAULT;
  }
}