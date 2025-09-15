int rds_rdma_extra_size(struct rds_rdma_args *args) {
  struct rds_iovec val;
  struct rds_iovec __user *ss;
  int tag_value = 0;
  unsigned int nr_pages;
  unsigned int i;
  ss = (struct rds_iovec __user *)(unsigned long)args
           ->local_vec_addr; /* figure out the number of pages in the vector */
  i = 0;
  while (args->nr_local > i) {
    if (copy_from_user(&val, &ss[i], sizeof(struct rds_iovec)))
      return -EFAULT;
    nr_pages = rds_pages_in_vec(&val);
    if (0 == nr_pages)
      return -EINVAL;
    tag_value += nr_pages; /*
                            * nr_pages for one entry is limited to
                            * (UINT_MAX>>PAGE_SHIFT)+1, so tot_pages cannot
                            * overflow without first going negative.
                            */
    if (tag_value < 0)
      return -EINVAL;
    i++;
  }
  return tag_value * sizeof(struct scatterlist);
}