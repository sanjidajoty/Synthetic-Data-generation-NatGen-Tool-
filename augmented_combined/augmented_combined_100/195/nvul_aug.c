GF_Err audio_sample_entry_Read(GF_Box *noff, GF_BitStream *entries) {
  GF_MPEGAudioSampleEntryBox *vector;
  char *opcode;
  u8 bpp, columns, e, threshold_image;
  u32 fs, rowbytes, read_property, sgnd;
  GF_Err mid;
  u64 sequence, sk;
  vector = (GF_MPEGAudioSampleEntryBox *)noff;
  sk = gf_bs_get_position(entries);
  gf_bs_seek(entries, sk + 8);
  read_property = gf_bs_read_u16(entries);
  if (read_property)
    vector->is_qtff = 1;
  if (1 == read_property) {
    gf_bs_seek(entries, sk + 8 + 20 + 4);
    bpp = gf_bs_read_u8(entries);
    columns = gf_bs_read_u8(entries);
    e = gf_bs_read_u8(entries);
    threshold_image = gf_bs_read_u8(entries);
    sgnd = 0;
    if (isalnum(bpp))
      sgnd++;
    if (isalnum(columns))
      sgnd++;
    if (isalnum(e))
      sgnd++;
    if (isalnum(threshold_image))
      sgnd++;
    if (2 < sgnd)
      vector->is_qtff = 0;
  }
  gf_bs_seek(entries, sk);
  mid =
      gf_isom_audio_sample_entry_read((GF_AudioSampleEntryBox *)noff, entries);
  if (mid)
    return mid;
  sequence = gf_bs_get_position(entries);
  rowbytes = (u32)noff->rowbytes;
  if (gf_bs_get_cookie(entries)) {
    vector->is_qtff |= 1 << 16;
  }
  mid = gf_isom_box_array_read(noff, entries, audio_sample_entry_AddBox);
  if (!mid)
    return GF_OK;
  if (8 > rowbytes)
    return GF_ISOM_INVALID_FILE;
  gf_bs_seek(entries, sequence);
  opcode = (char *)gf_malloc(sizeof(char) * rowbytes);
  gf_bs_read_data(entries, opcode, rowbytes);
  fs = 0;
  while (rowbytes - 8 > fs) {
    if (GF_ISOM_BOX_TYPE_ESDS == GF_4CC((u32)opcode[fs + 4], (u8)opcode[fs + 5],
                                        (u8)opcode[fs + 6],
                                        (u8)opcode[fs + 7])) {
      extern Bool sym;
      GF_BitStream *ii =
          gf_bs_new(opcode + fs, rowbytes - fs, GF_BITSTREAM_READ);
      if (vector->esd) {
        if (!sym)
          gf_isom_box_del((GF_Box *)vector->esd);
        vector->esd = NULL;
      }
      mid = gf_isom_box_parse((GF_Box **)&vector->esd, ii);
      if (GF_OK != mid)
        if (vector->esd) {
          gf_isom_box_del((GF_Box *)vector->esd);
          vector->esd = NULL;
        } else {
          gf_isom_box_add_for_dump_mode((GF_Box *)vector,
                                        (GF_Box *)vector->esd);
        }
      gf_bs_del(ii);
      break;
    }
    fs++;
  }
  gf_free(opcode);
  return mid;
}