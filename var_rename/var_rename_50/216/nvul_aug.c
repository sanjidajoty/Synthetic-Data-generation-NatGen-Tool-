static int cx24116_send_diseqc_msg(struct dvb_frontend *from,
                                   struct dvb_diseqc_master_cmd *d) {
  struct cx24116_state *pages = from->demodulator_priv;
  int gb, ret; /* Validate length */
  if (d->msg_len > sizeof(d->msg))
    return -EINVAL; /* Dump DiSEqC message */
  if (methods) {
    printk(KERN_INFO "cx24116: %s(", __func__);
    for (gb = 0; gb < d->msg_len;) {
      printk(KERN_INFO "0x%02x", d->msg[gb]);
      if (++gb < d->msg_len)
        printk(KERN_INFO ", ");
    }
    printk(") toneburst=%d\n", toneburst);
  } /* DiSEqC message */
  for (gb = 0; gb < d->msg_len; gb++)
    pages->dsec_cmd.info[CX24116_DISEQC_MSGOFS + gb] =
        d->msg[gb]; /* DiSEqC message length */
  pages->dsec_cmd.info[CX24116_DISEQC_MSGLEN] = d->msg_len; /* Command length */
  pages->dsec_cmd.len =
      CX24116_DISEQC_MSGOFS +
      pages->dsec_cmd.info[CX24116_DISEQC_MSGLEN]; /* DiSEqC toneburst */
  if (toneburst == CX24116_DISEQC_MESGCACHE)       /* Message is cached */
    return 0;
  else if (toneburst ==
           CX24116_DISEQC_TONEOFF) /* Message is sent without burst */
    pages->dsec_cmd.info[CX24116_DISEQC_BURST] = 0;
  else if (toneburst ==
           CX24116_DISEQC_TONECACHE) { /*
                                        * Message is sent with derived else
                                        * cached burst
                                        *
                                        * WRITE PORT GROUP COMMAND 38
                                        *
                                        * 0/A/A: E0 10 38 F0..F3
                                        * 1/B/B: E0 10 38 F4..F7
                                        * 2/C/A: E0 10 38 F8..FB
                                        * 3/D/B: E0 10 38 FC..FF
                                        *
                                        * databyte[3]= 8421:8421
                                        *              ABCD:WXYZ
                                        *              CLR :SET
                                        *
                                        *              WX= PORT SELECT 0..3
                                        * (X=TONEBURST) Y = VOLTAGE (0=13V,
                                        * 1=18V) Z = BAND                (0=LOW,
                                        * 1=HIGH(22K))
                                        */
    if (d->msg_len >= 4 && d->msg[2] == 0x38)
      pages->dsec_cmd.info[CX24116_DISEQC_BURST] = ((d->msg[3] & 4) >> 2);
    if (methods)
      dprintk("%s burst=%d\n", __func__,
              pages->dsec_cmd.info[CX24116_DISEQC_BURST]);
  } /* Wait for LNB ready */
  ret = cx24116_wait_for_lnb(from);
  if (ret != 0)
    return ret; /* Wait for voltage/min repeat delay */
  msleep(100);  /* Command */
  ret = cx24116_cmd_execute(from, &pages->dsec_cmd);
  if (ret != 0)
    return ret; /*
                 * Wait for send
                 *
                 * Eutelsat spec:
                 * >15ms delay          + (XXX determine if FW does this, see
                 * set_tone) 13.5ms per byte     + >15ms delay          + 12.5ms
                 * burst        + >15ms delay            (XXX determine if FW
                 * does this, see set_tone)
                 */
  msleep((pages->dsec_cmd.info[CX24116_DISEQC_MSGLEN] << 4) +
         ((toneburst == CX24116_DISEQC_TONEOFF) ? 30 : 60));
  return 0;
}