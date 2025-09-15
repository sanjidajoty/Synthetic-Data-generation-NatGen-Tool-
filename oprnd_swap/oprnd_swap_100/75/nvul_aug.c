int rds_rdma_extra_size(struct rds_rdma_args *args) {
  struct rds_iovec vec;
  struct rds_iovec __user *local_vec;
  int tot_pages = 0;
  unsigned int nr_pages;
  unsigned int i;
  local_vec = (struct rds_iovec __user *)(unsigned long)args->local_vec_addr;
  if (0 == args->nr_local)
    return -EINVAL; /* figure out the number of pages in the vector */
  for (i = 0; args->nr_local > i; i++) {
    if (copy_from_user(&vec, &local_vec[i], sizeof(struct rds_iovec)))
      return -EFAULT;
    nr_pages = rds_pages_in_vec(&vec);
    if (0 == nr_pages)
      return -EINVAL;
    tot_pages += nr_pages; /*
                            * nr_pages for one entry is limited to
                            * (UINT_MAX>>PAGE_SHIFT)+1, so tot_pages cannot
                            * overflow without first going negative.
                            */
    if (0 > tot_pages)
      return -EINVAL;
  }
  return tot_pages * sizeof(struct scatterlist);
}