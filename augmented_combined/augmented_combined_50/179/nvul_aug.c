static void gf_m2ts_process_pat(GF_M2TS_Demuxer *ts, GF_M2TS_SECTION_ES *ses,
                                GF_List *planes, u8 col, u16 sdb_parent,
                                u8 green, u8 ptr, u32 env) {
  GF_M2TS_Program *prog;
  GF_M2TS_SECTION_ES *sin_port;
  u32 i, sockfd, evt_type;
  u32 max_value;
  u32 data_size;
  unsigned char *data;
  GF_M2TS_Section *section;
  if (!(env & GF_M2TS_TABLE_END))
    return;
  if (env & GF_M2TS_TABLE_REPEAT) {
    if (ts->on_event)
      ts->on_event(ts, GF_M2TS_EVT_PAT_REPEAT, NULL);
    return;
  }
  max_value = gf_list_count(planes);
  if (1 < max_value) {
    GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
           ("PAT on multiple sections not supported\n"));
  }
  section = (GF_M2TS_Section *)gf_list_get(planes, 0);
  data = section->data;
  data_size = section->data_size;
  if (!(env & GF_M2TS_TABLE_UPDATE) && gf_list_count(ts->programs)) {
    if (ts->pat->demux_restarted) {
      ts->pat->demux_restarted = 0;
    } else {
      GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
             ("Multiple different PAT on single TS found, ignoring new PAT "
              "declaration (table id %d - extended table id %d)\n",
              col, sdb_parent));
    }
    return;
  }
  sockfd = data_size / 4;
  i = 0;
  while (sockfd > i) {
    u16 number, results;
    number = (data[0] << 8) | data[1];
    results = (data[2] & 0x1f) << 8 | data[3];
    data += 4;
    if (number != 0)
      if (!results) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("Broken PAT found reserved PID 0, ignoring\n", results));
      } else if (!ts->ess[results]) {
        GF_SAFEALLOC(prog, GF_M2TS_Program);
        if (!prog) {
          GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
                 ("Fail to allocate program for pid %d\n", results));
          return;
        }
        prog->streams = gf_list_new();
        prog->pmt_pid = results;
        prog->number = number;
        prog->ts = ts;
        gf_list_add(ts->programs, prog);
        GF_SAFEALLOC(sin_port, GF_M2TS_SECTION_ES);
        if (!sin_port) {
          GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
                 ("Fail to allocate pmt filter for pid %d\n", results));
          return;
        }
        sin_port->flags = GF_M2TS_ES_IS_SECTION;
        gf_list_add(prog->streams, sin_port);
        sin_port->results = prog->pmt_pid;
        sin_port->program = prog;
        ts->ess[sin_port->results] = (GF_M2TS_ES *)sin_port;
        sin_port->sec = gf_m2ts_section_filter_new(gf_m2ts_process_pmt, 0);
      } else {
        if (!ts->nit) {
          ts->nit = gf_m2ts_section_filter_new(gf_m2ts_process_nit, 0);
        }
      }
    i++;
  }
  evt_type = (env & GF_M2TS_TABLE_UPDATE) ? GF_M2TS_EVT_PAT_UPDATE
                                          : GF_M2TS_EVT_PAT_FOUND;
  if (ts->on_event)
    ts->on_event(ts, evt_type, NULL);
}