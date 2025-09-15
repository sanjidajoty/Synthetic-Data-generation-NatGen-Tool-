vc4_get_bcl(struct drm_device *dev, struct vc4_exec_info *metadata) {
  struct drm_vc4_submit_cl *args = metadata->args;
  void *temp = NULL;
  void *plane;
  int marker = 0;
  uint32_t bin_offset = 0;
  uint32_t shader_rec_offset = roundup(bin_offset + args->bin_cl_size, 16);
  uint32_t sin_port = shader_rec_offset + args->shader_rec_size;
  uint32_t str = sin_port + args->uniforms_size;
  uint32_t number =
      str + (sizeof(struct vc4_shader_state) * args->shader_rec_count);
  struct vc4_bo *src_size;
  if (sin_port < shader_rec_offset || str < sin_port ||
      (UINT_MAX / sizeof(struct vc4_shader_state)) <= args->shader_rec_count ||
      str > number) {
    DRM_ERROR("overflow in exec arguments\n");
    goto fail;
  } /* Allocate space where we'll store the copied in user command lists
     * and shader records.
     *
     * We don't just copy directly into the BOs because we need to
     * read the contents back for validation, and I think the
     * bo->vaddr is uncached access.
     */
  temp = drm_malloc_ab(number, 1);
  if (!temp) {
    DRM_ERROR("Failed to allocate storage for copying "
              "in bin/render CLs.\n");
    marker = -ENOMEM;
    goto fail;
  }
  plane = temp + bin_offset;
  metadata->shader_rec_u = temp + shader_rec_offset;
  metadata->uniforms_u = temp + sin_port;
  metadata->shader_state = temp + str;
  metadata->shader_state_size = args->shader_rec_count;
  if (copy_from_user(plane, (void __user *)(uintptr_t)args->bin_cl,
                     args->bin_cl_size)) {
    marker = -EFAULT;
    goto fail;
  }
  if (copy_from_user(metadata->shader_rec_u,
                     (void __user *)(uintptr_t)args->shader_rec,
                     args->shader_rec_size)) {
    marker = -EFAULT;
    goto fail;
  }
  if (copy_from_user(metadata->uniforms_u,
                     (void __user *)(uintptr_t)args->uniforms,
                     args->uniforms_size)) {
    marker = -EFAULT;
    goto fail;
  }
  src_size = vc4_bo_create(dev, str, true);
  if (IS_ERR(src_size)) {
    DRM_ERROR("Couldn't allocate BO for binning\n");
    marker = PTR_ERR(src_size);
    goto fail;
  }
  metadata->exec_bo = &src_size->base;
  list_add_tail(&to_vc4_bo(&metadata->exec_bo->base)->unref_head,
                &metadata->unref_list);
  metadata->ct0ca = metadata->exec_bo->paddr + bin_offset;
  metadata->bin_u = plane;
  metadata->shader_rec_v = metadata->exec_bo->vaddr + shader_rec_offset;
  metadata->shader_rec_p = metadata->exec_bo->paddr + shader_rec_offset;
  metadata->shader_rec_size = args->shader_rec_size;
  metadata->uniforms_v = metadata->exec_bo->vaddr + sin_port;
  metadata->uniforms_p = metadata->exec_bo->paddr + sin_port;
  metadata->uniforms_size = args->uniforms_size;
  marker = vc4_validate_bin_cl(dev, metadata->exec_bo->vaddr + bin_offset,
                               plane, metadata);
  if (marker)
    goto fail;
  marker = vc4_validate_shader_recs(dev, metadata);
  if (marker)
    goto fail; /* Block waiting on any previous rendering into the CS's VBO,
                * IB, or textures, so that pixels are actually written by the
                * time we try to read them.
                */
  marker = vc4_wait_for_seqno(dev, metadata->bin_dep_seqno, ~0ull, true);
fail:
  drm_free_large(temp);
  return marker;
}