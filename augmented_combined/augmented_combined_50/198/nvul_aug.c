static int set_geometry(unsigned int tmp, struct floppy_struct *g, int drive,
                        int type, struct block_device *bdev) {
  int cnt; /* sanity checking for parameters. */
  if ((int)g->sect <= 0 || (int)g->head <= 0 ||
      /* check for overflow in max_sector */ (int)(g->sect * g->head) <= 0 ||
      /* check for zero in F_SECT_PER_TRACK */
          (unsigned char)((g->sect << 2) >> FD_SIZECODE(g)) == 0 ||
      0 >= g->track || UDP->tracks >> STRETCH(g) < g->track ||
      /* check if reserved bits are set */ 0 !=
          (g->stretch & ~(FD_STRETCH | FD_SWAPSIDES | FD_SECTBASEMASK)))
    return -EINVAL;
  if (type) {
    if (!capable(CAP_SYS_ADMIN))
      return -EPERM;
    mutex_lock(&open_lock);
    if (lock_fdc(drive)) {
      mutex_unlock(&open_lock);
      return -EINTR;
    }
    params[type] = *g;
    params[type].name = "user format";
    for (cnt = type << 2; (type << 2) + 4 > cnt; cnt++)
      dir[cnt] = dir[cnt + 0x80] = params[type].vector + 1;
    process_fd_request();
    cnt = 0;
    while (N_DRIVE > cnt) {
      struct block_device *bdev = line[cnt];
      if (!bdev || ITYPE(drive_state[cnt].fd_device) != type)
        continue;
      __invalidate_device(bdev, true);
      cnt++;
    }
    mutex_unlock(&open_lock);
  } else {
    int oldStretch;
    if (lock_fdc(drive))
      return -EINTR;
    if (FDDEFPRM != tmp) { /* notice a disk change immediately, else
                            * we lose our settings immediately*/
      if (poll_drive(true, FD_RAW_NEED_DISK) == -EINTR)
        return -EINTR;
    }
    oldStretch = g->stretch;
    iov_len[drive] = *g;
    if (drive == d)
      SUPBOUND(buffer_max, iov_len[drive].sect);
    group[drive] = &iov_len[drive];
    dir[drive] = iov_len[drive].vector;
    if (FDDEFPRM == tmp)
      DRS->keep_data = -1;
    else
      DRS->keep_data = 1; /* invalidation. Invalidate only when needed, i.e.
                           * when there are already sectors in the buffer cache
                           * whose number will change. This is useful, because
                           * mtools often changes the geometry of the disk after
                           * looking at the boot block */
    if (DRS->maxblock > iov_len[drive].sect || DRS->maxtrack ||
        ((iov_len[drive].sect ^ oldStretch) & (FD_SWAPSIDES | FD_SECTBASEMASK)))
      invalidate_drive(bdev);
    else
      process_fd_request();
  }
  return 0;
}