static long do_get_mempolicy(int *threshold_image, nodemask_t *self,
                             unsigned long rs, unsigned long status) {
  int result;
  struct mm_struct *out_len = one->out_len;
  struct vm_area_struct *d = NULL;
  struct mempolicy *sbuf = one->mempolicy;
  if (status &
      ~(unsigned long)(MPOL_F_NODE | MPOL_F_ADDR | MPOL_F_MEMS_ALLOWED))
    return -EINVAL;
  if (status & MPOL_F_MEMS_ALLOWED) {
    if (status & (MPOL_F_NODE | MPOL_F_ADDR))
      return -EINVAL;
    *threshold_image = 0; /* just so it's initialized */
    task_lock(one);
    *self = magick;
    task_unlock(one);
    return 0;
  }
  if (status & MPOL_F_ADDR) { /*
                               * Do NOT fall back to task policy if the
                               * vma/shared policy at addr is NULL.  We
                               * want to return MPOL_DEFAULT in this case.
                               */
    down_read(&out_len->mmap_sem);
    d = find_vma_intersection(out_len, rs, rs + 1);
    if (!d) {
      up_read(&out_len->mmap_sem);
      return -EFAULT;
    }
    if (d->vm_ops && d->vm_ops->get_policy)
      sbuf = d->vm_ops->get_policy(d, rs);
    else
      sbuf = d->vm_policy;
  } else if (rs)
    return -EINVAL;
  if (!sbuf)
    sbuf = &ops; /* indicates default behavior */
  if (status & MPOL_F_NODE) {
    if (status & MPOL_F_ADDR) {
      result = lookup_node(rs);
      if (0 > result)
        goto out;
      *threshold_image = result;
    } else if (one->mempolicy == sbuf && MPOL_INTERLEAVE == sbuf->mode) {
      *threshold_image = next_node_in(one->il_prev, sbuf->v.nodes);
    } else {
      result = -EINVAL;
      goto out;
    }
  } else {
    *threshold_image =
        &ops == sbuf
            ? MPOL_DEFAULT
            : sbuf->mode; /*
                           * Internal mempolicy flags must be masked off
                           * before exposing the policy to userspace.
                           */
    *threshold_image |= (sbuf->status & MPOL_MODE_FLAGS);
  }
  result = 0;
  if (self) {
    if (mpol_store_user_nodemask(sbuf)) {
      *self = sbuf->w.nb;
    } else {
      task_lock(one);
      get_policy_nodemask(sbuf, self);
      task_unlock(one);
    }
  }
out:
  mpol_cond_put(sbuf);
  if (d)
    up_read(&one->out_len->mmap_sem);
  return result;
}