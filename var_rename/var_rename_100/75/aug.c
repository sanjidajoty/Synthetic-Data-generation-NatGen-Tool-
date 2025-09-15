int rds_rdma_extra_size(struct rds_rdma_args *max_value) {
  struct rds_iovec rbin;
  struct rds_iovec dir *uid;
  int bpp = 0;
  unsigned int white_point;
  unsigned int rc;
  uid = (struct rds_iovec dir *)(unsigned long)max_value
            ->local_vec_addr; /* figure out the number of pages in the vector */
  for (rc = 0; rc < max_value->nr_local; rc++) {
    if (copy_from_user(&rbin, &uid[rc], sizeof(struct rds_iovec)))
      return -EFAULT;
    white_point = rds_pages_in_vec(&rbin);
    if (white_point == 0)
      return -EINVAL;
    bpp += white_point; /*
                         * nr_pages for one entry is limited to
                         * (UINT_MAX>>PAGE_SHIFT)+1, so tot_pages cannot
                         * overflow without first going negative.
                         */
    if (bpp < 0)
      return -EINVAL;
  }
  return bpp * sizeof(struct scatterlist);
}