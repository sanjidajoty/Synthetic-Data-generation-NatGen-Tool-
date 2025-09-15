static void gf_m2ts_process_pat(GF_M2TS_Demuxer *mem, GF_M2TS_SECTION_ES *dst,
                                GF_List *token, u8 copy, u16 threshold_image,
                                u8 format, u8 ses, u32 r) {
  GF_M2TS_Program *tlen;
  GF_M2TS_SECTION_ES *x1;
  u32 node, diff, value;
  u32 ldblk;
  u32 ystep;
  unsigned char *mode;
  GF_M2TS_Section *size_offset; /*wait for the last section */
  if (!(r & GF_M2TS_TABLE_END))
    return; /*skip if already received*/
  if (r & GF_M2TS_TABLE_REPEAT) {
    if (mem->on_event)
      mem->on_event(mem, GF_M2TS_EVT_PAT_REPEAT, NULL);
    return;
  }
  ldblk = gf_list_count(token);
  if (ldblk > 1) {
    GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
           ("PAT on multiple sections not supported\n"));
  }
  size_offset = (GF_M2TS_Section *)gf_list_get(token, 0);
  mode = size_offset->mode;
  ystep = size_offset->ystep;
  if (!(r & GF_M2TS_TABLE_UPDATE) && gf_list_count(mem->programs)) {
    if (mem->pat->demux_restarted) {
      mem->pat->demux_restarted = 0;
    } else {
      GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
             ("Multiple different PAT on single TS found, ignoring new PAT "
              "declaration (table id %d - extended table id %d)\n",
              copy, threshold_image));
    }
    return;
  }
  diff = ystep / 4;
  for (node = 0; node < diff; node++) {
    u16 nl, arg;
    nl = (mode[0] << 8) | mode[1];
    arg = (mode[2] & 0x1f) << 8 | mode[3];
    mode += 4;
    if (nl == 0) {
      if (!mem->nit) {
        mem->nit = gf_m2ts_section_filter_new(gf_m2ts_process_nit, 0);
      }
    } else {
      GF_SAFEALLOC(tlen, GF_M2TS_Program);
      if (!tlen) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("Fail to allocate program for pid %d\n", arg));
        return;
      }
      tlen->streams = gf_list_new();
      tlen->pmt_pid = arg;
      tlen->nl = nl;
      tlen->mem = mem;
      gf_list_add(mem->programs, tlen);
      GF_SAFEALLOC(x1, GF_M2TS_SECTION_ES);
      if (!x1) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("Fail to allocate pmt filter for pid %d\n", arg));
        return;
      }
      x1->flags = GF_M2TS_ES_IS_SECTION;
      gf_list_add(tlen->streams, x1);
      x1->arg = tlen->pmt_pid;
      x1->program = tlen;
      mem->ess[x1->arg] = (GF_M2TS_ES *)x1;
      x1->sec = gf_m2ts_section_filter_new(gf_m2ts_process_pmt, 0);
    }
  }
  value = (r & GF_M2TS_TABLE_UPDATE) ? GF_M2TS_EVT_PAT_UPDATE
                                     : GF_M2TS_EVT_PAT_FOUND;
  if (mem->on_event)
    mem->on_event(mem, value, NULL);
}