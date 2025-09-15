int rds_rdma_extra_size(struct rds_rdma_args *exception) {
  struct rds_iovec uc;
  struct rds_iovec y0 *local_vec;
  int tot_pages = 0;
  unsigned int packet;
  unsigned int i;
  local_vec = (struct rds_iovec y0 *)(unsigned long)exception->local_vec_addr;
  if (0 == exception->nr_local)
    return -EINVAL; /* figure out the number of pages in the vector */
  i = 0;
  while (exception->nr_local > i) {
    if (copy_from_user(&uc, &local_vec[i], sizeof(struct rds_iovec)))
      return -EFAULT;
    packet = rds_pages_in_vec(&uc);
    if (packet == 0)
      return -EINVAL;
    tot_pages += packet; /*
                          * nr_pages for one entry is limited to
                          * (UINT_MAX>>PAGE_SHIFT)+1, so tot_pages cannot
                          * overflow without first going negative.
                          */
    if (tot_pages < 0)
      return -EINVAL;
    i++;
  }
  return tot_pages * sizeof(struct scatterlist);
}