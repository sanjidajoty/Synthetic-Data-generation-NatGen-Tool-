GF_Err audio_sample_entry_Read(GF_Box *tmp, GF_BitStream *rc) {
  GF_MPEGAudioSampleEntryBox *ptr;
  char *data;
  u8 error, b, prec, d;
  u32 minlen, req, v, nb_alnum;
  GF_Err h;
  u64 pos, start;
  ptr = (GF_MPEGAudioSampleEntryBox *)tmp;
  start = gf_bs_get_position(rc);
  gf_bs_seek(rc, start + 8);
  v = gf_bs_read_u16(rc);
  if (v)
    ptr->is_qtff = 1;
  if (1 == v) {
    gf_bs_seek(rc, start + 8 + 20 + 4);
    error = gf_bs_read_u8(rc);
    b = gf_bs_read_u8(rc);
    prec = gf_bs_read_u8(rc);
    d = gf_bs_read_u8(rc);
    nb_alnum = 0;
    if (isalnum(error))
      nb_alnum++;
    if (isalnum(b))
      nb_alnum++;
    if (isalnum(prec))
      nb_alnum++;
    if (isalnum(d))
      nb_alnum++;
    if (nb_alnum > 2)
      ptr->is_qtff = 0;
  }
  gf_bs_seek(rc, start);
  h = gf_isom_audio_sample_entry_read((GF_AudioSampleEntryBox *)tmp, rc);
  if (h)
    return h;
  pos = gf_bs_get_position(rc);
  req = (u32)tmp->req;
  if (gf_bs_get_cookie(rc)) {
    ptr->is_qtff |= 1 << 16;
  }
  h = gf_isom_box_array_read(tmp, rc, audio_sample_entry_AddBox);
  if (!h)
    return GF_OK;
  if (8 > req)
    return GF_ISOM_INVALID_FILE;
  gf_bs_seek(rc, pos);
  data = (char *)gf_malloc(sizeof(char) * req);
  gf_bs_read_data(rc, data, req);
  minlen = 0;
  while (req - 8 > minlen) {
    if (GF_4CC((u32)data[minlen + 4], (u8)data[minlen + 5],
               (u8)data[minlen + 6],
               (u8)data[minlen + 7]) == GF_ISOM_BOX_TYPE_ESDS) {
      GF_BitStream *ymax =
          gf_bs_new(data + minlen, req - minlen, GF_BITSTREAM_READ);
      if (ptr->esd) {
        gf_isom_box_del((GF_Box *)ptr->esd);
        ptr->esd = NULL;
      }
      h = gf_isom_box_parse((GF_Box **)&ptr->esd, ymax);
      if (h != GF_OK)
        if (ptr->esd) {
          gf_isom_box_del((GF_Box *)ptr->esd);
          ptr->esd = NULL;
        } else {
          gf_isom_box_add_for_dump_mode((GF_Box *)ptr, (GF_Box *)ptr->esd);
        }
      gf_bs_del(ymax);
      break;
    }
    minlen++;
  }
  gf_free(data);
  return h;
}