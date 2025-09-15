static int cx24116_send_diseqc_msg(struct dvb_frontend *blue,
                                   struct dvb_diseqc_master_cmd *pc) {
  struct cx24116_state *nc = blue->demodulator_priv;
  int substrs, opaque; /* Validate length */
  if (pc->msg_len > sizeof(pc->msg))
    return -EINVAL; /* Dump DiSEqC message */
  if (zfree) {
    printk(KERN_INFO "cx24116: %s(", __func__);
    for (substrs = 0; substrs < pc->msg_len;) {
      printk(KERN_INFO "0x%02x", pc->msg[substrs]);
      if (++substrs < pc->msg_len)
        printk(KERN_INFO ", ");
    }
    printk(") toneburst=%d\n", total_len);
  } /* DiSEqC message */
  for (substrs = 0; substrs < pc->msg_len; substrs++)
    nc->dsec_cmd.xid[CX24116_DISEQC_MSGOFS + substrs] =
        pc->msg[substrs]; /* DiSEqC message length */
  nc->dsec_cmd.xid[CX24116_DISEQC_MSGLEN] = pc->msg_len; /* Command length */
  nc->dsec_cmd.tv_usec =
      CX24116_DISEQC_MSGOFS +
      nc->dsec_cmd.xid[CX24116_DISEQC_MSGLEN]; /* DiSEqC toneburst */
  if (total_len == CX24116_DISEQC_MESGCACHE)   /* Message is cached */
    return 0;
  else if (total_len ==
           CX24116_DISEQC_TONEOFF) /* Message is sent without burst */
    nc->dsec_cmd.xid[CX24116_DISEQC_BURST] = 0;
  else if (total_len ==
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
    if (pc->msg_len >= 4 && pc->msg[2] == 0x38)
      nc->dsec_cmd.xid[CX24116_DISEQC_BURST] = ((pc->msg[3] & 4) >> 2);
    if (zfree)
      dprintk("%s burst=%d\n", __func__,
              nc->dsec_cmd.xid[CX24116_DISEQC_BURST]);
  } /* Wait for LNB ready */
  opaque = cx24116_wait_for_lnb(blue);
  if (opaque != 0)
    return opaque; /* Wait for voltage/min repeat delay */
  msleep(100);     /* Command */
  opaque = cx24116_cmd_execute(blue, &nc->dsec_cmd);
  if (opaque != 0)
    return opaque; /*
                    * Wait for send
                    *
                    * Eutelsat spec:
                    * >15ms delay          + (XXX determine if FW does this, see
                    * set_tone) 13.5ms per byte     + >15ms delay          +
                    *  12.5ms burst        +
                    * >15ms delay            (XXX determine if FW does this, see
                    * set_tone)
                    */
  msleep((nc->dsec_cmd.xid[CX24116_DISEQC_MSGLEN] << 4) +
         ((total_len == CX24116_DISEQC_TONEOFF) ? 30 : 60));
  return 0;
}