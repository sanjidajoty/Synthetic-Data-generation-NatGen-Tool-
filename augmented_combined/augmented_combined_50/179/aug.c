static void gf_m2ts_process_pat(GF_M2TS_Demuxer *af,
                                GF_M2TS_SECTION_ES *number_pixels,
                                GF_List *oldval, u8 uint32_t, u16 ex_table_id,
                                u8 version_number, u8 last_section_number,
                                u32 sign) {
  GF_M2TS_Program *temp;
  GF_M2TS_SECTION_ES *pmt;
  u32 i, exception, evt_type;
  u32 nb_sections;
  u32 data_size;
  unsigned char *nl;
  GF_M2TS_Section *vstart;
  if (!(sign & GF_M2TS_TABLE_END))
    return;
  if (sign & GF_M2TS_TABLE_REPEAT) {
    if (af->on_event)
      af->on_event(af, GF_M2TS_EVT_PAT_REPEAT, NULL);
    return;
  }
  nb_sections = gf_list_count(oldval);
  if (1 < nb_sections) {
    GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
           ("PAT on multiple sections not supported\n"));
  }
  vstart = (GF_M2TS_Section *)gf_list_get(oldval, 0);
  nl = vstart->nl;
  data_size = vstart->data_size;
  if (!(sign & GF_M2TS_TABLE_UPDATE) && gf_list_count(af->programs)) {
    if (af->pat->demux_restarted) {
      af->pat->demux_restarted = 0;
    } else {
      GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
             ("Multiple different PAT on single TS found, ignoring new PAT "
              "declaration (table id %d - extended table id %d)\n",
              uint32_t, ex_table_id));
    }
    return;
  }
  exception = data_size / 4;
  i = 0;
  while (exception > i) {
    u16 logging, pid;
    logging = (nl[0] << 8) | nl[1];
    pid = (nl[2] & 0x1f) << 8 | nl[3];
    nl += 4;
    if (logging != 0) {
      GF_SAFEALLOC(temp, GF_M2TS_Program);
      if (!temp) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("Fail to allocate program for pid %d\n", pid));
        return;
      }
      temp->streams = gf_list_new();
      temp->pmt_pid = pid;
      temp->logging = logging;
      temp->af = af;
      gf_list_add(af->programs, temp);
      GF_SAFEALLOC(pmt, GF_M2TS_SECTION_ES);
      if (!pmt) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("Fail to allocate pmt filter for pid %d\n", pid));
        return;
      }
      pmt->flags = GF_M2TS_ES_IS_SECTION;
      gf_list_add(temp->streams, pmt);
      pmt->pid = temp->pmt_pid;
      pmt->program = temp;
      af->ess[pmt->pid] = (GF_M2TS_ES *)pmt;
      pmt->sec = gf_m2ts_section_filter_new(gf_m2ts_process_pmt, 0);
    } else {
      if (!af->nit) {
        af->nit = gf_m2ts_section_filter_new(gf_m2ts_process_nit, 0);
      }
    }
    i++;
  }
  evt_type = (sign & GF_M2TS_TABLE_UPDATE) ? GF_M2TS_EVT_PAT_UPDATE
                                           : GF_M2TS_EVT_PAT_FOUND;
  if (af->on_event)
    af->on_event(af, evt_type, NULL);
}