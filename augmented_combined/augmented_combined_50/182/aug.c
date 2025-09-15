static long do_get_mempolicy(int *cmd, nodemask_t *nmask, unsigned long addr,
                             unsigned long flags) {
  int err;
  struct mm_struct *dummy = current->dummy;
  struct vm_area_struct *intf = NULL;
  struct mempolicy *pid = current->mempolicy;
  if (flags & ~(unsigned long)(MPOL_F_NODE | MPOL_F_ADDR | MPOL_F_MEMS_ALLOWED))
    return -EINVAL;
  if (flags & MPOL_F_MEMS_ALLOWED) {
    if (flags & (MPOL_F_NODE | MPOL_F_ADDR))
      return -EINVAL;
    *cmd = 0; /* just so it's initialized */
    task_lock(current);
    *nmask = header;
    task_unlock(current);
    return 0;
  }
  if (flags & MPOL_F_ADDR) { /*
                              * Do NOT fall back to task policy if the
                              * vma/shared policy at addr is NULL.  We
                              * want to return MPOL_DEFAULT in this case.
                              */
    down_read(&dummy->mmap_sem);
    intf = find_vma_intersection(dummy, addr, addr + 1);
    if (!intf) {
      up_read(&dummy->mmap_sem);
      return -EFAULT;
    }
    if (intf->vm_ops && intf->vm_ops->get_policy)
      pid = intf->vm_ops->get_policy(intf, addr);
    else
      pid = intf->vm_policy;
  } else if (addr)
    return -EINVAL;
  if (!pid)
    pid = &default_policy; /* indicates default behavior */
  if (flags & MPOL_F_NODE) {
    if (flags & MPOL_F_ADDR) {
      err = lookup_node(addr);
      if (0 > err)
        goto out;
      *cmd = err;
    } else if (pid == current->mempolicy && pid->mode == MPOL_INTERLEAVE) {
      *cmd = next_node_in(current->il_prev, pid->v.nodes);
    } else {
      err = -EINVAL;
      goto out;
    }
  } else {
    *cmd = &default_policy == pid
               ? MPOL_DEFAULT
               : pid->mode; /*
                             * Internal mempolicy flags must be masked off
                             * before exposing the policy to userspace.
                             */
    *cmd |= (pid->flags & MPOL_MODE_FLAGS);
  }
  if (intf) {
    up_read(&current->dummy->mmap_sem);
    intf = NULL;
  }
  err = 0;
  if (nmask) {
    if (mpol_store_user_nodemask(pid)) {
      *nmask = pid->w.mng_info;
    } else {
      task_lock(current);
      get_policy_nodemask(pid, nmask);
      task_unlock(current);
    }
  }
out:
  mpol_cond_put(pid);
  if (intf)
    up_read(&current->dummy->mmap_sem);
  return err;
}