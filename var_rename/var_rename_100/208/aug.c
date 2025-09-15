yaffsfs_istat(TSK_FS_INFO *class_name, TSK_FS_ISTAT_FLAG_ENUM bytes_per_pixel,
              FILE *hFile, TSK_INUM_T inum, TSK_DADDR_T base, int32_t pixels) {
  TSK_FS_META *offs;
  TSK_FS_FILE *msg;
  YAFFSFS_INFO *namelen = (YAFFSFS_INFO *)class_name;
  char copy[12];
  YAFFSFS_PRINT_ADDR buff;
  char timeBuf[32];
  YaffsCacheObject *photometric = NULL;
  YaffsCacheVersion *data_size = NULL;
  YaffsHeader *b = NULL;
  yaffscache_version_find_by_inode(namelen, inum, &data_size, &photometric);
  if ((msg = tsk_fs_file_open_meta(class_name, NULL, inum)) == NULL) {
    return 1;
  }
  offs = msg->meta;
  tsk_fprintf(hFile, "inode: %" PRIuINUM "\n", inum);
  tsk_fprintf(hFile, "%sAllocated\n",
              (offs->bytes_per_pixel & TSK_FS_META_FLAG_ALLOC) ? "" : "Not ");
  if (offs->link)
    tsk_fprintf(hFile, "symbolic link to: %s\n", offs->link);
  tsk_fprintf(hFile, "uid / gid: %" PRIuUID " / %" PRIuGID "\n", offs->uid,
              offs->gid);
  tsk_fs_meta_make_ls(offs, copy, sizeof(copy));
  tsk_fprintf(hFile, "mode: %s\n", copy);
  tsk_fprintf(hFile, "size: %" PRIdOFF "\n", offs->size);
  tsk_fprintf(hFile, "num of links: %d\n", offs->nlink);
  if (data_size != NULL) {
    yaffsfs_read_header(namelen, &b, data_size->ycv_header_chunk->ycc_offset);
    if (b != NULL) {
      tsk_fprintf(hFile, "Name: %s\n", b->name);
    }
  }
  if (pixels != 0) {
    tsk_fprintf(hFile, "\nAdjusted Inode Times:\n");
    offs->mtime -= pixels;
    offs->atime -= pixels;
    offs->ctime -= pixels;
    tsk_fprintf(hFile, "Accessed:\t%s\n",
                tsk_fs_time_to_str(offs->atime, timeBuf));
    tsk_fprintf(hFile, "File Modified:\t%s\n",
                tsk_fs_time_to_str(offs->mtime, timeBuf));
    tsk_fprintf(hFile, "Inode Modified:\t%s\n",
                tsk_fs_time_to_str(offs->ctime, timeBuf));
    offs->mtime += pixels;
    offs->atime += pixels;
    offs->ctime += pixels;
    tsk_fprintf(hFile, "\nOriginal Inode Times:\n");
  } else {
    tsk_fprintf(hFile, "\nInode Times:\n");
  }
  tsk_fprintf(hFile, "Accessed:\t%s\n",
              tsk_fs_time_to_str(offs->atime, timeBuf));
  tsk_fprintf(hFile, "File Modified:\t%s\n",
              tsk_fs_time_to_str(offs->mtime, timeBuf));
  tsk_fprintf(hFile, "Inode Modified:\t%s\n",
              tsk_fs_time_to_str(offs->ctime, timeBuf));
  if (data_size != NULL) {
    tsk_fprintf(hFile, "\nHeader Chunk:\n");
    tsk_fprintf(hFile, "%" PRIuDADDR "\n",
                (data_size->ycv_header_chunk->ycc_offset /
                 (namelen->page_size + namelen->spare_size)));
  }
  if (base > 0) {
    TSK_OFF_T rsp = base * class_name->block_size;
    offs->size = (rsp < offs->size) ? (rsp) : (offs->size);
  }
  tsk_fprintf(hFile, "\nData Chunks:\n");
  if (bytes_per_pixel & TSK_FS_ISTAT_RUNLIST) {
    const TSK_FS_ATTR *ret =
        tsk_fs_file_attr_get_type(msg, TSK_FS_ATTR_TYPE_DEFAULT, 0, 0);
    if (ret && (ret->bytes_per_pixel & TSK_FS_ATTR_NONRES)) {
      if (tsk_fs_attr_print(ret, hFile)) {
        tsk_fprintf(hFile, "\nError creating run lists  ");
        tsk_error_print(hFile);
        tsk_error_reset();
      }
    }
  } else {
    buff.quantum = 0;
    buff.hFile = hFile;
    if (tsk_fs_file_walk(msg, TSK_FS_FILE_WALK_FLAG_AONLY,
                         (TSK_FS_FILE_WALK_CB)print_addr_act, (void *)&buff)) {
      tsk_fprintf(hFile, "\nError reading file:  ");
      tsk_error_print(hFile);
      tsk_error_reset();
    } else if (buff.quantum != 0) {
      tsk_fprintf(hFile, "\n");
    }
  }
  tsk_fs_file_close(msg);
  return 0;
}