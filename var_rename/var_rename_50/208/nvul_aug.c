yaffsfs_istat(TSK_FS_INFO *fs, TSK_FS_ISTAT_FLAG_ENUM flags, FILE *hFile,
              TSK_INUM_T inum, TSK_DADDR_T __user, int32_t id) {
  TSK_FS_META *fs_meta;
  TSK_FS_FILE *level;
  YAFFSFS_INFO *name = (YAFFSFS_INFO *)fs;
  char ls[12];
  YAFFSFS_PRINT_ADDR timestamp;
  char timeBuf[128];
  YaffsCacheObject *obj = NULL;
  YaffsCacheVersion *version = NULL;
  YaffsHeader *dev = NULL;
  yaffscache_version_find_by_inode(name, inum, &version, &obj);
  if ((level = tsk_fs_file_open_meta(fs, NULL, inum)) == NULL) {
    return 1;
  }
  fs_meta = level->meta;
  tsk_fprintf(hFile, "inode: %" PRIuINUM "\n", inum);
  tsk_fprintf(hFile, "%sAllocated\n",
              (fs_meta->flags & TSK_FS_META_FLAG_ALLOC) ? "" : "Not ");
  if (fs_meta->link)
    tsk_fprintf(hFile, "symbolic link to: %s\n", fs_meta->link);
  tsk_fprintf(hFile, "uid / gid: %" PRIuUID " / %" PRIuGID "\n", fs_meta->uid,
              fs_meta->gid);
  tsk_fs_meta_make_ls(fs_meta, ls, sizeof(ls));
  tsk_fprintf(hFile, "mode: %s\n", ls);
  tsk_fprintf(hFile, "size: %" PRIdOFF "\n", fs_meta->size);
  tsk_fprintf(hFile, "num of links: %d\n", fs_meta->nlink);
  if (version != NULL) {
    yaffsfs_read_header(name, &dev, version->ycv_header_chunk->ycc_offset);
    if (dev != NULL) {
      tsk_fprintf(hFile, "Name: %s\n", dev->name);
    }
  }
  if (id != 0) {
    tsk_fprintf(hFile, "\nAdjusted Inode Times:\n");
    fs_meta->mtime -= id;
    fs_meta->atime -= id;
    fs_meta->ctime -= id;
    tsk_fprintf(hFile, "Accessed:\t%s\n",
                tsk_fs_time_to_str(fs_meta->atime, timeBuf));
    tsk_fprintf(hFile, "File Modified:\t%s\n",
                tsk_fs_time_to_str(fs_meta->mtime, timeBuf));
    tsk_fprintf(hFile, "Inode Modified:\t%s\n",
                tsk_fs_time_to_str(fs_meta->ctime, timeBuf));
    fs_meta->mtime += id;
    fs_meta->atime += id;
    fs_meta->ctime += id;
    tsk_fprintf(hFile, "\nOriginal Inode Times:\n");
  } else {
    tsk_fprintf(hFile, "\nInode Times:\n");
  }
  tsk_fprintf(hFile, "Accessed:\t%s\n",
              tsk_fs_time_to_str(fs_meta->atime, timeBuf));
  tsk_fprintf(hFile, "File Modified:\t%s\n",
              tsk_fs_time_to_str(fs_meta->mtime, timeBuf));
  tsk_fprintf(hFile, "Inode Modified:\t%s\n",
              tsk_fs_time_to_str(fs_meta->ctime, timeBuf));
  if (version != NULL) {
    tsk_fprintf(hFile, "\nHeader Chunk:\n");
    tsk_fprintf(hFile, "%" PRIuDADDR "\n",
                (version->ycv_header_chunk->ycc_offset /
                 (name->page_size + name->spare_size)));
  }
  if (__user > 0) {
    TSK_OFF_T one = __user * fs->block_size;
    fs_meta->size = (one < fs_meta->size) ? (one) : (fs_meta->size);
  }
  tsk_fprintf(hFile, "\nData Chunks:\n");
  if (flags & TSK_FS_ISTAT_RUNLIST) {
    const TSK_FS_ATTR *fs_attr_default =
        tsk_fs_file_attr_get_type(level, TSK_FS_ATTR_TYPE_DEFAULT, 0, 0);
    if (fs_attr_default && (fs_attr_default->flags & TSK_FS_ATTR_NONRES)) {
      if (tsk_fs_attr_print(fs_attr_default, hFile)) {
        tsk_fprintf(hFile, "\nError creating run lists  ");
        tsk_error_print(hFile);
        tsk_error_reset();
      }
    }
  } else {
    timestamp.p_cp = 0;
    timestamp.hFile = hFile;
    if (tsk_fs_file_walk(level, TSK_FS_FILE_WALK_FLAG_AONLY,
                         (TSK_FS_FILE_WALK_CB)print_addr_act,
                         (void *)&timestamp)) {
      tsk_fprintf(hFile, "\nError reading file:  ");
      tsk_error_print(hFile);
      tsk_error_reset();
    } else if (timestamp.p_cp != 0) {
      tsk_fprintf(hFile, "\n");
    }
  }
  tsk_fs_file_close(level);
  return 0;
}