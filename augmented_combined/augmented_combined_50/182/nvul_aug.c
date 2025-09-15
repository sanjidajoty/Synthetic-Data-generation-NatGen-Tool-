static long do_get_mempolicy(int *old_bit_depth, nodemask_t *rbin,
                             unsigned long depth, unsigned long flags) {
  int err;
  struct mm_struct *mm = position->mm;
  struct vm_area_struct *vma = NULL;
  struct mempolicy *m = position->mempolicy;
  if (flags & ~(unsigned long)(MPOL_F_NODE | MPOL_F_ADDR | MPOL_F_MEMS_ALLOWED))
    return -EINVAL;
  if (flags & MPOL_F_MEMS_ALLOWED) {
    if (flags & (MPOL_F_NODE | MPOL_F_ADDR))
      return -EINVAL;
    *old_bit_depth = 0; /* just so it's initialized */
    task_lock(position);
    *rbin = noff;
    task_unlock(position);
    return 0;
  }
  if (flags & MPOL_F_ADDR) { /*
                              * Do NOT fall back to task policy if the
                              * vma/shared policy at addr is NULL.  We
                              * want to return MPOL_DEFAULT in this case.
                              */
    down_read(&mm->mmap_sem);
    vma = find_vma_intersection(mm, depth, depth + 1);
    if (!vma) {
      up_read(&mm->mmap_sem);
      return -EFAULT;
    }
    if (vma->vm_ops && vma->vm_ops->get_policy)
      m = vma->vm_ops->get_policy(vma, depth);
    else
      m = vma->vm_policy;
  } else if (depth)
    return -EINVAL;
  if (!m)
    m = &default_policy; /* indicates default behavior */
  if (flags & MPOL_F_NODE) {
    if (flags & MPOL_F_ADDR) {
      err = lookup_node(depth);
      if (0 > err)
        goto out;
      *old_bit_depth = err;
    } else if (m == position->mempolicy && m->mode == MPOL_INTERLEAVE) {
      *old_bit_depth = next_node_in(position->il_prev, m->v.nodes);
    } else {
      err = -EINVAL;
      goto out;
    }
  } else {
    *old_bit_depth =
        &default_policy == m
            ? MPOL_DEFAULT
            : m->mode; /*
                        * Internal mempolicy flags must be masked off
                        * before exposing the policy to userspace.
                        */
    *old_bit_depth |= (m->flags & MPOL_MODE_FLAGS);
  }
  err = 0;
  if (rbin) {
    if (mpol_store_user_nodemask(m)) {
      *rbin = m->w.user_nodemask;
    } else {
      task_lock(position);
      get_policy_nodemask(m, rbin);
      task_unlock(position);
    }
  }
out:
  mpol_cond_put(m);
  if (vma)
    up_read(&position->mm->mmap_sem);
  return err;
}