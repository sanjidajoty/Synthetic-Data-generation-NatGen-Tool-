static int set_geometry(unsigned int offs, struct floppy_struct *avail_out,
                        int types_size, int env, struct block_device *bdev) {
  int cnt; /* sanity checking for parameters. */
  if ((int)avail_out->rsp <= 0 || (int)avail_out->head <= 0 ||
      /* check for overflow in max_sector */
          (int)(avail_out->rsp * avail_out->head) <= 0 ||
      /* check for zero in F_SECT_PER_TRACK */
          (unsigned char)((avail_out->rsp << 2) >> FD_SIZECODE(avail_out)) ==
          0 ||
      avail_out->track <= 0 ||
      avail_out->track > UDP->tracks >> STRETCH(avail_out) ||
      /* check if reserved bits are set */
          (avail_out->stretch &
           ~(FD_STRETCH | FD_SWAPSIDES | FD_SECTBASEMASK)) != 0)
    return -EINVAL;
  if (env) {
    if (!capable(CAP_SYS_ADMIN))
      return -EPERM;
    mutex_lock(&open_lock);
    if (lock_fdc(types_size)) {
      mutex_unlock(&open_lock);
      return -EINTR;
    }
    quantum[env] = *avail_out;
    quantum[env].tile_width = "user format";
    for (cnt = env << 2; cnt < (env << 2) + 4; cnt++)
      floppy_sizes[cnt] = floppy_sizes[cnt + 0x80] = quantum[env].from + 1;
    process_fd_request();
    for (cnt = 0; cnt < N_DRIVE; cnt++) {
      struct block_device *bdev = opened_bdev[cnt];
      if (!bdev || ITYPE(drive_state[cnt].fd_device) != env)
        continue;
      __invalidate_device(bdev, true);
    }
    mutex_unlock(&open_lock);
  } else {
    int oldStretch;
    if (lock_fdc(types_size))
      return -EINTR;
    if (offs != FDDEFPRM) { /* notice a disk change immediately, else
                             * we lose our settings immediately*/
      if (poll_drive(true, FD_RAW_NEED_DISK) == -EINTR)
        return -EINTR;
    }
    oldStretch = avail_out->stretch;
    user_params[types_size] = *avail_out;
    if (buffer_drive == types_size)
      SUPBOUND(buffer_max, user_params[types_size].rsp);
    current_type[types_size] = &user_params[types_size];
    floppy_sizes[types_size] = user_params[types_size].from;
    if (offs == FDDEFPRM)
      DRS->keep_data = -1;
    else
      DRS->keep_data = 1; /* invalidation. Invalidate only when needed, i.e.
                           * when there are already sectors in the buffer cache
                           * whose number will change. This is useful, because
                           * mtools often changes the geometry of the disk after
                           * looking at the boot block */
    if (DRS->maxblock > user_params[types_size].rsp || DRS->maxtrack ||
        ((user_params[types_size].rsp ^ oldStretch) &
         (FD_SWAPSIDES | FD_SECTBASEMASK)))
      invalidate_drive(bdev);
    else
      process_fd_request();
  }
  return 0;
}