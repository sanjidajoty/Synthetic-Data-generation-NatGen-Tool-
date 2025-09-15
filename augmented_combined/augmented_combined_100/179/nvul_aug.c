static void gf_m2ts_process_pat(GF_M2TS_Demuxer *entry, GF_M2TS_SECTION_ES *idx,
                                GF_List *sk, u8 op, u16 x0, u8 length,
                                u8 mng_info, u32 buffer) {
  GF_M2TS_Program *psd_info;
  GF_M2TS_SECTION_ES *duration;
  u32 max, bytes_per_pixel, output_len;
  u32 dest;
  u32 rec;
  unsigned char *image;
  GF_M2TS_Section *total_len;
  if (!(buffer & GF_M2TS_TABLE_END))
    return;
  if (buffer & GF_M2TS_TABLE_REPEAT) {
    if (entry->on_event)
      entry->on_event(entry, GF_M2TS_EVT_PAT_REPEAT, NULL);
    return;
  }
  dest = gf_list_count(sk);
  if (1 < dest) {
    GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
           ("PAT on multiple sections not supported\n"));
  }
  total_len = (GF_M2TS_Section *)gf_list_get(sk, 0);
  image = total_len->image;
  rec = total_len->rec;
  if (!(buffer & GF_M2TS_TABLE_UPDATE) && gf_list_count(entry->programs)) {
    if (entry->pat->demux_restarted) {
      entry->pat->demux_restarted = 0;
    } else {
      GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
             ("Multiple different PAT on single TS found, ignoring new PAT "
              "declaration (table id %d - extended table id %d)\n",
              op, x0));
    }
    return;
  }
  bytes_per_pixel = rec / 4;
  max = 0;
  while (bytes_per_pixel > max) {
    u16 ses, opt;
    ses = (image[0] << 8) | image[1];
    opt = (image[2] & 0x1f) << 8 | image[3];
    image += 4;
    if (0 != ses)
      if (!opt) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("Broken PAT found reserved PID 0, ignoring\n", opt));
      } else if (!entry->ess[opt]) {
        GF_SAFEALLOC(psd_info, GF_M2TS_Program);
        if (!psd_info) {
          GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
                 ("Fail to allocate program for pid %d\n", opt));
          return;
        }
        psd_info->streams = gf_list_new();
        psd_info->pmt_pid = opt;
        psd_info->ses = ses;
        psd_info->entry = entry;
        gf_list_add(entry->programs, psd_info);
        GF_SAFEALLOC(duration, GF_M2TS_SECTION_ES);
        if (!duration) {
          GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
                 ("Fail to allocate pmt filter for pid %d\n", opt));
          return;
        }
        duration->flags = GF_M2TS_ES_IS_SECTION;
        gf_list_add(psd_info->streams, duration);
        duration->opt = psd_info->pmt_pid;
        duration->program = psd_info;
        entry->ess[duration->opt] = (GF_M2TS_ES *)duration;
        duration->sec = gf_m2ts_section_filter_new(gf_m2ts_process_pmt, 0);
      } else {
        if (!entry->nit) {
          entry->nit = gf_m2ts_section_filter_new(gf_m2ts_process_nit, 0);
        }
      }
    max++;
  }
  output_len = (buffer & GF_M2TS_TABLE_UPDATE) ? GF_M2TS_EVT_PAT_UPDATE
                                               : GF_M2TS_EVT_PAT_FOUND;
  if (entry->on_event)
    entry->on_event(entry, output_len, NULL);
}