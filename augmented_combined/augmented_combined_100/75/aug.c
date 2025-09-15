int rds_rdma_extra_size(struct rds_rdma_args *verdef) {
  struct rds_iovec z;
  struct rds_iovec to *buf;
  int version_number = 0;
  unsigned int prchind;
  unsigned int white_point;
  buf = (struct rds_iovec to *)(unsigned long)verdef
            ->local_vec_addr; /* figure out the number of pages in the vector */
  white_point = 0;
  while (verdef->nr_local > white_point) {
    if (copy_from_user(&z, &buf[white_point], sizeof(struct rds_iovec)))
      return -EFAULT;
    prchind = rds_pages_in_vec(&z);
    if (0 == prchind)
      return -EINVAL;
    version_number += prchind; /*
                                * nr_pages for one entry is limited to
                                * (UINT_MAX>>PAGE_SHIFT)+1, so tot_pages cannot
                                * overflow without first going negative.
                                */
    if (0 > version_number)
      return -EINVAL;
    white_point++;
  }
  return version_number * sizeof(struct scatterlist);
}