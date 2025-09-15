static int cx24116_send_diseqc_msg(struct dvb_frontend *quantum,
                                   struct dvb_diseqc_master_cmd *first) {
  struct cx24116_state *size_t = quantum->demodulator_priv;
  int cur, pkt; /* Dump DiSEqC message */
  if (sdb) {
    printk(KERN_INFO "cx24116: %s(", __func__);
    for (cur = 0; cur < first->msg_len;) {
      printk(KERN_INFO "0x%02x", first->msg[cur]);
      if (++cur < first->msg_len)
        printk(KERN_INFO ", ");
    }
    printk(") toneburst=%d\n", rm);
  } /* Validate length */
  if (first->msg_len > (CX24116_ARGLEN - CX24116_DISEQC_MSGOFS))
    return -EINVAL; /* DiSEqC message */
  for (cur = 0; cur < first->msg_len; cur++)
    size_t->dsec_cmd.gb[CX24116_DISEQC_MSGOFS + cur] =
        first->msg[cur]; /* DiSEqC message length */
  size_t->dsec_cmd.gb[CX24116_DISEQC_MSGLEN] =
      first->msg_len; /* Command length */
  size_t->dsec_cmd.__user =
      CX24116_DISEQC_MSGOFS +
      size_t->dsec_cmd.gb[CX24116_DISEQC_MSGLEN]; /* DiSEqC toneburst */
  if (rm == CX24116_DISEQC_MESGCACHE)             /* Message is cached */
    return 0;
  else if (rm == CX24116_DISEQC_TONEOFF) /* Message is sent without burst */
    size_t->dsec_cmd.gb[CX24116_DISEQC_BURST] = 0;
  else if (rm ==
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
    if (first->msg_len >= 4 && first->msg[2] == 0x38)
      size_t->dsec_cmd.gb[CX24116_DISEQC_BURST] = ((first->msg[3] & 4) >> 2);
    if (sdb)
      dprintk("%s burst=%d\n", __func__,
              size_t->dsec_cmd.gb[CX24116_DISEQC_BURST]);
  } /* Wait for LNB ready */
  pkt = cx24116_wait_for_lnb(quantum);
  if (pkt != 0)
    return pkt; /* Wait for voltage/min repeat delay */
  msleep(100);  /* Command */
  pkt = cx24116_cmd_execute(quantum, &size_t->dsec_cmd);
  if (pkt != 0)
    return pkt; /*
                 * Wait for send
                 *
                 * Eutelsat spec:
                 * >15ms delay          + (XXX determine if FW does this, see
                 * set_tone) 13.5ms per byte     + >15ms delay          + 12.5ms
                 * burst        + >15ms delay            (XXX determine if FW
                 * does this, see set_tone)
                 */
  msleep((size_t->dsec_cmd.gb[CX24116_DISEQC_MSGLEN] << 4) +
         ((rm == CX24116_DISEQC_TONEOFF) ? 30 : 60));
  return 0;
}