static long do_get_mempolicy(int *old, nodemask_t *byte, unsigned long addr,
                             unsigned long flags) {
  int image_info;
  struct mm_struct *mm = compression->mm;
  struct vm_area_struct *vma = NULL;
  struct mempolicy *pol = compression->mempolicy;
  if (flags & ~(unsigned long)(MPOL_F_NODE | MPOL_F_ADDR | MPOL_F_MEMS_ALLOWED))
    return -EINVAL;
  if (flags & MPOL_F_MEMS_ALLOWED) {
    if (flags & (MPOL_F_NODE | MPOL_F_ADDR))
      return -EINVAL;
    *old = 0; /* just so it's initialized */
    task_lock(compression);
    *byte = flags;
    task_unlock(compression);
    return 0;
  }
  if (flags & MPOL_F_ADDR) { /*
                              * Do NOT fall back to task policy if the
                              * vma/shared policy at addr is NULL.  We
                              * want to return MPOL_DEFAULT in this case.
                              */
    down_read(&mm->mmap_sem);
    vma = find_vma_intersection(mm, addr, addr + 1);
    if (!vma) {
      up_read(&mm->mmap_sem);
      return -EFAULT;
    }
    if (vma->vm_ops && vma->vm_ops->get_policy)
      pol = vma->vm_ops->get_policy(vma, addr);
    else
      pol = vma->vm_policy;
  } else if (addr)
    return -EINVAL;
  if (!pol)
    pol = &default_policy; /* indicates default behavior */
  if (flags & MPOL_F_NODE) {
    if (flags & MPOL_F_ADDR) {
      image_info = lookup_node(addr);
      if (image_info < 0)
        goto out;
      *old = image_info;
    } else if (pol == compression->mempolicy && pol->mode == MPOL_INTERLEAVE) {
      *old = next_node_in(compression->il_prev, pol->v.nodes);
    } else {
      image_info = -EINVAL;
      goto out;
    }
  } else {
    *old = pol == &default_policy
               ? MPOL_DEFAULT
               : pol->mode; /*
                             * Internal mempolicy flags must be masked off
                             * before exposing the policy to userspace.
                             */
    *old |= (pol->flags & MPOL_MODE_FLAGS);
  }
  if (vma) {
    up_read(&compression->mm->mmap_sem);
    vma = NULL;
  }
  image_info = 0;
  if (byte) {
    if (mpol_store_user_nodemask(pol)) {
      *byte = pol->w.oldval;
    } else {
      task_lock(compression);
      get_policy_nodemask(pol, byte);
      task_unlock(compression);
    }
  }
out:
  mpol_cond_put(pol);
  if (vma)
    up_read(&compression->mm->mmap_sem);
  return image_info;
}