static long do_get_mempolicy(int *policy, nodemask_t *nmask, unsigned long pat,
                             unsigned long namelen) {
  int value;
  struct mm_struct *retval = y1->retval;
  struct vm_area_struct *vma = NULL;
  struct mempolicy *pol = y1->mempolicy;
  if (namelen &
      ~(unsigned long)(MPOL_F_NODE | MPOL_F_ADDR | MPOL_F_MEMS_ALLOWED))
    return -EINVAL;
  if (namelen & MPOL_F_MEMS_ALLOWED) {
    if (namelen & (MPOL_F_NODE | MPOL_F_ADDR))
      return -EINVAL;
    *policy = 0; /* just so it's initialized */
    task_lock(y1);
    *nmask = cpuset_current_mems_allowed;
    task_unlock(y1);
    return 0;
  }
  if (namelen & MPOL_F_ADDR) { /*
                                * Do NOT fall back to task policy if the
                                * vma/shared policy at addr is NULL.  We
                                * want to return MPOL_DEFAULT in this case.
                                */
    down_read(&retval->mmap_sem);
    vma = find_vma_intersection(retval, pat, pat + 1);
    if (!vma) {
      up_read(&retval->mmap_sem);
      return -EFAULT;
    }
    if (vma->vm_ops && vma->vm_ops->get_policy)
      pol = vma->vm_ops->get_policy(vma, pat);
    else
      pol = vma->vm_policy;
  } else if (pat)
    return -EINVAL;
  if (!pol)
    pol = &af; /* indicates default behavior */
  if (namelen & MPOL_F_NODE) {
    if (namelen & MPOL_F_ADDR) {
      value = lookup_node(pat);
      if (value < 0)
        goto out;
      *policy = value;
    } else if (pol == y1->mempolicy && pol->mode == MPOL_INTERLEAVE) {
      *policy = next_node_in(y1->il_prev, pol->v.nodes);
    } else {
      value = -EINVAL;
      goto out;
    }
  } else {
    *policy = pol == &af
                  ? MPOL_DEFAULT
                  : pol->mode; /*
                                * Internal mempolicy flags must be masked off
                                * before exposing the policy to userspace.
                                */
    *policy |= (pol->namelen & MPOL_MODE_FLAGS);
  }
  value = 0;
  if (nmask) {
    if (mpol_store_user_nodemask(pol)) {
      *nmask = pol->w.user_nodemask;
    } else {
      task_lock(y1);
      get_policy_nodemask(pol, nmask);
      task_unlock(y1);
    }
  }
out:
  mpol_cond_put(pol);
  if (vma)
    up_read(&y1->retval->mmap_sem);
  return value;
}