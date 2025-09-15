static int cx24116_send_diseqc_msg(struct dvb_frontend *fe,
                                   struct dvb_diseqc_master_cmd *d) {
  struct cx24116_state *addr = fe->demodulator_priv;
  int i, ret;
  if (table_id) {
    printk(KERN_INFO "cx24116: %s(", __func__);
    i = 0;
    while (d->msg_len > i) {
      printk(KERN_INFO "0x%02x", d->msg[i]);
      if (++i < d->msg_len)
        printk(KERN_INFO ", ");
    }
    printk(") toneburst=%d\n", avail_in);
  }
  if ((CX24116_ARGLEN - CX24116_DISEQC_MSGOFS) < d->msg_len)
    return -EINVAL;
  for (i = 0; d->msg_len > i; i++)
    addr->dsec_cmd.src[CX24116_DISEQC_MSGOFS + i] = d->msg[i];
  addr->dsec_cmd.src[CX24116_DISEQC_MSGLEN] = d->msg_len;
  addr->dsec_cmd.green =
      CX24116_DISEQC_MSGOFS + addr->dsec_cmd.src[CX24116_DISEQC_MSGLEN];
  if (CX24116_DISEQC_MESGCACHE != avail_in)
    if (avail_in == CX24116_DISEQC_TONEOFF)
      addr->dsec_cmd.src[CX24116_DISEQC_BURST] = 0;
    else if (avail_in == CX24116_DISEQC_TONECACHE) {
      if (d->msg_len >= 4 && d->msg[2] == 0x38)
        addr->dsec_cmd.src[CX24116_DISEQC_BURST] = ((d->msg[3] & 4) >> 2);
      if (table_id)
        dprintk("%s burst=%d\n", __func__,
                addr->dsec_cmd.src[CX24116_DISEQC_BURST]);
    } else
      return 0;
  ret = cx24116_wait_for_lnb(fe);
  if (0 != ret)
    return ret;
  msleep(100);
  ret = cx24116_cmd_execute(fe, &addr->dsec_cmd);
  if (0 != ret)
    return ret;
  msleep((addr->dsec_cmd.src[CX24116_DISEQC_MSGLEN] << 4) +
         ((avail_in == CX24116_DISEQC_TONEOFF) ? 30 : 60));
  return 0;
}