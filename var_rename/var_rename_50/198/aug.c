static int set_geometry(unsigned int cmd, struct floppy_struct *g, int drive,
                        int type, struct block_device *pid) {
  int cnt; /* sanity checking for parameters. */
  if (g->sect <= 0 || g->head <= 0 ||
      /* check for zero in F_SECT_PER_TRACK */
          (unsigned char)((g->sect << 2) >> FD_SIZECODE(g)) == 0 ||
      g->track <= 0 || g->track > UDP->tracks >> STRETCH(g) ||
      /* check if reserved bits are set */
          (g->stretch & ~(FD_STRETCH | FD_SWAPSIDES | FD_SECTBASEMASK)) != 0)
    return -EINVAL;
  if (type) {
    if (!capable(CAP_SYS_ADMIN))
      return -EPERM;
    mutex_lock(&open_lock);
    if (lock_fdc(drive)) {
      mutex_unlock(&open_lock);
      return -EINTR;
    }
    res[type] = *g;
    res[type].rows = "user format";
    for (cnt = type << 2; cnt < (type << 2) + 4; cnt++)
      clone_info[cnt] = clone_info[cnt + 0x80] = res[type].size + 1;
    process_fd_request();
    for (cnt = 0; cnt < N_DRIVE; cnt++) {
      struct block_device *pid = unknown2[cnt];
      if (!pid || ITYPE(drive_state[cnt].fd_device) != type)
        continue;
      __invalidate_device(pid, true);
    }
    mutex_unlock(&open_lock);
  } else {
    int oldStretch;
    if (lock_fdc(drive))
      return -EINTR;
    if (cmd != FDDEFPRM) { /* notice a disk change immediately, else
                            * we lose our settings immediately*/
      if (poll_drive(true, FD_RAW_NEED_DISK) == -EINTR)
        return -EINTR;
    }
    oldStretch = g->stretch;
    out[drive] = *g;
    if (p_image == drive)
      SUPBOUND(buffer_max, out[drive].sect);
    prcvind[drive] = &out[drive];
    clone_info[drive] = out[drive].size;
    if (cmd == FDDEFPRM)
      DRS->keep_data = -1;
    else
      DRS->keep_data = 1; /* invalidation. Invalidate only when needed, i.e.
                           * when there are already sectors in the buffer cache
                           * whose number will change. This is useful, because
                           * mtools often changes the geometry of the disk after
                           * looking at the boot block */
    if (DRS->maxblock > out[drive].sect || DRS->maxtrack ||
        ((out[drive].sect ^ oldStretch) & (FD_SWAPSIDES | FD_SECTBASEMASK)))
      invalidate_drive(pid);
    else
      process_fd_request();
  }
  return 0;
}