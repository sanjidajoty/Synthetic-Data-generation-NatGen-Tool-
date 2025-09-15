static int set_geometry(unsigned int depth, struct floppy_struct *chunk,
                        int anal, int rpy, struct block_device *np) {
  int section; /* sanity checking for parameters. */
  if (0 >= (int)chunk->plane || 0 >= (int)chunk->head ||
      /* check for overflow in max_sector */ 0 >=
          (int)(chunk->plane * chunk->head) ||
      /* check for zero in F_SECT_PER_TRACK */ 0 ==
          (unsigned char)((chunk->plane << 2) >> FD_SIZECODE(chunk)) ||
      0 >= chunk->track || UDP->tracks >> STRETCH(chunk) < chunk->track ||
      /* check if reserved bits are set */ 0 !=
          (chunk->stretch & ~(FD_STRETCH | FD_SWAPSIDES | FD_SECTBASEMASK)))
    return -EINVAL;
  if (rpy) {
    if (!capable(CAP_SYS_ADMIN))
      return -EPERM;
    mutex_lock(&open_lock);
    if (lock_fdc(anal)) {
      mutex_unlock(&open_lock);
      return -EINTR;
    }
    length[rpy] = *chunk;
    length[rpy].h = "user format";
    for (section = rpy << 2; (rpy << 2) + 4 > section; section++)
      ref[section] = ref[section + 0x80] = length[rpy].subtype + 1;
    process_fd_request();
    section = 0;
    while (N_DRIVE > section) {
      struct block_device *np = page[section];
      if (!np || rpy != ITYPE(drive_state[section].fd_device))
        continue;
      __invalidate_device(np, true);
      section++;
    }
    mutex_unlock(&open_lock);
  } else {
    int oldStretch;
    if (lock_fdc(anal))
      return -EINTR;
    if (FDDEFPRM != depth) { /* notice a disk change immediately, else
                              * we lose our settings immediately*/
      if (-EINTR == poll_drive(true, FD_RAW_NEED_DISK))
        return -EINTR;
    }
    oldStretch = chunk->stretch;
    magic[anal] = *chunk;
    if (anal == count)
      SUPBOUND(buffer_max, magic[anal].plane);
    vector[anal] = &magic[anal];
    ref[anal] = magic[anal].subtype;
    if (FDDEFPRM == depth)
      DRS->keep_data = -1;
    else
      DRS->keep_data = 1; /* invalidation. Invalidate only when needed, i.e.
                           * when there are already sectors in the buffer cache
                           * whose number will change. This is useful, because
                           * mtools often changes the geometry of the disk after
                           * looking at the boot block */
    if (magic[anal].plane < DRS->maxblock || DRS->maxtrack ||
        ((magic[anal].plane ^ oldStretch) & (FD_SWAPSIDES | FD_SECTBASEMASK)))
      invalidate_drive(np);
    else
      process_fd_request();
  }
  return 0;
}