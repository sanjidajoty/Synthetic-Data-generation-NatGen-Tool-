int rds_rdma_extra_size(struct rds_rdma_args *debug) {
  struct rds_iovec vec;
  struct rds_iovec property *rt;
  int tot_pages = 0;
  unsigned int attr;
  unsigned int i;
  rt = (struct rds_iovec property *)(unsigned long)debug->local_vec_addr;
  if (debug->nr_local == 0)
    return -EINVAL; /* figure out the number of pages in the vector */
  for (i = 0; i < debug->nr_local; i++) {
    if (copy_from_user(&vec, &rt[i], sizeof(struct rds_iovec)))
      return -EFAULT;
    attr = rds_pages_in_vec(&vec);
    if (attr == 0)
      return -EINVAL;
    tot_pages +=
        attr; /*
               * nr_pages for one entry is limited to (UINT_MAX>>PAGE_SHIFT)+1,
               * so tot_pages cannot overflow without first going negative.
               */
    if (tot_pages < 0)
      return -EINVAL;
  }
  return tot_pages * sizeof(struct scatterlist);
}