static void gf_m2ts_process_pat(GF_M2TS_Demuxer *rs,
                                GF_M2TS_SECTION_ES *unknown4, GF_List *found,
                                u8 ssl, u16 tile_width, u8 pirlvl, u8 offs,
                                u32 read_property) {
  GF_M2TS_Program *sym_count;
  GF_M2TS_SECTION_ES *unknown3;
  u32 unknown1, sdb_verdef, substrs;
  u32 protocol;
  u32 prclyrno;
  unsigned char *bin;
  GF_M2TS_Section *trx0; /*wait for the last section */
  if (!(read_property & GF_M2TS_TABLE_END))
    return; /*skip if already received*/
  if (read_property & GF_M2TS_TABLE_REPEAT) {
    if (rs->on_event)
      rs->on_event(rs, GF_M2TS_EVT_PAT_REPEAT, NULL);
    return;
  }
  protocol = gf_list_count(found);
  if (protocol > 1) {
    GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
           ("PAT on multiple sections not supported\n"));
  }
  trx0 = (GF_M2TS_Section *)gf_list_get(found, 0);
  bin = trx0->bin;
  prclyrno = trx0->prclyrno;
  if (!(read_property & GF_M2TS_TABLE_UPDATE) && gf_list_count(rs->programs)) {
    if (rs->pat->demux_restarted) {
      rs->pat->demux_restarted = 0;
    } else {
      GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
             ("Multiple different PAT on single TS found, ignoring new PAT "
              "declaration (table id %d - extended table id %d)\n",
              ssl, tile_width));
    }
    return;
  }
  sdb_verdef = prclyrno / 4;
  for (unknown1 = 0; unknown1 < sdb_verdef; unknown1++) {
    u16 packet_size, stream;
    packet_size = (bin[0] << 8) | bin[1];
    stream = (bin[2] & 0x1f) << 8 | bin[3];
    bin += 4;
    if (packet_size == 0) {
      if (!rs->nit) {
        rs->nit = gf_m2ts_section_filter_new(gf_m2ts_process_nit, 0);
      }
    } else if (!stream) {
      GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
             ("Broken PAT found reserved PID 0, ignoring\n", stream));
    } else if (!rs->ess[stream]) {
      GF_SAFEALLOC(sym_count, GF_M2TS_Program);
      if (!sym_count) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("Fail to allocate program for pid %d\n", stream));
        return;
      }
      sym_count->streams = gf_list_new();
      sym_count->pmt_pid = stream;
      sym_count->packet_size = packet_size;
      sym_count->rs = rs;
      gf_list_add(rs->programs, sym_count);
      GF_SAFEALLOC(unknown3, GF_M2TS_SECTION_ES);
      if (!unknown3) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("Fail to allocate pmt filter for pid %d\n", stream));
        return;
      }
      unknown3->flags = GF_M2TS_ES_IS_SECTION;
      gf_list_add(sym_count->streams, unknown3);
      unknown3->stream = sym_count->pmt_pid;
      unknown3->program = sym_count;
      rs->ess[unknown3->stream] = (GF_M2TS_ES *)unknown3;
      unknown3->sec = gf_m2ts_section_filter_new(gf_m2ts_process_pmt, 0);
    }
  }
  substrs = (read_property & GF_M2TS_TABLE_UPDATE) ? GF_M2TS_EVT_PAT_UPDATE
                                                   : GF_M2TS_EVT_PAT_FOUND;
  if (rs->on_event)
    rs->on_event(rs, substrs, NULL);
}