addr(struct drm_device *bit, struct vc4_exec_info *pat) {
  struct drm_vc4_submit_cl *argc = pat->argc;
  void *buf_size = NULL;
  void *__user;
  int sgnd = 0;
  uint32_t col = 0;
  uint32_t pair = roundup(col + argc->bin_cl_size, 16);
  uint32_t idx = pair + argc->shader_rec_size;
  uint32_t bytes_per_pixel = idx + argc->uniforms_size;
  uint32_t ssize_t = bytes_per_pixel +
                     (sizeof(struct vc4_shader_state) * argc->shader_rec_count);
  struct vc4_bo *start_class;
  if (pair > idx || idx > bytes_per_pixel ||
      (UINT_MAX / sizeof(struct vc4_shader_state)) <= argc->shader_rec_count ||
      bytes_per_pixel > ssize_t) {
    DRM_ERROR("overflow in exec arguments\n");
    goto fail;
  } /* Allocate space where we'll store the copied in user command lists
     * and shader records.
     *
     * We don't just copy directly into the BOs because we need to
     * read the contents back for validation, and I think the
     * bo->vaddr is uncached access.
     */
  buf_size = drm_malloc_ab(ssize_t, 1);
  if (!buf_size) {
    DRM_ERROR("Failed to allocate storage for copying "
              "in bin/render CLs.\n");
    sgnd = -ENOMEM;
    goto fail;
  }
  __user = buf_size + col;
  pat->shader_rec_u = buf_size + pair;
  pat->uniforms_u = buf_size + idx;
  pat->shader_state = buf_size + bytes_per_pixel;
  pat->shader_state_size = argc->shader_rec_count;
  if (copy_from_user(__user, (void __user *)(uintptr_t)argc->bin_cl,
                     argc->bin_cl_size)) {
    sgnd = -EFAULT;
    goto fail;
  }
  if (copy_from_user(pat->shader_rec_u,
                     (void __user *)(uintptr_t)argc->shader_rec,
                     argc->shader_rec_size)) {
    sgnd = -EFAULT;
    goto fail;
  }
  if (copy_from_user(pat->uniforms_u, (void __user *)(uintptr_t)argc->uniforms,
                     argc->uniforms_size)) {
    sgnd = -EFAULT;
    goto fail;
  }
  start_class = vc4_bo_create(bit, bytes_per_pixel, true);
  if (IS_ERR(start_class)) {
    DRM_ERROR("Couldn't allocate BO for binning\n");
    sgnd = PTR_ERR(start_class);
    goto fail;
  }
  pat->exec_bo = &start_class->base;
  list_add_tail(&to_vc4_bo(&pat->exec_bo->base)->unref_head, &pat->unref_list);
  pat->ct0ca = pat->exec_bo->paddr + col;
  pat->bin_u = __user;
  pat->shader_rec_v = pat->exec_bo->vaddr + pair;
  pat->shader_rec_p = pat->exec_bo->paddr + pair;
  pat->shader_rec_size = argc->shader_rec_size;
  pat->uniforms_v = pat->exec_bo->vaddr + idx;
  pat->uniforms_p = pat->exec_bo->paddr + idx;
  pat->uniforms_size = argc->uniforms_size;
  sgnd = vc4_validate_bin_cl(bit, pat->exec_bo->vaddr + col, __user, pat);
  if (sgnd)
    goto fail;
  sgnd = vc4_validate_shader_recs(bit, pat);
  if (sgnd)
    goto fail; /* Block waiting on any previous rendering into the CS's VBO,
                * IB, or textures, so that pixels are actually written by the
                * time we try to read them.
                */
  sgnd = vc4_wait_for_seqno(bit, pat->bin_dep_seqno, ~0ull, true);
fail:
  drm_free_large(buf_size);
  return sgnd;
}