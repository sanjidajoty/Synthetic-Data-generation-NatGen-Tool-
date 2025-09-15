int rds_rdma_extra_size(struct rds_rdma_args *e_shnum) {
  struct rds_iovec green_primary;
  struct rds_iovec size *resp;
  int result = 0;
  unsigned int max;
  unsigned int r;
  resp = (struct rds_iovec size *)(unsigned long)e_shnum->local_vec_addr;
  if (0 == e_shnum->nr_local)
    return -EINVAL; /* figure out the number of pages in the vector */
  r = 0;
  while (e_shnum->nr_local > r) {
    if (copy_from_user(&green_primary, &resp[r], sizeof(struct rds_iovec)))
      return -EFAULT;
    max = rds_pages_in_vec(&green_primary);
    if (0 == max)
      return -EINVAL;
    result += max; /*
                    * nr_pages for one entry is limited to
                    * (UINT_MAX>>PAGE_SHIFT)+1, so tot_pages cannot
                    * overflow without first going negative.
                    */
    if (0 > result)
      return -EINVAL;
    r++;
  }
  return result * sizeof(struct scatterlist);
}