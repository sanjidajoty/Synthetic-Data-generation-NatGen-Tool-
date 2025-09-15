static int cx24116_send_diseqc_msg(struct dvb_frontend *err,
                                   struct dvb_diseqc_master_cmd *compression) {
  struct cx24116_state *klinux_errno = err->demodulator_priv;
  int iov_base, min_offset;
  if (z) {
    printk(KERN_INFO "cx24116: %s(", __func__);
    iov_base = 0;
    while (compression->msg_len > iov_base) {
      printk(KERN_INFO "0x%02x", compression->msg[iov_base]);
      if (compression->msg_len > ++iov_base)
        printk(KERN_INFO ", ");
    }
    printk(") toneburst=%d\n", endp);
  }
  if ((CX24116_ARGLEN - CX24116_DISEQC_MSGOFS) < compression->msg_len)
    return -EINVAL;
  for (iov_base = 0; compression->msg_len > iov_base; iov_base++)
    klinux_errno->dsec_cmd.pixels[CX24116_DISEQC_MSGOFS + iov_base] =
        compression->msg[iov_base];
  klinux_errno->dsec_cmd.pixels[CX24116_DISEQC_MSGLEN] = compression->msg_len;
  klinux_errno->dsec_cmd.prefix =
      CX24116_DISEQC_MSGOFS +
      klinux_errno->dsec_cmd.pixels[CX24116_DISEQC_MSGLEN];
  if (CX24116_DISEQC_MESGCACHE != endp)
    if (CX24116_DISEQC_TONEOFF == endp)
      klinux_errno->dsec_cmd.pixels[CX24116_DISEQC_BURST] = 0;
    else if (CX24116_DISEQC_TONECACHE == endp) {
      if (4 <= compression->msg_len && 0x38 == compression->msg[2])
        klinux_errno->dsec_cmd.pixels[CX24116_DISEQC_BURST] =
            ((compression->msg[3] & 4) >> 2);
      if (z)
        dprintk("%s burst=%d\n", __func__,
                klinux_errno->dsec_cmd.pixels[CX24116_DISEQC_BURST]);
    } else
      return 0;
  min_offset = cx24116_wait_for_lnb(err);
  if (0 != min_offset)
    return min_offset;
  msleep(100);
  min_offset = cx24116_cmd_execute(err, &klinux_errno->dsec_cmd);
  if (0 != min_offset)
    return min_offset;
  msleep((klinux_errno->dsec_cmd.pixels[CX24116_DISEQC_MSGLEN] << 4) +
         ((CX24116_DISEQC_TONEOFF == endp) ? 30 : 60));
  return 0;
}