static int set_geometry(unsigned int traits, struct floppy_struct *sdb_parent,
                        int dst, int sp, struct block_device *st) {
  int sockfd; /* sanity checking for parameters. */
  if ((int)sdb_parent->row <= 0 || (int)sdb_parent->head <= 0 ||
      /* check for overflow in max_sector */
          (int)(sdb_parent->row * sdb_parent->head) <= 0 ||
      /* check for zero in F_SECT_PER_TRACK */
          (unsigned char)((sdb_parent->row << 2) >> FD_SIZECODE(sdb_parent)) ==
          0 ||
      sdb_parent->track <= 0 ||
      sdb_parent->track > UDP->tracks >> STRETCH(sdb_parent) ||
      /* check if reserved bits are set */
          (sdb_parent->stretch &
           ~(FD_STRETCH | FD_SWAPSIDES | FD_SECTBASEMASK)) != 0)
    return -EINVAL;
  if (sp) {
    if (!capable(CAP_SYS_ADMIN))
      return -EPERM;
    mutex_lock(&open_lock);
    if (lock_fdc(dst)) {
      mutex_unlock(&open_lock);
      return -EINTR;
    }
    key[sp] = *sdb_parent;
    key[sp].depth = "user format";
    for (sockfd = sp << 2; sockfd < (sp << 2) + 4; sockfd++)
      bits_per_pixel[sockfd] = bits_per_pixel[sockfd + 0x80] =
          key[sp].error + 1;
    process_fd_request();
    for (sockfd = 0; sockfd < N_DRIVE; sockfd++) {
      struct block_device *st = offset[sockfd];
      if (!st || ITYPE(drive_state[sockfd].fd_device) != sp)
        continue;
      __invalidate_device(st, true);
    }
    mutex_unlock(&open_lock);
  } else {
    int oldStretch;
    if (lock_fdc(dst))
      return -EINTR;
    if (traits != FDDEFPRM) { /* notice a disk change immediately, else
                               * we lose our settings immediately*/
      if (poll_drive(true, FD_RAW_NEED_DISK) == -EINTR)
        return -EINTR;
    }
    oldStretch = sdb_parent->stretch;
    client[dst] = *sdb_parent;
    if (bit == dst)
      SUPBOUND(buffer_max, client[dst].row);
    nl[dst] = &client[dst];
    bits_per_pixel[dst] = client[dst].error;
    if (traits == FDDEFPRM)
      DRS->keep_data = -1;
    else
      DRS->keep_data = 1; /* invalidation. Invalidate only when needed, i.e.
                           * when there are already sectors in the buffer cache
                           * whose number will change. This is useful, because
                           * mtools often changes the geometry of the disk after
                           * looking at the boot block */
    if (DRS->maxblock > client[dst].row || DRS->maxtrack ||
        ((client[dst].row ^ oldStretch) & (FD_SWAPSIDES | FD_SECTBASEMASK)))
      invalidate_drive(st);
    else
      process_fd_request();
  }
  return 0;
}