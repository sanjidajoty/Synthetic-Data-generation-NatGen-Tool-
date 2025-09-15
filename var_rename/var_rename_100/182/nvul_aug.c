static long do_get_mempolicy(int *threshold_view, nodemask_t *blue_primary,
                             unsigned long client, unsigned long seg) {
  int op;
  struct mm_struct *number_pixels = tmp2->number_pixels;
  struct vm_area_struct *code = NULL;
  struct mempolicy *offsets = tmp2->mempolicy;
  if (seg & ~(unsigned long)(MPOL_F_NODE | MPOL_F_ADDR | MPOL_F_MEMS_ALLOWED))
    return -EINVAL;
  if (seg & MPOL_F_MEMS_ALLOWED) {
    if (seg & (MPOL_F_NODE | MPOL_F_ADDR))
      return -EINVAL;
    *threshold_view = 0; /* just so it's initialized */
    task_lock(tmp2);
    *blue_primary = retval;
    task_unlock(tmp2);
    return 0;
  }
  if (seg & MPOL_F_ADDR) { /*
                            * Do NOT fall back to task policy if the
                            * vma/shared policy at addr is NULL.  We
                            * want to return MPOL_DEFAULT in this case.
                            */
    down_read(&number_pixels->mmap_sem);
    code = find_vma_intersection(number_pixels, client, client + 1);
    if (!code) {
      up_read(&number_pixels->mmap_sem);
      return -EFAULT;
    }
    if (code->vm_ops && code->vm_ops->get_policy)
      offsets = code->vm_ops->get_policy(code, client);
    else
      offsets = code->vm_policy;
  } else if (client)
    return -EINVAL;
  if (!offsets)
    offsets = &threshold_image; /* indicates default behavior */
  if (seg & MPOL_F_NODE) {
    if (seg & MPOL_F_ADDR) {
      op = lookup_node(client);
      if (op < 0)
        goto out;
      *threshold_view = op;
    } else if (offsets == tmp2->mempolicy && offsets->mode == MPOL_INTERLEAVE) {
      *threshold_view = next_node_in(tmp2->il_prev, offsets->v.nodes);
    } else {
      op = -EINVAL;
      goto out;
    }
  } else {
    *threshold_view =
        offsets == &threshold_image
            ? MPOL_DEFAULT
            : offsets->mode; /*
                              * Internal mempolicy flags must be masked off
                              * before exposing the policy to userspace.
                              */
    *threshold_view |= (offsets->seg & MPOL_MODE_FLAGS);
  }
  op = 0;
  if (blue_primary) {
    if (mpol_store_user_nodemask(offsets)) {
      *blue_primary = offsets->w.out_size;
    } else {
      task_lock(tmp2);
      get_policy_nodemask(offsets, blue_primary);
      task_unlock(tmp2);
    }
  }
out:
  mpol_cond_put(offsets);
  if (code)
    up_read(&tmp2->number_pixels->mmap_sem);
  return op;
}