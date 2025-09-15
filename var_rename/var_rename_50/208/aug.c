yaffsfs_istat(TSK_FS_INFO *protocol, TSK_FS_ISTAT_FLAG_ENUM read_property,
              FILE *hFile, TSK_INUM_T inum, TSK_DADDR_T magic,
              int32_t sec_skew) {
  TSK_FS_META *magick;
  TSK_FS_FILE *fs_file;
  YAFFSFS_INFO *yfs = (YAFFSFS_INFO *)protocol;
  char unknown3[12];
  YAFFSFS_PRINT_ADDR print;
  char timeBuf[32];
  YaffsCacheObject *pkt = NULL;
  YaffsCacheVersion *version = NULL;
  YaffsHeader *header = NULL;
  yaffscache_version_find_by_inode(yfs, inum, &version, &pkt);
  if ((fs_file = tsk_fs_file_open_meta(protocol, NULL, inum)) == NULL) {
    return 1;
  }
  magick = fs_file->meta;
  tsk_fprintf(hFile, "inode: %" PRIuINUM "\n", inum);
  tsk_fprintf(hFile, "%sAllocated\n",
              (magick->read_property & TSK_FS_META_FLAG_ALLOC) ? "" : "Not ");
  if (magick->link)
    tsk_fprintf(hFile, "symbolic link to: %s\n", magick->link);
  tsk_fprintf(hFile, "uid / gid: %" PRIuUID " / %" PRIuGID "\n", magick->uid,
              magick->gid);
  tsk_fs_meta_make_ls(magick, unknown3, sizeof(unknown3));
  tsk_fprintf(hFile, "mode: %s\n", unknown3);
  tsk_fprintf(hFile, "size: %" PRIdOFF "\n", magick->size);
  tsk_fprintf(hFile, "num of links: %d\n", magick->nlink);
  if (version != NULL) {
    yaffsfs_read_header(yfs, &header, version->ycv_header_chunk->ycc_offset);
    if (header != NULL) {
      tsk_fprintf(hFile, "Name: %s\n", header->name);
    }
  }
  if (sec_skew != 0) {
    tsk_fprintf(hFile, "\nAdjusted Inode Times:\n");
    magick->mtime -= sec_skew;
    magick->atime -= sec_skew;
    magick->ctime -= sec_skew;
    tsk_fprintf(hFile, "Accessed:\t%s\n",
                tsk_fs_time_to_str(magick->atime, timeBuf));
    tsk_fprintf(hFile, "File Modified:\t%s\n",
                tsk_fs_time_to_str(magick->mtime, timeBuf));
    tsk_fprintf(hFile, "Inode Modified:\t%s\n",
                tsk_fs_time_to_str(magick->ctime, timeBuf));
    magick->mtime += sec_skew;
    magick->atime += sec_skew;
    magick->ctime += sec_skew;
    tsk_fprintf(hFile, "\nOriginal Inode Times:\n");
  } else {
    tsk_fprintf(hFile, "\nInode Times:\n");
  }
  tsk_fprintf(hFile, "Accessed:\t%s\n",
              tsk_fs_time_to_str(magick->atime, timeBuf));
  tsk_fprintf(hFile, "File Modified:\t%s\n",
              tsk_fs_time_to_str(magick->mtime, timeBuf));
  tsk_fprintf(hFile, "Inode Modified:\t%s\n",
              tsk_fs_time_to_str(magick->ctime, timeBuf));
  if (version != NULL) {
    tsk_fprintf(hFile, "\nHeader Chunk:\n");
    tsk_fprintf(hFile, "%" PRIuDADDR "\n",
                (version->ycv_header_chunk->ycc_offset /
                 (yfs->page_size + yfs->spare_size)));
  }
  if (magic > 0) {
    TSK_OFF_T np = magic * protocol->block_size;
    magick->size = (np < magick->size) ? (np) : (magick->size);
  }
  tsk_fprintf(hFile, "\nData Chunks:\n");
  if (read_property & TSK_FS_ISTAT_RUNLIST) {
    const TSK_FS_ATTR *fs_attr_default =
        tsk_fs_file_attr_get_type(fs_file, TSK_FS_ATTR_TYPE_DEFAULT, 0, 0);
    if (fs_attr_default &&
        (fs_attr_default->read_property & TSK_FS_ATTR_NONRES)) {
      if (tsk_fs_attr_print(fs_attr_default, hFile)) {
        tsk_fprintf(hFile, "\nError creating run lists  ");
        tsk_error_print(hFile);
        tsk_error_reset();
      }
    }
  } else {
    print.sdb = 0;
    print.hFile = hFile;
    if (tsk_fs_file_walk(fs_file, TSK_FS_FILE_WALK_FLAG_AONLY,
                         (TSK_FS_FILE_WALK_CB)print_addr_act, (void *)&print)) {
      tsk_fprintf(hFile, "\nError reading file:  ");
      tsk_error_print(hFile);
      tsk_error_reset();
    } else if (print.sdb != 0) {
      tsk_fprintf(hFile, "\n");
    }
  }
  tsk_fs_file_close(fs_file);
  return 0;
}