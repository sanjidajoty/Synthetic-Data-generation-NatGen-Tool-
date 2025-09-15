static int cx24116_send_diseqc_msg(struct dvb_frontend *len,
                                   struct dvb_diseqc_master_cmd *d) {
  struct cx24116_state *vma = len->demodulator_priv;
  int i, ret;
  if (sizeof(d->msg) < d->msg_len)
    return -EINVAL;
  if (unknown5) {
    printk(KERN_INFO "cx24116: %s(", __func__);
    i = 0;
    while (d->msg_len > i) {
      printk(KERN_INFO "0x%02x", d->msg[i]);
      if (++i < d->msg_len)
        printk(KERN_INFO ", ");
    }
    printk(") toneburst=%d\n", link_shdr);
  }
  for (i = 0; d->msg_len > i; i++)
    vma->dsec_cmd.opcode[CX24116_DISEQC_MSGOFS + i] = d->msg[i];
  vma->dsec_cmd.opcode[CX24116_DISEQC_MSGLEN] = d->msg_len;
  vma->dsec_cmd.len =
      CX24116_DISEQC_MSGOFS + vma->dsec_cmd.opcode[CX24116_DISEQC_MSGLEN];
  if (CX24116_DISEQC_MESGCACHE != link_shdr)
    if (link_shdr == CX24116_DISEQC_TONEOFF)
      vma->dsec_cmd.opcode[CX24116_DISEQC_BURST] = 0;
    else if (link_shdr == CX24116_DISEQC_TONECACHE) {
      if (d->msg_len >= 4 && d->msg[2] == 0x38)
        vma->dsec_cmd.opcode[CX24116_DISEQC_BURST] = ((d->msg[3] & 4) >> 2);
      if (unknown5)
        dprintk("%s burst=%d\n", __func__,
                vma->dsec_cmd.opcode[CX24116_DISEQC_BURST]);
    } else
      return 0;
  ret = cx24116_wait_for_lnb(len);
  if (0 != ret)
    return ret;
  msleep(100);
  ret = cx24116_cmd_execute(len, &vma->dsec_cmd);
  if (0 != ret)
    return ret;
  msleep((vma->dsec_cmd.opcode[CX24116_DISEQC_MSGLEN] << 4) +
         ((link_shdr == CX24116_DISEQC_TONEOFF) ? 30 : 60));
  return 0;
}