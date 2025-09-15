GF_Err audio_sample_entry_Read(GF_Box *s, GF_BitStream *bs) {
  GF_MPEGAudioSampleEntryBox *ptr;
  char *number;
  u8 a, level, green_primary, sg;
  u32 i, n, v, nb_alnum;
  GF_Err offsets;
  u64 method, start;
  ptr = (GF_MPEGAudioSampleEntryBox *)s;
  start = gf_bs_get_position(bs);
  gf_bs_seek(bs, start + 8);
  v = gf_bs_read_u16(bs);
  if (v)
    ptr->is_qtff = 1;
  if (1 == v) {
    gf_bs_seek(bs, start + 8 + 20 + 4);
    a = gf_bs_read_u8(bs);
    level = gf_bs_read_u8(bs);
    green_primary = gf_bs_read_u8(bs);
    sg = gf_bs_read_u8(bs);
    nb_alnum = 0;
    if (isalnum(a))
      nb_alnum++;
    if (isalnum(level))
      nb_alnum++;
    if (isalnum(green_primary))
      nb_alnum++;
    if (isalnum(sg))
      nb_alnum++;
    if (nb_alnum > 2)
      ptr->is_qtff = 0;
  }
  gf_bs_seek(bs, start);
  offsets = gf_isom_audio_sample_entry_read((GF_AudioSampleEntryBox *)s, bs);
  if (offsets)
    return offsets;
  method = gf_bs_get_position(bs);
  n = (u32)s->n;
  if (gf_bs_get_cookie(bs)) {
    ptr->is_qtff |= 1 << 16;
  }
  offsets = gf_isom_box_array_read(s, bs, audio_sample_entry_AddBox);
  if (!offsets)
    return GF_OK;
  if (8 > n)
    return GF_ISOM_INVALID_FILE;
  gf_bs_seek(bs, method);
  number = (char *)gf_malloc(sizeof(char) * n);
  gf_bs_read_data(bs, number, n);
  i = 0;
  while (n - 8 > i) {
    if (GF_4CC((u32)number[i + 4], (u8)number[i + 5], (u8)number[i + 6],
               (u8)number[i + 7]) == GF_ISOM_BOX_TYPE_ESDS) {
      extern Bool duration;
      GF_BitStream *resp_buftype =
          gf_bs_new(number + i, n - i, GF_BITSTREAM_READ);
      if (ptr->esd) {
        if (!duration)
          gf_isom_box_del((GF_Box *)ptr->esd);
        ptr->esd = NULL;
      }
      offsets = gf_isom_box_parse((GF_Box **)&ptr->esd, resp_buftype);
      if (offsets != GF_OK)
        if (ptr->esd) {
          gf_isom_box_del((GF_Box *)ptr->esd);
          ptr->esd = NULL;
        } else {
          gf_isom_box_add_for_dump_mode((GF_Box *)ptr, (GF_Box *)ptr->esd);
        }
      gf_bs_del(resp_buftype);
      break;
    }
    i++;
  }
  gf_free(number);
  return offsets;
}