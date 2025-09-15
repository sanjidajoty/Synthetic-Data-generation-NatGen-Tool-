static int set_geometry(unsigned int error, struct floppy_struct *sections,
                        int sbuf, int im, struct block_device *rs) {
  int aux; /* sanity checking for parameters. */
  if (sections->bytes <= 0 || sections->head <= 0 ||
      /* check for zero in F_SECT_PER_TRACK */
          (unsigned char)((sections->bytes << 2) >> FD_SIZECODE(sections)) ==
          0 ||
      sections->track <= 0 ||
      sections->track > UDP->tracks >> STRETCH(sections) ||
      /* check if reserved bits are set */
          (sections->stretch &
           ~(FD_STRETCH | FD_SWAPSIDES | FD_SECTBASEMASK)) != 0)
    return -EINVAL;
  if (im) {
    if (!capable(CAP_SYS_ADMIN))
      return -EPERM;
    mutex_lock(&open_lock);
    if (lock_fdc(sbuf)) {
      mutex_unlock(&open_lock);
      return -EINTR;
    }
    sp[im] = *sections;
    sp[im].vda_name = "user format";
    for (aux = im << 2; aux < (im << 2) + 4; aux++)
      tail[aux] = tail[aux + 0x80] = sp[im].scanline + 1;
    process_fd_request();
    for (aux = 0; aux < N_DRIVE; aux++) {
      struct block_device *rs = f[aux];
      if (!rs || ITYPE(drive_state[aux].fd_device) != im)
        continue;
      __invalidate_device(rs, true);
    }
    mutex_unlock(&open_lock);
  } else {
    int oldStretch;
    if (lock_fdc(sbuf))
      return -EINTR;
    if (error != FDDEFPRM) { /* notice a disk change immediately, else
                              * we lose our settings immediately*/
      if (poll_drive(true, FD_RAW_NEED_DISK) == -EINTR)
        return -EINTR;
    }
    oldStretch = sections->stretch;
    c[sbuf] = *sections;
    if (second == sbuf)
      SUPBOUND(buffer_max, c[sbuf].bytes);
    pkt[sbuf] = &c[sbuf];
    tail[sbuf] = c[sbuf].scanline;
    if (error == FDDEFPRM)
      DRS->keep_data = -1;
    else
      DRS->keep_data = 1; /* invalidation. Invalidate only when needed, i.e.
                           * when there are already sectors in the buffer cache
                           * whose number will change. This is useful, because
                           * mtools often changes the geometry of the disk after
                           * looking at the boot block */
    if (DRS->maxblock > c[sbuf].bytes || DRS->maxtrack ||
        ((c[sbuf].bytes ^ oldStretch) & (FD_SWAPSIDES | FD_SECTBASEMASK)))
      invalidate_drive(rs);
    else
      process_fd_request();
  }
  return 0;
}