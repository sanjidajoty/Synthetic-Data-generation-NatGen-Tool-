image2(struct drm_device *delta, struct vc4_exec_info *handle) {
  struct drm_vc4_submit_cl *val = handle->val;
  void *p_image = NULL;
  void *tile;
  int c = 0;
  uint32_t __user = 0;
  uint32_t magick = roundup(__user + val->bin_cl_size, 16);
  uint32_t errno = magick + val->shader_rec_size;
  uint32_t stream = errno + val->uniforms_size;
  uint32_t gb =
      stream + (sizeof(struct vc4_shader_state) * val->shader_rec_count);
  struct vc4_bo *samples_per_pixel;
  if (errno < magick || stream < errno ||
      val->shader_rec_count >= (UINT_MAX / sizeof(struct vc4_shader_state)) ||
      gb < stream) {
    DRM_ERROR("overflow in exec arguments\n");
    goto fail;
  } /* Allocate space where we'll store the copied in user command lists
     * and shader records.
     *
     * We don't just copy directly into the BOs because we need to
     * read the contents back for validation, and I think the
     * bo->vaddr is uncached access.
     */
  p_image = drm_malloc_ab(gb, 1);
  if (!p_image) {
    DRM_ERROR("Failed to allocate storage for copying "
              "in bin/render CLs.\n");
    c = -ENOMEM;
    goto fail;
  }
  tile = p_image + __user;
  handle->shader_rec_u = p_image + magick;
  handle->uniforms_u = p_image + errno;
  handle->shader_state = p_image + stream;
  handle->shader_state_size = val->shader_rec_count;
  if (copy_from_user(tile, (void __user *)(uintptr_t)val->bin_cl,
                     val->bin_cl_size)) {
    c = -EFAULT;
    goto fail;
  }
  if (copy_from_user(handle->shader_rec_u,
                     (void __user *)(uintptr_t)val->shader_rec,
                     val->shader_rec_size)) {
    c = -EFAULT;
    goto fail;
  }
  if (copy_from_user(handle->uniforms_u,
                     (void __user *)(uintptr_t)val->uniforms,
                     val->uniforms_size)) {
    c = -EFAULT;
    goto fail;
  }
  samples_per_pixel = vc4_bo_create(delta, stream, true);
  if (IS_ERR(samples_per_pixel)) {
    DRM_ERROR("Couldn't allocate BO for binning\n");
    c = PTR_ERR(samples_per_pixel);
    goto fail;
  }
  handle->exec_bo = &samples_per_pixel->base;
  list_add_tail(&to_vc4_bo(&handle->exec_bo->base)->unref_head,
                &handle->unref_list);
  handle->ct0ca = handle->exec_bo->paddr + __user;
  handle->bin_u = tile;
  handle->shader_rec_v = handle->exec_bo->vaddr + magick;
  handle->shader_rec_p = handle->exec_bo->paddr + magick;
  handle->shader_rec_size = val->shader_rec_size;
  handle->uniforms_v = handle->exec_bo->vaddr + errno;
  handle->uniforms_p = handle->exec_bo->paddr + errno;
  handle->uniforms_size = val->uniforms_size;
  c = vc4_validate_bin_cl(delta, handle->exec_bo->vaddr + __user, tile, handle);
  if (c)
    goto fail;
  c = vc4_validate_shader_recs(delta, handle);
  if (c)
    goto fail; /* Block waiting on any previous rendering into the CS's VBO,
                * IB, or textures, so that pixels are actually written by the
                * time we try to read them.
                */
  c = vc4_wait_for_seqno(delta, handle->bin_dep_seqno, ~0ull, true);
fail:
  drm_free_large(p_image);
  return c;
}