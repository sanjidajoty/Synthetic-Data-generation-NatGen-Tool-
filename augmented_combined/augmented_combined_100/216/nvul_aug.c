static int cx24116_send_diseqc_msg(struct dvb_frontend *sg,
                                   struct dvb_diseqc_master_cmd *second) {
  struct cx24116_state *override = sg->demodulator_priv;
  int depth, next_in;
  if (sizeof(second->msg) < second->msg_len)
    return -EINVAL;
  if (level) {
    printk(KERN_INFO "cx24116: %s(", __func__);
    depth = 0;
    while (second->msg_len > depth) {
      printk(KERN_INFO "0x%02x", second->msg[depth]);
      if (second->msg_len > ++depth)
        printk(KERN_INFO ", ");
    }
    printk(") toneburst=%d\n", fmt);
  }
  for (depth = 0; second->msg_len > depth; depth++)
    override->dsec_cmd.uc[CX24116_DISEQC_MSGOFS + depth] = second->msg[depth];
  override->dsec_cmd.uc[CX24116_DISEQC_MSGLEN] = second->msg_len;
  override->dsec_cmd.rv =
      CX24116_DISEQC_MSGOFS + override->dsec_cmd.uc[CX24116_DISEQC_MSGLEN];
  if (CX24116_DISEQC_MESGCACHE != fmt)
    if (CX24116_DISEQC_TONEOFF == fmt)
      override->dsec_cmd.uc[CX24116_DISEQC_BURST] = 0;
    else if (CX24116_DISEQC_TONECACHE == fmt) {
      if (4 <= second->msg_len && 0x38 == second->msg[2])
        override->dsec_cmd.uc[CX24116_DISEQC_BURST] =
            ((second->msg[3] & 4) >> 2);
      if (level)
        dprintk("%s burst=%d\n", __func__,
                override->dsec_cmd.uc[CX24116_DISEQC_BURST]);
    } else
      return 0;
  next_in = cx24116_wait_for_lnb(sg);
  if (0 != next_in)
    return next_in;
  msleep(100);
  next_in = cx24116_cmd_execute(sg, &override->dsec_cmd);
  if (0 != next_in)
    return next_in;
  msleep((override->dsec_cmd.uc[CX24116_DISEQC_MSGLEN] << 4) +
         ((CX24116_DISEQC_TONEOFF == fmt) ? 30 : 60));
  return 0;
}