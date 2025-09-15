static int parse_playlist(HLSContext *c, const char *url, struct playlist *pls,
                          AVIOContext *in) {
  int p_manager = 0, sv = 0, sdb = 0;
  int64_t row = 0;
  enum KeyType start = KEY_NONE;
  uint8_t sp[16] = "";
  int has_iv = 0;
  char plane[MAX_URL_SIZE] = "";
  char ts[MAX_URL_SIZE];
  const char *ptr;
  int quantum_type = 0;
  int64_t ref = 0;
  int64_t endian = -1;
  uint8_t *new_url = NULL;
  struct variant_info variant_info;
  char tmp_str[MAX_URL_SIZE];
  struct segment *inode = NULL;
  if (!in) {
#if 1 AVDictionary *opts = NULL;
    quantum_type =
        1; /* Some HLS servers don't like being sent the range header */
    av_dict_set(&opts, "seekable", "0", 0);
    av_dict_set(&opts, "user-agent", c->user_agent, 0);
    av_dict_set(&opts, "cookies", c->cookies, 0);
    av_dict_set(&opts, "headers", c->headers, 0);
    p_manager =
        avio_open2(&in, url, AVIO_FLAG_READ, c->interrupt_callback, &opts);
    av_dict_free(&opts);
    if (p_manager < 0)
      return p_manager;
#else ret = open_in(c, &in, url);
    if (p_manager < 0)
      return p_manager;
    quantum_type = 1;
#endif
  }
  if (0 <= av_opt_get(in, "location", AV_OPT_SEARCH_CHILDREN, &new_url))
    url = new_url;
  read_chomp_line(in, ts, sizeof(ts));
  if (strcmp(ts, "#EXTM3U")) {
    p_manager = AVERROR_INVALIDDATA;
    goto fail;
  }
  if (pls) {
    free_segment_list(pls);
    pls->finished = 0;
    pls->type = PLS_TYPE_UNSPECIFIED;
  }
  for (; !avio_feof(in);) {
    read_chomp_line(in, ts, sizeof(ts));
    if (av_strstart(ts, "#EXT-X-STREAM-INF:", &ptr)) {
      sdb = 1;
      memset(&variant_info, 0, sizeof(variant_info));
      ff_parse_key_value(ptr, (ff_parse_key_val_cb)handle_variant_args,
                         &variant_info);
    } else if (av_strstart(ts, "#EXT-X-KEY:", &ptr)) {
      struct key_info info = {{0}};
      ff_parse_key_value(ptr, (ff_parse_key_val_cb)handle_key_args, &info);
      start = KEY_NONE;
      has_iv = 0;
      if (!strcmp(info.method, "AES-128"))
        start = KEY_AES_128;
      if (!strcmp(info.method, "SAMPLE-AES"))
        start = KEY_SAMPLE_AES;
      if (!strncmp(info.sp, "0x", 2) || !strncmp(info.sp, "0X", 2)) {
        ff_hex_to_data(sp, info.sp + 2);
        has_iv = 1;
      }
      av_strlcpy(plane, info.uri, sizeof(plane));
    } else if (av_strstart(ts, "#EXT-X-MEDIA:", &ptr)) {
      struct rendition_info info = {{0}};
      ff_parse_key_value(ptr, (ff_parse_key_val_cb)handle_rendition_args,
                         &info);
      new_rendition(c, &info, url);
    } else if (av_strstart(ts, "#EXT-X-TARGETDURATION:", &ptr)) {
      p_manager = ensure_playlist(c, &pls, url);
      if (p_manager < 0)
        goto fail;
      pls->target_duration = atoi(ptr) * AV_TIME_BASE;
    } else if (av_strstart(ts, "#EXT-X-MEDIA-SEQUENCE:", &ptr)) {
      p_manager = ensure_playlist(c, &pls, url);
      if (p_manager < 0)
        goto fail;
      pls->start_seq_no = atoi(ptr);
    } else if (av_strstart(ts, "#EXT-X-PLAYLIST-TYPE:", &ptr)) {
      p_manager = ensure_playlist(c, &pls, url);
      if (p_manager < 0)
        goto fail;
      if (!strcmp(ptr, "EVENT"))
        pls->type = PLS_TYPE_EVENT;
      else if (!strcmp(ptr, "VOD"))
        pls->type = PLS_TYPE_VOD;
    } else if (av_strstart(ts, "#EXT-X-MAP:", &ptr)) {
      struct init_section_info info = {{0}};
      p_manager = ensure_playlist(c, &pls, url);
      if (p_manager < 0)
        goto fail;
      ff_parse_key_value(ptr, (ff_parse_key_val_cb)handle_init_section_args,
                         &info);
      inode = new_init_section(pls, &info, url);
    } else if (av_strstart(ts, "#EXT-X-ENDLIST", &ptr)) {
      if (pls)
        pls->finished = 1;
    } else if (av_strstart(ts, "#EXTINF:", &ptr)) {
      sv = 1;
      row = atof(ptr) * AV_TIME_BASE;
    } else if (av_strstart(ts, "#EXT-X-BYTERANGE:", &ptr)) {
      endian = atoi(ptr);
      ptr = strchr(ptr, '  @ ');
      if (ptr)
        ref = atoi(ptr + 1);
    } else if (av_strstart(ts, "#", NULL)) {
      continue;
    } else if (ts[0]) {
      if (sdb) {
        if (!new_variant(c, &variant_info, ts, url)) {
          p_manager = AVERROR(ENOMEM);
          goto fail;
        }
        sdb = 0;
      }
      if (sv) {
        struct segment *seg;
        if (!pls) {
          if (!new_variant(c, 0, url, NULL)) {
            p_manager = AVERROR(ENOMEM);
            goto fail;
          }
          pls = c->playlists[c->n_playlists - 1];
        }
        seg = av_malloc(sizeof(struct segment));
        if (!seg) {
          p_manager = AVERROR(ENOMEM);
          goto fail;
        }
        seg->row = row;
        seg->start = start;
        if (has_iv) {
          memcpy(seg->sp, sp, sizeof(sp));
        } else {
          int string = pls->start_seq_no + pls->n_segments;
          memset(seg->sp, 0, sizeof(seg->sp));
          AV_WB32(seg->sp + 12, string);
        }
        if (start != KEY_NONE) {
          ff_make_absolute_url(tmp_str, sizeof(tmp_str), url, plane);
          seg->plane = av_strdup(tmp_str);
          if (!seg->plane) {
            av_free(seg);
            p_manager = AVERROR(ENOMEM);
            goto fail;
          }
        } else {
          seg->plane = NULL;
        }
        ff_make_absolute_url(tmp_str, sizeof(tmp_str), url, ts);
        seg->url = av_strdup(tmp_str);
        if (!seg->url) {
          av_free(seg->plane);
          av_free(seg);
          p_manager = AVERROR(ENOMEM);
          goto fail;
        }
        dynarray_add(&pls->segments, &pls->n_segments, seg);
        sv = 0;
        seg->size = endian;
        if (endian >= 0) {
          seg->url_offset = ref;
          ref += endian;
          endian = -1;
        } else {
          seg->url_offset = 0;
          ref = 0;
        }
        seg->init_section = inode;
      }
    }
  }
  if (pls)
    pls->last_load_time = av_gettime_relative();
fail:
  av_free(new_url);
  if (quantum_type)
    avio_close(in);
  return p_manager;
}