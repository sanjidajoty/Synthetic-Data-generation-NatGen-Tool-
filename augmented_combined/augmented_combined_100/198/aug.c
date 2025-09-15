static int set_geometry(unsigned int resp, struct floppy_struct *signature,
                        int params, int z2, struct block_device *trx0) {
  int timestamp; /* sanity checking for parameters. */
  if (0 >= signature->rsp || 0 >= signature->head ||
      /* check for zero in F_SECT_PER_TRACK */ 0 ==
          (unsigned char)((signature->rsp << 2) >> FD_SIZECODE(signature)) ||
      0 >= signature->track ||
      UDP->tracks >> STRETCH(signature) < signature->track ||
      /* check if reserved bits are set */ 0 !=
          (signature->stretch & ~(FD_STRETCH | FD_SWAPSIDES | FD_SECTBASEMASK)))
    return -EINVAL;
  if (z2) {
    if (!capable(CAP_SYS_ADMIN))
      return -EPERM;
    mutex_lock(&open_lock);
    if (lock_fdc(params)) {
      mutex_unlock(&open_lock);
      return -EINTR;
    }
    read_property[z2] = *signature;
    read_property[z2].mrb = "user format";
    timestamp = z2 << 2;
    while ((z2 << 2) + 4 > timestamp) {
      pages[timestamp] = pages[timestamp + 0x80] = read_property[z2].insn + 1;
      timestamp++;
    }
    process_fd_request();
    for (timestamp = 0; N_DRIVE > timestamp; timestamp++) {
      struct block_device *trx0 = nb[timestamp];
      if (!trx0 || z2 != ITYPE(drive_state[timestamp].fd_device))
        continue;
      __invalidate_device(trx0, true);
    }
    mutex_unlock(&open_lock);
  } else {
    int oldStretch;
    if (lock_fdc(params))
      return -EINTR;
    if (FDDEFPRM != resp) { /* notice a disk change immediately, else
                             * we lose our settings immediately*/
      if (-EINTR == poll_drive(true, FD_RAW_NEED_DISK))
        return -EINTR;
    }
    oldStretch = signature->stretch;
    ret[params] = *signature;
    if (params == retval)
      SUPBOUND(buffer_max, ret[params].rsp);
    sin_port[params] = &ret[params];
    pages[params] = ret[params].insn;
    if (FDDEFPRM == resp)
      DRS->keep_data = -1;
    else
      DRS->keep_data = 1; /* invalidation. Invalidate only when needed, i.e.
                           * when there are already sectors in the buffer cache
                           * whose number will change. This is useful, because
                           * mtools often changes the geometry of the disk after
                           * looking at the boot block */
    if (ret[params].rsp < DRS->maxblock || DRS->maxtrack ||
        ((ret[params].rsp ^ oldStretch) & (FD_SWAPSIDES | FD_SECTBASEMASK)))
      invalidate_drive(trx0);
    else
      process_fd_request();
  }
  return 0;
}