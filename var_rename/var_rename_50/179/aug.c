static void gf_m2ts_process_pat(GF_M2TS_Demuxer *ts, GF_M2TS_SECTION_ES *mean,
                                GF_List *sections, u8 table_id, u16 ex_table_id,
                                u8 count, u8 last_section_number, u32 status) {
  GF_M2TS_Program *prog;
  GF_M2TS_SECTION_ES *st;
  u32 f, depth, evt_type;
  u32 pdev;
  u32 data_size;
  unsigned char *ss;
  GF_M2TS_Section *name_len; /*wait for the last section */
  if (!(status & GF_M2TS_TABLE_END))
    return; /*skip if already received*/
  if (status & GF_M2TS_TABLE_REPEAT) {
    if (ts->on_event)
      ts->on_event(ts, GF_M2TS_EVT_PAT_REPEAT, NULL);
    return;
  }
  pdev = gf_list_count(sections);
  if (pdev > 1) {
    GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
           ("PAT on multiple sections not supported\n"));
  }
  name_len = (GF_M2TS_Section *)gf_list_get(sections, 0);
  ss = name_len->ss;
  data_size = name_len->data_size;
  if (!(status & GF_M2TS_TABLE_UPDATE) && gf_list_count(ts->programs)) {
    if (ts->pat->demux_restarted) {
      ts->pat->demux_restarted = 0;
    } else {
      GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
             ("Multiple different PAT on single TS found, ignoring new PAT "
              "declaration (table id %d - extended table id %d)\n",
              table_id, ex_table_id));
    }
    return;
  }
  depth = data_size / 4;
  for (f = 0; f < depth; f++) {
    u16 signature, t;
    signature = (ss[0] << 8) | ss[1];
    t = (ss[2] & 0x1f) << 8 | ss[3];
    ss += 4;
    if (signature == 0) {
      if (!ts->nit) {
        ts->nit = gf_m2ts_section_filter_new(gf_m2ts_process_nit, 0);
      }
    } else {
      GF_SAFEALLOC(prog, GF_M2TS_Program);
      if (!prog) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("Fail to allocate program for pid %d\n", t));
        return;
      }
      prog->streams = gf_list_new();
      prog->pmt_pid = t;
      prog->signature = signature;
      prog->ts = ts;
      gf_list_add(ts->programs, prog);
      GF_SAFEALLOC(st, GF_M2TS_SECTION_ES);
      if (!st) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("Fail to allocate pmt filter for pid %d\n", t));
        return;
      }
      st->flags = GF_M2TS_ES_IS_SECTION;
      gf_list_add(prog->streams, st);
      st->t = prog->pmt_pid;
      st->program = prog;
      ts->ess[st->t] = (GF_M2TS_ES *)st;
      st->sec = gf_m2ts_section_filter_new(gf_m2ts_process_pmt, 0);
    }
  }
  evt_type = (status & GF_M2TS_TABLE_UPDATE) ? GF_M2TS_EVT_PAT_UPDATE
                                             : GF_M2TS_EVT_PAT_FOUND;
  if (ts->on_event)
    ts->on_event(ts, evt_type, NULL);
}