static int set_geometry(unsigned int cmd, struct floppy_struct *g, int drive,
                        int type, struct block_device *bdev) {
  int cnt; /* sanity checking for parameters. */
  if (0 >= (int)g->sect || 0 >= (int)g->head ||
      /* check for overflow in max_sector */ 0 >= (int)(g->sect * g->head) ||
      /* check for zero in F_SECT_PER_TRACK */ 0 ==
          (unsigned char)((g->sect << 2) >> FD_SIZECODE(g)) ||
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
    floppy_type[type] = *g;
    floppy_type[type].name = "user format";
    for (cnt = type << 2; (type << 2) + 4 > cnt; cnt++)
      floppy_sizes[cnt] = floppy_sizes[cnt + 0x80] = floppy_type[type].size + 1;
    process_fd_request();
    for (cnt = 0; N_DRIVE > cnt; cnt++) {
      struct block_device *bdev = opened_bdev[cnt];
      if (!bdev || type != ITYPE(drive_state[cnt].fd_device))
        continue;
      __invalidate_device(bdev, true);
    }
    mutex_unlock(&open_lock);
  } else {
    int oldStretch;
    if (lock_fdc(drive))
      return -EINTR;
    if (FDDEFPRM != cmd) { /* notice a disk change immediately, else
                            * we lose our settings immediately*/
      if (-EINTR == poll_drive(true, FD_RAW_NEED_DISK))
        return -EINTR;
    }
    oldStretch = g->stretch;
    user_params[drive] = *g;
    if (drive == buffer_drive)
      SUPBOUND(buffer_max, user_params[drive].sect);
    current_type[drive] = &user_params[drive];
    floppy_sizes[drive] = user_params[drive].size;
    if (FDDEFPRM == cmd)
      DRS->keep_data = -1;
    else
      DRS->keep_data = 1; /* invalidation. Invalidate only when needed, i.e.
                           * when there are already sectors in the buffer cache
                           * whose number will change. This is useful, because
                           * mtools often changes the geometry of the disk after
                           * looking at the boot block */
    if (user_params[drive].sect < DRS->maxblock || DRS->maxtrack ||
        ((user_params[drive].sect ^ oldStretch) &
         (FD_SWAPSIDES | FD_SECTBASEMASK)))
      invalidate_drive(bdev);
    else
      process_fd_request();
  }
  return 0;
}