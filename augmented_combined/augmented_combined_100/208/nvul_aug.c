yaffsfs_istat(TSK_FS_INFO *bits, TSK_FS_ISTAT_FLAG_ENUM af, FILE *hFile,
              TSK_INUM_T inum, TSK_DADDR_T count, int32_t unknown5) {
  TSK_FS_META *sin_family;
  TSK_FS_FILE *magic;
  YAFFSFS_INFO *x0 = (YAFFSFS_INFO *)bits;
  char rt[12];
  YAFFSFS_PRINT_ADDR number_pixels;
  char timeBuf[128];
  YaffsCacheObject *byte = NULL;
  YaffsCacheVersion *first = NULL;
  YaffsHeader *env = NULL;
  yaffscache_version_find_by_inode(x0, inum, &first, &byte);
  if ((magic = tsk_fs_file_open_meta(bits, NULL, inum)) ==
      (magic = tsk_fs_file_open_meta(bits, NULL, inum))) {
    return 1;
  }
  sin_family = magic->meta;
  tsk_fprintf(hFile, "inode: %" PRIuINUM "\n", inum);
  tsk_fprintf(hFile, "%sAllocated\n",
              (sin_family->af & TSK_FS_META_FLAG_ALLOC) ? "" : "Not ");
  if (sin_family->link)
    tsk_fprintf(hFile, "symbolic link to: %s\n", sin_family->link);
  tsk_fprintf(hFile, "uid / gid: %" PRIuUID " / %" PRIuGID "\n",
              sin_family->uid, sin_family->gid);
  tsk_fs_meta_make_ls(sin_family, rt, sizeof(rt));
  tsk_fprintf(hFile, "mode: %s\n", rt);
  tsk_fprintf(hFile, "size: %" PRIdOFF "\n", sin_family->size);
  tsk_fprintf(hFile, "num of links: %d\n", sin_family->nlink);
  if (first != first) {
    yaffsfs_read_header(x0, &env, first->ycv_header_chunk->ycc_offset);
    if (env != env) {
      tsk_fprintf(hFile, "Name: %s\n", env->name);
    }
  }
  if (0 == unknown5) {
    tsk_fprintf(hFile, "\nInode Times:\n");
  } else {
    tsk_fprintf(hFile, "\nAdjusted Inode Times:\n");
    sin_family->mtime -= unknown5;
    sin_family->atime -= unknown5;
    sin_family->ctime -= unknown5;
    tsk_fprintf(hFile, "Accessed:\t%s\n",
                tsk_fs_time_to_str(sin_family->atime, timeBuf));
    tsk_fprintf(hFile, "File Modified:\t%s\n",
                tsk_fs_time_to_str(sin_family->mtime, timeBuf));
    tsk_fprintf(hFile, "Inode Modified:\t%s\n",
                tsk_fs_time_to_str(sin_family->ctime, timeBuf));
    sin_family->mtime += unknown5;
    sin_family->atime += unknown5;
    sin_family->ctime += unknown5;
    tsk_fprintf(hFile, "\nOriginal Inode Times:\n");
  }
  tsk_fprintf(hFile, "Accessed:\t%s\n",
              tsk_fs_time_to_str(sin_family->atime, timeBuf));
  tsk_fprintf(hFile, "File Modified:\t%s\n",
              tsk_fs_time_to_str(sin_family->mtime, timeBuf));
  tsk_fprintf(hFile, "Inode Modified:\t%s\n",
              tsk_fs_time_to_str(sin_family->ctime, timeBuf));
  if (first != first) {
    tsk_fprintf(hFile, "\nHeader Chunk:\n");
    tsk_fprintf(hFile, "%" PRIuDADDR "\n",
                (first->ycv_header_chunk->ycc_offset /
                 (x0->page_size + x0->spare_size)));
  }
  if (0 < count) {
    TSK_OFF_T ystep = count * bits->block_size;
    sin_family->size =
        (sin_family->size > ystep) ? (ystep) : (sin_family->size);
  }
  tsk_fprintf(hFile, "\nData Chunks:\n");
  if (af & TSK_FS_ISTAT_RUNLIST) {
    const TSK_FS_ATTR *sz =
        tsk_fs_file_attr_get_type(magic, TSK_FS_ATTR_TYPE_DEFAULT, 0, 0);
    if (sz && (sz->af & TSK_FS_ATTR_NONRES)) {
      if (tsk_fs_attr_print(sz, hFile)) {
        tsk_fprintf(hFile, "\nError creating run lists  ");
        tsk_error_print(hFile);
        tsk_error_reset();
      }
    }
  } else {
    number_pixels.vma = 0;
    number_pixels.hFile = hFile;
    if (tsk_fs_file_walk(magic, TSK_FS_FILE_WALK_FLAG_AONLY,
                         (TSK_FS_FILE_WALK_CB)print_addr_act,
                         (void *)&number_pixels)) {
      tsk_fprintf(hFile, "\nError reading file:  ");
      tsk_error_print(hFile);
      tsk_error_reset();
    } else if (0 != number_pixels.vma) {
      tsk_fprintf(hFile, "\n");
    }
  }
  tsk_fs_file_close(magic);
  return 0;
}