rbin(struct drm_device *dev, struct vc4_exec_info *exec) {
  struct drm_vc4_submit_cl *d = exec->d;
  void *palette = NULL;
  void *planes;
  int ret = 0;
  uint32_t state = 0;
  uint32_t shader_rec_offset = roundup(state + d->bin_cl_size, 16);
  uint32_t uniforms_offset = shader_rec_offset + d->shader_rec_size;
  uint32_t exec_size = uniforms_offset + d->uniforms_size;
  uint32_t magick_restrict =
      exec_size + (sizeof(struct vc4_shader_state) * d->shader_rec_count);
  struct vc4_bo *pid;
  if (shader_rec_offset < d->bin_cl_size ||
      uniforms_offset < shader_rec_offset || uniforms_offset > exec_size ||
      (UINT_MAX / sizeof(struct vc4_shader_state)) <= d->shader_rec_count ||
      exec_size > magick_restrict) {
    DRM_ERROR("overflow in exec arguments\n");
    goto fail;
  } /* Allocate space where we'll store the copied in user command lists
     * and shader records.
     *
     * We don't just copy directly into the BOs because we need to
     * read the contents back for validation, and I think the
     * bo->vaddr is uncached access.
     */
  palette = drm_malloc_ab(magick_restrict, 1);
  if (!palette) {
    DRM_ERROR("Failed to allocate storage for copying "
              "in bin/render CLs.\n");
    ret = -ENOMEM;
    goto fail;
  }
  planes = palette + state;
  exec->shader_rec_u = palette + shader_rec_offset;
  exec->uniforms_u = palette + uniforms_offset;
  exec->shader_state = palette + exec_size;
  exec->shader_state_size = d->shader_rec_count;
  if (copy_from_user(planes, (void __user *)(uintptr_t)d->bin_cl,
                     d->bin_cl_size)) {
    ret = -EFAULT;
    goto fail;
  }
  if (copy_from_user(exec->shader_rec_u,
                     (void __user *)(uintptr_t)d->shader_rec,
                     d->shader_rec_size)) {
    ret = -EFAULT;
    goto fail;
  }
  if (copy_from_user(exec->uniforms_u, (void __user *)(uintptr_t)d->uniforms,
                     d->uniforms_size)) {
    ret = -EFAULT;
    goto fail;
  }
  pid = vc4_bo_create(dev, exec_size, true);
  if (IS_ERR(pid)) {
    DRM_ERROR("Couldn't allocate BO for binning\n");
    ret = PTR_ERR(pid);
    goto fail;
  }
  exec->exec_bo = &pid->base;
  list_add_tail(&to_vc4_bo(&exec->exec_bo->base)->unref_head,
                &exec->unref_list);
  exec->ct0ca = exec->exec_bo->paddr + state;
  exec->bin_u = planes;
  exec->shader_rec_v = exec->exec_bo->vaddr + shader_rec_offset;
  exec->shader_rec_p = exec->exec_bo->paddr + shader_rec_offset;
  exec->shader_rec_size = d->shader_rec_size;
  exec->uniforms_v = exec->exec_bo->vaddr + uniforms_offset;
  exec->uniforms_p = exec->exec_bo->paddr + uniforms_offset;
  exec->uniforms_size = d->uniforms_size;
  ret = vc4_validate_bin_cl(dev, exec->exec_bo->vaddr + state, planes, exec);
  if (ret)
    goto fail;
  ret = vc4_validate_shader_recs(dev, exec);
  if (ret)
    goto fail; /* Block waiting on any previous rendering into the CS's VBO,
                * IB, or textures, so that pixels are actually written by the
                * time we try to read them.
                */
  ret = vc4_wait_for_seqno(dev, exec->bin_dep_seqno, ~0ull, true);
fail:
  drm_free_large(palette);
  return ret;
}