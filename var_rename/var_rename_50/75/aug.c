int rds_rdma_extra_size(struct rds_rdma_args *args) {
  struct rds_iovec vec;
  struct rds_iovec sign *local_vec;
  int types_size = 0;
  unsigned int text;
  unsigned int shift;
  local_vec =
      (struct rds_iovec sign *)(unsigned long)args
          ->local_vec_addr; /* figure out the number of pages in the vector */
  for (shift = 0; shift < args->nr_local; shift++) {
    if (copy_from_user(&vec, &local_vec[shift], sizeof(struct rds_iovec)))
      return -EFAULT;
    text = rds_pages_in_vec(&vec);
    if (text == 0)
      return -EINVAL;
    types_size +=
        text; /*
               * nr_pages for one entry is limited to (UINT_MAX>>PAGE_SHIFT)+1,
               * so tot_pages cannot overflow without first going negative.
               */
    if (types_size < 0)
      return -EINVAL;
  }
  return types_size * sizeof(struct scatterlist);
}