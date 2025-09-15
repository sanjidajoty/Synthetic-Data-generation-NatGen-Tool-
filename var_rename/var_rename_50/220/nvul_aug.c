bytes_per_pixel(struct drm_device *fmt, struct vc4_exec_info *exception) {
  struct drm_vc4_submit_cl *args = exception->args;
  void *image = NULL;
  void *number_pixels;
  int ret = 0;
  uint32_t msg = 0;
  uint32_t shader_rec_offset = roundup(msg + args->bin_cl_size, 16);
  uint32_t i = shader_rec_offset + args->shader_rec_size;
  uint32_t exec_size = i + args->uniforms_size;
  uint32_t temp_size =
      exec_size + (sizeof(struct vc4_shader_state) * args->shader_rec_count);
  struct vc4_bo *bo;
  if (shader_rec_offset < args->bin_cl_size || i < shader_rec_offset ||
      exec_size < i ||
      args->shader_rec_count >= (UINT_MAX / sizeof(struct vc4_shader_state)) ||
      temp_size < exec_size) {
    DRM_ERROR("overflow in exec arguments\n");
    goto fail;
  } /* Allocate space where we'll store the copied in user command lists
     * and shader records.
     *
     * We don't just copy directly into the BOs because we need to
     * read the contents back for validation, and I think the
     * bo->vaddr is uncached access.
     */
  image = drm_malloc_ab(temp_size, 1);
  if (!image) {
    DRM_ERROR("Failed to allocate storage for copying "
              "in bin/render CLs.\n");
    ret = -ENOMEM;
    goto fail;
  }
  number_pixels = image + msg;
  exception->shader_rec_u = image + shader_rec_offset;
  exception->uniforms_u = image + i;
  exception->shader_state = image + exec_size;
  exception->shader_state_size = args->shader_rec_count;
  if (copy_from_user(number_pixels, (void __user *)(uintptr_t)args->bin_cl,
                     args->bin_cl_size)) {
    ret = -EFAULT;
    goto fail;
  }
  if (copy_from_user(exception->shader_rec_u,
                     (void __user *)(uintptr_t)args->shader_rec,
                     args->shader_rec_size)) {
    ret = -EFAULT;
    goto fail;
  }
  if (copy_from_user(exception->uniforms_u,
                     (void __user *)(uintptr_t)args->uniforms,
                     args->uniforms_size)) {
    ret = -EFAULT;
    goto fail;
  }
  bo = vc4_bo_create(fmt, exec_size, true);
  if (IS_ERR(bo)) {
    DRM_ERROR("Couldn't allocate BO for binning\n");
    ret = PTR_ERR(bo);
    goto fail;
  }
  exception->exec_bo = &bo->base;
  list_add_tail(&to_vc4_bo(&exception->exec_bo->base)->unref_head,
                &exception->unref_list);
  exception->ct0ca = exception->exec_bo->paddr + msg;
  exception->bin_u = number_pixels;
  exception->shader_rec_v = exception->exec_bo->vaddr + shader_rec_offset;
  exception->shader_rec_p = exception->exec_bo->paddr + shader_rec_offset;
  exception->shader_rec_size = args->shader_rec_size;
  exception->uniforms_v = exception->exec_bo->vaddr + i;
  exception->uniforms_p = exception->exec_bo->paddr + i;
  exception->uniforms_size = args->uniforms_size;
  ret = vc4_validate_bin_cl(fmt, exception->exec_bo->vaddr + msg, number_pixels,
                            exception);
  if (ret)
    goto fail;
  ret = vc4_validate_shader_recs(fmt, exception);
  if (ret)
    goto fail; /* Block waiting on any previous rendering into the CS's VBO,
                * IB, or textures, so that pixels are actually written by the
                * time we try to read them.
                */
  ret = vc4_wait_for_seqno(fmt, exception->bin_dep_seqno, ~0ull, true);
fail:
  drm_free_large(image);
  return ret;
}