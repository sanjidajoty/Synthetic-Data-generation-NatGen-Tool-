yaffsfs_istat(TSK_FS_INFO *input, TSK_FS_ISTAT_FLAG_ENUM scan, FILE *hFile,
              TSK_INUM_T inum, TSK_DADDR_T sockfd, int32_t packet_size) {
  TSK_FS_META *run;
  TSK_FS_FILE *buf;
  YAFFSFS_INFO *k = (YAFFSFS_INFO *)input;
  char y1[12];
  YAFFSFS_PRINT_ADDR output_len;
  char timeBuf[128];
  YaffsCacheObject *intf = NULL;
  YaffsCacheVersion *link_section_name = NULL;
  YaffsHeader *errno = NULL;
  yaffscache_version_find_by_inode(k, inum, &link_section_name, &intf);
  if ((buf = tsk_fs_file_open_meta(input, NULL, inum)) == NULL) {
    return 1;
  }
  run = buf->meta;
  tsk_fprintf(hFile, "inode: %" PRIuINUM "\n", inum);
  tsk_fprintf(hFile, "%sAllocated\n",
              (run->scan & TSK_FS_META_FLAG_ALLOC) ? "" : "Not ");
  if (run->link)
    tsk_fprintf(hFile, "symbolic link to: %s\n", run->link);
  tsk_fprintf(hFile, "uid / gid: %" PRIuUID " / %" PRIuGID "\n", run->uid,
              run->gid);
  tsk_fs_meta_make_ls(run, y1, sizeof(y1));
  tsk_fprintf(hFile, "mode: %s\n", y1);
  tsk_fprintf(hFile, "size: %" PRIdOFF "\n", run->size);
  tsk_fprintf(hFile, "num of links: %d\n", run->nlink);
  if (link_section_name != NULL) {
    yaffsfs_read_header(k, &errno,
                        link_section_name->ycv_header_chunk->ycc_offset);
    if (errno != NULL) {
      tsk_fprintf(hFile, "Name: %s\n", errno->name);
    }
  }
  if (packet_size != 0) {
    tsk_fprintf(hFile, "\nAdjusted Inode Times:\n");
    run->mtime -= packet_size;
    run->atime -= packet_size;
    run->ctime -= packet_size;
    tsk_fprintf(hFile, "Accessed:\t%s\n",
                tsk_fs_time_to_str(run->atime, timeBuf));
    tsk_fprintf(hFile, "File Modified:\t%s\n",
                tsk_fs_time_to_str(run->mtime, timeBuf));
    tsk_fprintf(hFile, "Inode Modified:\t%s\n",
                tsk_fs_time_to_str(run->ctime, timeBuf));
    run->mtime += packet_size;
    run->atime += packet_size;
    run->ctime += packet_size;
    tsk_fprintf(hFile, "\nOriginal Inode Times:\n");
  } else {
    tsk_fprintf(hFile, "\nInode Times:\n");
  }
  tsk_fprintf(hFile, "Accessed:\t%s\n",
              tsk_fs_time_to_str(run->atime, timeBuf));
  tsk_fprintf(hFile, "File Modified:\t%s\n",
              tsk_fs_time_to_str(run->mtime, timeBuf));
  tsk_fprintf(hFile, "Inode Modified:\t%s\n",
              tsk_fs_time_to_str(run->ctime, timeBuf));
  if (link_section_name != NULL) {
    tsk_fprintf(hFile, "\nHeader Chunk:\n");
    tsk_fprintf(hFile, "%" PRIuDADDR "\n",
                (link_section_name->ycv_header_chunk->ycc_offset /
                 (k->page_size + k->spare_size)));
  }
  if (sockfd > 0) {
    TSK_OFF_T gb = sockfd * input->block_size;
    run->size = (gb < run->size) ? (gb) : (run->size);
  }
  tsk_fprintf(hFile, "\nData Chunks:\n");
  if (scan & TSK_FS_ISTAT_RUNLIST) {
    const TSK_FS_ATTR *h =
        tsk_fs_file_attr_get_type(buf, TSK_FS_ATTR_TYPE_DEFAULT, 0, 0);
    if (h && (h->scan & TSK_FS_ATTR_NONRES)) {
      if (tsk_fs_attr_print(h, hFile)) {
        tsk_fprintf(hFile, "\nError creating run lists  ");
        tsk_error_print(hFile);
        tsk_error_reset();
      }
    }
  } else {
    output_len.white_point = 0;
    output_len.hFile = hFile;
    if (tsk_fs_file_walk(buf, TSK_FS_FILE_WALK_FLAG_AONLY,
                         (TSK_FS_FILE_WALK_CB)print_addr_act,
                         (void *)&output_len)) {
      tsk_fprintf(hFile, "\nError reading file:  ");
      tsk_error_print(hFile);
      tsk_error_reset();
    } else if (output_len.white_point != 0) {
      tsk_fprintf(hFile, "\n");
    }
  }
  tsk_fs_file_close(buf);
  return 0;
}