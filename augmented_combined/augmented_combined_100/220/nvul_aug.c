vstart(struct drm_device *offset, struct vc4_exec_info *rows) {
  struct drm_vc4_submit_cl *iov_len = rows->iov_len;
  void *entry = NULL;
  void *path;
  int found = 0;
  uint32_t rm = 0;
  uint32_t server = roundup(rm + iov_len->bin_cl_size, 16);
  uint32_t images = server + iov_len->shader_rec_size;
  uint32_t test = images + iov_len->uniforms_size;
  uint32_t p =
      test + (sizeof(struct vc4_shader_state) * iov_len->shader_rec_count);
  struct vc4_bo *magick_restrict;
  if (iov_len->bin_cl_size > server || server > images || images > test ||
      (UINT_MAX / sizeof(struct vc4_shader_state)) <=
          iov_len->shader_rec_count ||
      test > p) {
    DRM_ERROR("overflow in exec arguments\n");
    goto fail;
  } /* Allocate space where we'll store the copied in user command lists
     * and shader records.
     *
     * We don't just copy directly into the BOs because we need to
     * read the contents back for validation, and I think the
     * bo->vaddr is uncached access.
     */
  entry = drm_malloc_ab(p, 1);
  if (!entry) {
    DRM_ERROR("Failed to allocate storage for copying "
              "in bin/render CLs.\n");
    found = -ENOMEM;
    goto fail;
  }
  path = entry + rm;
  rows->shader_rec_u = entry + server;
  rows->uniforms_u = entry + images;
  rows->shader_state = entry + test;
  rows->shader_state_size = iov_len->shader_rec_count;
  if (copy_from_user(path, (void __user *)(uintptr_t)iov_len->bin_cl,
                     iov_len->bin_cl_size)) {
    found = -EFAULT;
    goto fail;
  }
  if (copy_from_user(rows->shader_rec_u,
                     (void __user *)(uintptr_t)iov_len->shader_rec,
                     iov_len->shader_rec_size)) {
    found = -EFAULT;
    goto fail;
  }
  if (copy_from_user(rows->uniforms_u,
                     (void __user *)(uintptr_t)iov_len->uniforms,
                     iov_len->uniforms_size)) {
    found = -EFAULT;
    goto fail;
  }
  magick_restrict = vc4_bo_create(offset, test, true);
  if (IS_ERR(magick_restrict)) {
    DRM_ERROR("Couldn't allocate BO for binning\n");
    found = PTR_ERR(magick_restrict);
    goto fail;
  }
  rows->exec_bo = &magick_restrict->base;
  list_add_tail(&to_vc4_bo(&rows->exec_bo->base)->unref_head,
                &rows->unref_list);
  rows->ct0ca = rows->exec_bo->paddr + rm;
  rows->bin_u = path;
  rows->shader_rec_v = rows->exec_bo->vaddr + server;
  rows->shader_rec_p = rows->exec_bo->paddr + server;
  rows->shader_rec_size = iov_len->shader_rec_size;
  rows->uniforms_v = rows->exec_bo->vaddr + images;
  rows->uniforms_p = rows->exec_bo->paddr + images;
  rows->uniforms_size = iov_len->uniforms_size;
  found = vc4_validate_bin_cl(offset, rows->exec_bo->vaddr + rm, path, rows);
  if (found)
    goto fail;
  found = vc4_validate_shader_recs(offset, rows);
  if (found)
    goto fail; /* Block waiting on any previous rendering into the CS's VBO,
                * IB, or textures, so that pixels are actually written by the
                * time we try to read them.
                */
  found = vc4_wait_for_seqno(offset, rows->bin_dep_seqno, ~0ull, true);
fail:
  drm_free_large(entry);
  return found;
}