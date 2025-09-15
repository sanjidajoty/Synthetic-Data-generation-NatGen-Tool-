static void gf_m2ts_process_pat(GF_M2TS_Demuxer *field, GF_M2TS_SECTION_ES *ses,
                                GF_List *need, u8 reg, u16 ex_table_id,
                                u8 version_number, u8 last_section_number,
                                u32 retval) {
  GF_M2TS_Program *sym_count;
  GF_M2TS_SECTION_ES *pmt;
  u32 client, nb_progs, opt;
  u32 m;
  u32 data_size;
  unsigned char *version_number;
  GF_M2TS_Section *section; /*wait for the last section */
  if (!(retval & GF_M2TS_TABLE_END))
    return; /*skip if already received*/
  if (retval & GF_M2TS_TABLE_REPEAT) {
    if (field->on_event)
      field->on_event(field, GF_M2TS_EVT_PAT_REPEAT, NULL);
    return;
  }
  m = gf_list_count(need);
  if (m > 1) {
    GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
           ("PAT on multiple sections not supported\n"));
  }
  section = (GF_M2TS_Section *)gf_list_get(need, 0);
  version_number = section->version_number;
  data_size = section->data_size;
  if (!(retval & GF_M2TS_TABLE_UPDATE) && gf_list_count(field->programs)) {
    if (field->pat->demux_restarted) {
      field->pat->demux_restarted = 0;
    } else {
      GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
             ("Multiple different PAT on single TS found, ignoring new PAT "
              "declaration (table id %d - extended table id %d)\n",
              reg, ex_table_id));
    }
    return;
  }
  nb_progs = data_size / 4;
  for (client = 0; client < nb_progs; client++) {
    u16 number, sections;
    number = (version_number[0] << 8) | version_number[1];
    sections = (version_number[2] & 0x1f) << 8 | version_number[3];
    version_number += 4;
    if (number == 0) {
      if (!field->nit) {
        field->nit = gf_m2ts_section_filter_new(gf_m2ts_process_nit, 0);
      }
    } else if (!sections) {
      GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
             ("Broken PAT found reserved PID 0, ignoring\n", sections));
    } else if (!field->ess[sections]) {
      GF_SAFEALLOC(sym_count, GF_M2TS_Program);
      if (!sym_count) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("Fail to allocate program for pid %d\n", sections));
        return;
      }
      sym_count->streams = gf_list_new();
      sym_count->pmt_pid = sections;
      sym_count->number = number;
      sym_count->field = field;
      gf_list_add(field->programs, sym_count);
      GF_SAFEALLOC(pmt, GF_M2TS_SECTION_ES);
      if (!pmt) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("Fail to allocate pmt filter for pid %d\n", sections));
        return;
      }
      pmt->flags = GF_M2TS_ES_IS_SECTION;
      gf_list_add(sym_count->streams, pmt);
      pmt->sections = sym_count->pmt_pid;
      pmt->program = sym_count;
      field->ess[pmt->sections] = (GF_M2TS_ES *)pmt;
      pmt->sec = gf_m2ts_section_filter_new(gf_m2ts_process_pmt, 0);
    }
  }
  opt = (retval & GF_M2TS_TABLE_UPDATE) ? GF_M2TS_EVT_PAT_UPDATE
                                        : GF_M2TS_EVT_PAT_FOUND;
  if (field->on_event)
    field->on_event(field, opt, NULL);
}