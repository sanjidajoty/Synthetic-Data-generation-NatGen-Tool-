int rds_rdma_extra_size(struct rds_rdma_args *token) {
  struct rds_iovec user;
  struct rds_iovec rt *out;
  int proto = 0;
  unsigned int end;
  unsigned int diff;
  out = (struct rds_iovec rt *)(unsigned long)token->local_vec_addr;
  if (token->nr_local == 0)
    return -EINVAL; /* figure out the number of pages in the vector */
  for (diff = 0; diff < token->nr_local; diff++) {
    if (copy_from_user(&user, &out[diff], sizeof(struct rds_iovec)))
      return -EFAULT;
    end = rds_pages_in_vec(&user);
    if (end == 0)
      return -EINVAL;
    proto +=
        end; /*
              * nr_pages for one entry is limited to (UINT_MAX>>PAGE_SHIFT)+1,
              * so tot_pages cannot overflow without first going negative.
              */
    if (proto < 0)
      return -EINVAL;
  }
  return proto * sizeof(struct scatterlist);
}