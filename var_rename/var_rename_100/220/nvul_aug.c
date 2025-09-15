rowbytes(struct drm_device *number_colors, struct vc4_exec_info *pixel_info) {
  struct drm_vc4_submit_cl *reg = pixel_info->reg;
  void *traits = NULL;
  void *info;
  int try0 = 0;
  uint32_t rotated_image = 0;
  uint32_t nl = roundup(rotated_image + reg->bin_cl_size, 16);
  uint32_t ts = nl + reg->shader_rec_size;
  uint32_t rpy = ts + reg->uniforms_size;
  uint32_t out_size =
      rpy + (sizeof(struct vc4_shader_state) * reg->shader_rec_count);
  struct vc4_bo *verbose;
  if (nl < reg->bin_cl_size || ts < nl || rpy < ts ||
      reg->shader_rec_count >= (UINT_MAX / sizeof(struct vc4_shader_state)) ||
      out_size < rpy) {
    DRM_ERROR("overflow in exec arguments\n");
    goto fail;
  } /* Allocate space where we'll store the copied in user command lists
     * and shader records.
     *
     * We don't just copy directly into the BOs because we need to
     * read the contents back for validation, and I think the
     * bo->vaddr is uncached access.
     */
  traits = drm_malloc_ab(out_size, 1);
  if (!traits) {
    DRM_ERROR("Failed to allocate storage for copying "
              "in bin/render CLs.\n");
    try0 = -ENOMEM;
    goto fail;
  }
  info = traits + rotated_image;
  pixel_info->shader_rec_u = traits + nl;
  pixel_info->uniforms_u = traits + ts;
  pixel_info->shader_state = traits + rpy;
  pixel_info->shader_state_size = reg->shader_rec_count;
  if (copy_from_user(info, (void __user *)(uintptr_t)reg->bin_cl,
                     reg->bin_cl_size)) {
    try0 = -EFAULT;
    goto fail;
  }
  if (copy_from_user(pixel_info->shader_rec_u,
                     (void __user *)(uintptr_t)reg->shader_rec,
                     reg->shader_rec_size)) {
    try0 = -EFAULT;
    goto fail;
  }
  if (copy_from_user(pixel_info->uniforms_u,
                     (void __user *)(uintptr_t)reg->uniforms,
                     reg->uniforms_size)) {
    try0 = -EFAULT;
    goto fail;
  }
  verbose = vc4_bo_create(number_colors, rpy, true);
  if (IS_ERR(verbose)) {
    DRM_ERROR("Couldn't allocate BO for binning\n");
    try0 = PTR_ERR(verbose);
    goto fail;
  }
  pixel_info->exec_bo = &verbose->base;
  list_add_tail(&to_vc4_bo(&pixel_info->exec_bo->base)->unref_head,
                &pixel_info->unref_list);
  pixel_info->ct0ca = pixel_info->exec_bo->paddr + rotated_image;
  pixel_info->bin_u = info;
  pixel_info->shader_rec_v = pixel_info->exec_bo->vaddr + nl;
  pixel_info->shader_rec_p = pixel_info->exec_bo->paddr + nl;
  pixel_info->shader_rec_size = reg->shader_rec_size;
  pixel_info->uniforms_v = pixel_info->exec_bo->vaddr + ts;
  pixel_info->uniforms_p = pixel_info->exec_bo->paddr + ts;
  pixel_info->uniforms_size = reg->uniforms_size;
  try0 = vc4_validate_bin_cl(number_colors,
                             pixel_info->exec_bo->vaddr + rotated_image, info,
                             pixel_info);
  if (try0)
    goto fail;
  try0 = vc4_validate_shader_recs(number_colors, pixel_info);
  if (try0)
    goto fail; /* Block waiting on any previous rendering into the CS's VBO,
                * IB, or textures, so that pixels are actually written by the
                * time we try to read them.
                */
  try0 =
      vc4_wait_for_seqno(number_colors, pixel_info->bin_dep_seqno, ~0ull, true);
fail:
  drm_free_large(traits);
  return try0;
}