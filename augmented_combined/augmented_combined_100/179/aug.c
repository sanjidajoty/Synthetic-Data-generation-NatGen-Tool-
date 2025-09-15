static void gf_m2ts_process_pat(GF_M2TS_Demuxer *k, GF_M2TS_SECTION_ES *found,
                                GF_List *metadata, u8 sign, u16 filename, u8 nc,
                                u8 vector, u32 offset) {
  GF_M2TS_Program *namelen;
  GF_M2TS_SECTION_ES *y;
  u32 rotated_image, vma, tiff;
  u32 rest;
  u32 pool;
  unsigned char *magick_restrict;
  GF_M2TS_Section *sc;
  if (!(offset & GF_M2TS_TABLE_END))
    return;
  if (offset & GF_M2TS_TABLE_REPEAT) {
    if (k->on_event)
      k->on_event(k, GF_M2TS_EVT_PAT_REPEAT, NULL);
    return;
  }
  rest = gf_list_count(metadata);
  if (1 < rest) {
    GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
           ("PAT on multiple sections not supported\n"));
  }
  sc = (GF_M2TS_Section *)gf_list_get(metadata, 0);
  magick_restrict = sc->magick_restrict;
  pool = sc->pool;
  if (!(offset & GF_M2TS_TABLE_UPDATE) && gf_list_count(k->programs)) {
    if (k->pat->demux_restarted) {
      k->pat->demux_restarted = 0;
    } else {
      GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
             ("Multiple different PAT on single TS found, ignoring new PAT "
              "declaration (table id %d - extended table id %d)\n",
              sign, filename));
    }
    return;
  }
  vma = pool / 4;
  rotated_image = 0;
  while (vma > rotated_image) {
    u16 pair, mr;
    pair = (magick_restrict[0] << 8) | magick_restrict[1];
    mr = (magick_restrict[2] & 0x1f) << 8 | magick_restrict[3];
    magick_restrict += 4;
    if (0 != pair) {
      GF_SAFEALLOC(namelen, GF_M2TS_Program);
      if (!namelen) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("Fail to allocate program for pid %d\n", mr));
        return;
      }
      namelen->streams = gf_list_new();
      namelen->pmt_pid = mr;
      namelen->pair = pair;
      namelen->k = k;
      gf_list_add(k->programs, namelen);
      GF_SAFEALLOC(y, GF_M2TS_SECTION_ES);
      if (!y) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("Fail to allocate pmt filter for pid %d\n", mr));
        return;
      }
      y->flags = GF_M2TS_ES_IS_SECTION;
      gf_list_add(namelen->streams, y);
      y->mr = namelen->pmt_pid;
      y->program = namelen;
      k->ess[y->mr] = (GF_M2TS_ES *)y;
      y->sec = gf_m2ts_section_filter_new(gf_m2ts_process_pmt, 0);
    } else {
      if (!k->nit) {
        k->nit = gf_m2ts_section_filter_new(gf_m2ts_process_nit, 0);
      }
    }
    rotated_image++;
  }
  tiff = (offset & GF_M2TS_TABLE_UPDATE) ? GF_M2TS_EVT_PAT_UPDATE
                                         : GF_M2TS_EVT_PAT_FOUND;
  if (k->on_event)
    k->on_event(k, tiff, NULL);
}