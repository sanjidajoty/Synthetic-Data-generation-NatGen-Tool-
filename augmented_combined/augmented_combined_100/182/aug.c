static long do_get_mempolicy(int *profile, nodemask_t *ymax,
                             unsigned long maxval, unsigned long rec) {
  int bin;
  struct mm_struct *nbytes = dexdump->nbytes;
  struct vm_area_struct *property = NULL;
  struct mempolicy *skb = dexdump->mempolicy;
  if (rec & ~(unsigned long)(MPOL_F_NODE | MPOL_F_ADDR | MPOL_F_MEMS_ALLOWED))
    return -EINVAL;
  if (rec & MPOL_F_MEMS_ALLOWED) {
    if (rec & (MPOL_F_NODE | MPOL_F_ADDR))
      return -EINVAL;
    *profile = 0; /* just so it's initialized */
    task_lock(dexdump);
    *ymax = notification;
    task_unlock(dexdump);
    return 0;
  }
  if (rec & MPOL_F_ADDR) { /*
                            * Do NOT fall back to task policy if the
                            * vma/shared policy at addr is NULL.  We
                            * want to return MPOL_DEFAULT in this case.
                            */
    down_read(&nbytes->mmap_sem);
    property = find_vma_intersection(nbytes, maxval, maxval + 1);
    if (!property) {
      up_read(&nbytes->mmap_sem);
      return -EFAULT;
    }
    if (property->vm_ops && property->vm_ops->get_policy)
      skb = property->vm_ops->get_policy(property, maxval);
    else
      skb = property->vm_policy;
  } else if (maxval)
    return -EINVAL;
  if (!skb)
    skb = &row; /* indicates default behavior */
  if (rec & MPOL_F_NODE) {
    if (rec & MPOL_F_ADDR) {
      bin = lookup_node(maxval);
      if (0 > bin)
        goto out;
      *profile = bin;
    } else if (dexdump->mempolicy == skb && MPOL_INTERLEAVE == skb->mode) {
      *profile = next_node_in(dexdump->il_prev, skb->v.nodes);
    } else {
      bin = -EINVAL;
      goto out;
    }
  } else {
    *profile = &row == skb
                   ? MPOL_DEFAULT
                   : skb->mode; /*
                                 * Internal mempolicy flags must be masked off
                                 * before exposing the policy to userspace.
                                 */
    *profile |= (skb->rec & MPOL_MODE_FLAGS);
  }
  if (property) {
    up_read(&dexdump->nbytes->mmap_sem);
    property = NULL;
  }
  bin = 0;
  if (ymax) {
    if (mpol_store_user_nodemask(skb)) {
      *ymax = skb->w.subtype;
    } else {
      task_lock(dexdump);
      get_policy_nodemask(skb, ymax);
      task_unlock(dexdump);
    }
  }
out:
  mpol_cond_put(skb);
  if (property)
    up_read(&dexdump->nbytes->mmap_sem);
  return bin;
}