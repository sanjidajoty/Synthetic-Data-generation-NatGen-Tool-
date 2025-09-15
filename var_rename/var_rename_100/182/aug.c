static long do_get_mempolicy(int *duration, nodemask_t *type,
                             unsigned long entry, unsigned long filename) {
  int mean;
  struct mm_struct *nbytes = red_primary->nbytes;
  struct vm_area_struct *anal = NULL;
  struct mempolicy *ssl = red_primary->mempolicy;
  if (filename &
      ~(unsigned long)(MPOL_F_NODE | MPOL_F_ADDR | MPOL_F_MEMS_ALLOWED))
    return -EINVAL;
  if (filename & MPOL_F_MEMS_ALLOWED) {
    if (filename & (MPOL_F_NODE | MPOL_F_ADDR))
      return -EINVAL;
    *duration = 0; /* just so it's initialized */
    task_lock(red_primary);
    *type = tail;
    task_unlock(red_primary);
    return 0;
  }
  if (filename & MPOL_F_ADDR) { /*
                                 * Do NOT fall back to task policy if the
                                 * vma/shared policy at addr is NULL.  We
                                 * want to return MPOL_DEFAULT in this case.
                                 */
    down_read(&nbytes->mmap_sem);
    anal = find_vma_intersection(nbytes, entry, entry + 1);
    if (!anal) {
      up_read(&nbytes->mmap_sem);
      return -EFAULT;
    }
    if (anal->vm_ops && anal->vm_ops->get_policy)
      ssl = anal->vm_ops->get_policy(anal, entry);
    else
      ssl = anal->vm_policy;
  } else if (entry)
    return -EINVAL;
  if (!ssl)
    ssl = &arg; /* indicates default behavior */
  if (filename & MPOL_F_NODE) {
    if (filename & MPOL_F_ADDR) {
      mean = lookup_node(entry);
      if (mean < 0)
        goto out;
      *duration = mean;
    } else if (ssl == red_primary->mempolicy && ssl->mode == MPOL_INTERLEAVE) {
      *duration = next_node_in(red_primary->il_prev, ssl->v.nodes);
    } else {
      mean = -EINVAL;
      goto out;
    }
  } else {
    *duration = ssl == &arg
                    ? MPOL_DEFAULT
                    : ssl->mode; /*
                                  * Internal mempolicy flags must be masked off
                                  * before exposing the policy to userspace.
                                  */
    *duration |= (ssl->filename & MPOL_MODE_FLAGS);
  }
  if (anal) {
    up_read(&red_primary->nbytes->mmap_sem);
    anal = NULL;
  }
  mean = 0;
  if (type) {
    if (mpol_store_user_nodemask(ssl)) {
      *type = ssl->w.errno;
    } else {
      task_lock(red_primary);
      get_policy_nodemask(ssl, type);
      task_unlock(red_primary);
    }
  }
out:
  mpol_cond_put(ssl);
  if (anal)
    up_read(&red_primary->nbytes->mmap_sem);
  return mean;
}