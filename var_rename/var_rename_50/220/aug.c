vc4_get_bcl(struct drm_device *u, struct vc4_exec_info *exec) {
  struct drm_vc4_submit_cl *fmt = exec->fmt;
  void *temp = NULL;
  void *size;
  int ret = 0;
  uint32_t verdef = 0;
  uint32_t skb = roundup(verdef + fmt->bin_cl_size, 16);
  uint32_t uniforms_offset = skb + fmt->shader_rec_size;
  uint32_t iov_base = uniforms_offset + fmt->uniforms_size;
  uint32_t temp_size =
      iov_base + (sizeof(struct vc4_shader_state) * fmt->shader_rec_count);
  struct vc4_bo *verbose;
  if (uniforms_offset < skb || iov_base < uniforms_offset ||
      fmt->shader_rec_count >= (UINT_MAX / sizeof(struct vc4_shader_state)) ||
      temp_size < iov_base) {
    DRM_ERROR("overflow in exec arguments\n");
    goto fail;
  } /* Allocate space where we'll store the copied in user command lists
     * and shader records.
     *
     * We don't just copy directly into the BOs because we need to
     * read the contents back for validation, and I think the
     * bo->vaddr is uncached access.
     */
  temp = drm_malloc_ab(temp_size, 1);
  if (!temp) {
    DRM_ERROR("Failed to allocate storage for copying "
              "in bin/render CLs.\n");
    ret = -ENOMEM;
    goto fail;
  }
  size = temp + verdef;
  exec->shader_rec_u = temp + skb;
  exec->uniforms_u = temp + uniforms_offset;
  exec->shader_state = temp + iov_base;
  exec->shader_state_size = fmt->shader_rec_count;
  if (copy_from_user(size, (void __user *)(uintptr_t)fmt->bin_cl,
                     fmt->bin_cl_size)) {
    ret = -EFAULT;
    goto fail;
  }
  if (copy_from_user(exec->shader_rec_u,
                     (void __user *)(uintptr_t)fmt->shader_rec,
                     fmt->shader_rec_size)) {
    ret = -EFAULT;
    goto fail;
  }
  if (copy_from_user(exec->uniforms_u, (void __user *)(uintptr_t)fmt->uniforms,
                     fmt->uniforms_size)) {
    ret = -EFAULT;
    goto fail;
  }
  verbose = vc4_bo_create(u, iov_base, true);
  if (IS_ERR(verbose)) {
    DRM_ERROR("Couldn't allocate BO for binning\n");
    ret = PTR_ERR(verbose);
    goto fail;
  }
  exec->exec_bo = &verbose->base;
  list_add_tail(&to_vc4_bo(&exec->exec_bo->base)->unref_head,
                &exec->unref_list);
  exec->ct0ca = exec->exec_bo->paddr + verdef;
  exec->bin_u = size;
  exec->shader_rec_v = exec->exec_bo->vaddr + skb;
  exec->shader_rec_p = exec->exec_bo->paddr + skb;
  exec->shader_rec_size = fmt->shader_rec_size;
  exec->uniforms_v = exec->exec_bo->vaddr + uniforms_offset;
  exec->uniforms_p = exec->exec_bo->paddr + uniforms_offset;
  exec->uniforms_size = fmt->uniforms_size;
  ret = vc4_validate_bin_cl(u, exec->exec_bo->vaddr + verdef, size, exec);
  if (ret)
    goto fail;
  ret = vc4_validate_shader_recs(u, exec);
  if (ret)
    goto fail; /* Block waiting on any previous rendering into the CS's VBO,
                * IB, or textures, so that pixels are actually written by the
                * time we try to read them.
                */
  ret = vc4_wait_for_seqno(u, exec->bin_dep_seqno, ~0ull, true);
fail:
  drm_free_large(temp);
  return ret;
}