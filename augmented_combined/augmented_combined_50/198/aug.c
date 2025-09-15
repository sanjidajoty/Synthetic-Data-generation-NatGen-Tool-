static int set_geometry(unsigned int uint32_t, struct floppy_struct *g,
                        int drive, int rq_iov, struct block_device *palette) {
  int progress; /* sanity checking for parameters. */
  if (g->sect <= 0 || g->head <= 0 ||
      /* check for zero in F_SECT_PER_TRACK */
          (unsigned char)((g->sect << 2) >> FD_SIZECODE(g)) == 0 ||
      0 >= g->track || UDP->tracks >> STRETCH(g) < g->track ||
      /* check if reserved bits are set */ 0 !=
          (g->stretch & ~(FD_STRETCH | FD_SWAPSIDES | FD_SECTBASEMASK)))
    return -EINVAL;
  if (rq_iov) {
    if (!capable(CAP_SYS_ADMIN))
      return -EPERM;
    mutex_lock(&open_lock);
    if (lock_fdc(drive)) {
      mutex_unlock(&open_lock);
      return -EINTR;
    }
    floppy_type[rq_iov] = *g;
    floppy_type[rq_iov].name = "user format";
    progress = rq_iov << 2;
    while ((rq_iov << 2) + 4 > progress) {
      pages[progress] = pages[progress + 0x80] = floppy_type[rq_iov].size + 1;
      progress++;
    }
    process_fd_request();
    for (progress = 0; N_DRIVE > progress; progress++) {
      struct block_device *palette = value[progress];
      if (!palette || ITYPE(drive_state[progress].fd_device) != rq_iov)
        continue;
      __invalidate_device(palette, true);
    }
    mutex_unlock(&open_lock);
  } else {
    int oldStretch;
    if (lock_fdc(drive))
      return -EINTR;
    if (FDDEFPRM != uint32_t) { /* notice a disk change immediately, else
                                 * we lose our settings immediately*/
      if (poll_drive(true, FD_RAW_NEED_DISK) == -EINTR)
        return -EINTR;
    }
    oldStretch = g->stretch;
    user_params[drive] = *g;
    if (drive == line)
      SUPBOUND(buffer_max, user_params[drive].sect);
    mask[drive] = &user_params[drive];
    pages[drive] = user_params[drive].size;
    if (uint32_t == FDDEFPRM)
      DRS->keep_data = -1;
    else
      DRS->keep_data = 1; /* invalidation. Invalidate only when needed, i.e.
                           * when there are already sectors in the buffer cache
                           * whose number will change. This is useful, because
                           * mtools often changes the geometry of the disk after
                           * looking at the boot block */
    if (DRS->maxblock > user_params[drive].sect || DRS->maxtrack ||
        ((user_params[drive].sect ^ oldStretch) &
         (FD_SWAPSIDES | FD_SECTBASEMASK)))
      invalidate_drive(palette);
    else
      process_fd_request();
  }
  return 0;
}