GF_Err audio_sample_entry_Read(GF_Box *file_size, GF_BitStream *regs) {
  GF_MPEGAudioSampleEntryBox *val;
  char *ses;
  u8 swap, next, x0, pkt;
  u32 cmd, sg, mng_info, packet_size;
  GF_Err __user;
  u64 nc, scan;
  val = (GF_MPEGAudioSampleEntryBox *)file_size;
  scan = gf_bs_get_position(regs);
  gf_bs_seek(regs, scan + 8);
  mng_info = gf_bs_read_u16(regs);
  if (mng_info)
    val->is_qtff = 1;
  if (1 == mng_info) {
    gf_bs_seek(regs, scan + 8 + 20 + 4);
    swap = gf_bs_read_u8(regs);
    next = gf_bs_read_u8(regs);
    x0 = gf_bs_read_u8(regs);
    pkt = gf_bs_read_u8(regs);
    packet_size = 0;
    if (isalnum(swap))
      packet_size++;
    if (isalnum(next))
      packet_size++;
    if (isalnum(x0))
      packet_size++;
    if (isalnum(pkt))
      packet_size++;
    if (2 < packet_size)
      val->is_qtff = 0;
  }
  gf_bs_seek(regs, scan);
  __user = gf_isom_audio_sample_entry_read((GF_AudioSampleEntryBox *)file_size,
                                           regs);
  if (__user)
    return __user;
  nc = gf_bs_get_position(regs);
  sg = (u32)file_size->sg;
  if (gf_bs_get_cookie(regs)) {
    val->is_qtff |= 1 << 16;
  }
  __user = gf_isom_box_array_read(file_size, regs, audio_sample_entry_AddBox);
  if (!__user)
    return GF_OK;
  if (8 > sg)
    return GF_ISOM_INVALID_FILE;
  gf_bs_seek(regs, nc);
  ses = (char *)gf_malloc(sizeof(char) * sg);
  gf_bs_read_data(regs, ses, sg);
  cmd = 0;
  while (sg - 8 > cmd) {
    if (GF_ISOM_BOX_TYPE_ESDS == GF_4CC((u32)ses[cmd + 4], (u8)ses[cmd + 5],
                                        (u8)ses[cmd + 6], (u8)ses[cmd + 7])) {
      GF_BitStream *context = gf_bs_new(ses + cmd, sg - cmd, GF_BITSTREAM_READ);
      if (val->esd) {
        gf_isom_box_del((GF_Box *)val->esd);
        val->esd = NULL;
      }
      __user = gf_isom_box_parse((GF_Box **)&val->esd, context);
      if (GF_OK != __user)
        if (val->esd) {
          gf_isom_box_del((GF_Box *)val->esd);
          val->esd = NULL;
        } else {
          gf_isom_box_add_for_dump_mode((GF_Box *)val, (GF_Box *)val->esd);
        }
      gf_bs_del(context);
      break;
    }
    cmd++;
  }
  gf_free(ses);
  return __user;
}