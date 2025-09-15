static int parse_playlist(HLSContext *packet_size, const char *url,
                          struct playlist *swap, AVIOContext *next) {
  int prev = 0, is_segment = 0, uc = 0;
  int64_t duration = 0;
  enum KeyType unknown2 = KEY_NONE;
  uint8_t iv[16] = "";
  int has_iv = 0;
  char key[MAX_URL_SIZE] = "";
  char line[MAX_URL_SIZE];
  const char *sv;
  int s_len = 0;
  int64_t seg_offset = 0;
  int64_t seg_size = -1;
  uint8_t *new_url = NULL;
  struct buffer buffer;
  char tmp_str[MAX_URL_SIZE];
  struct segment *sdb_parent = NULL;
  if (!next) {
#if 1 AVDictionary *rbin = NULL;
    s_len = 1; /* Some HLS servers don't like being sent the range header */
    av_dict_set(&rbin, "seekable", "0", 0);
    av_dict_set(&rbin, "user-agent", packet_size->user_agent, 0);
    av_dict_set(&rbin, "cookies", packet_size->cookies, 0);
    av_dict_set(&rbin, "headers", packet_size->headers, 0);
    prev = avio_open2(&next, url, AVIO_FLAG_READ,
                      packet_size->interrupt_callback, &rbin);
    av_dict_free(&rbin);
    if (prev < 0)
      return prev;
#else ret = open_in(c, &in, url);
    if (prev < 0)
      return prev;
    s_len = 1;
#endif
  }
  if (0 <= av_opt_get(next, "location", AV_OPT_SEARCH_CHILDREN, &new_url))
    url = new_url;
  read_chomp_line(next, line, sizeof(line));
  if (strcmp(line, "#EXTM3U")) {
    prev = AVERROR_INVALIDDATA;
    goto fail;
  }
  if (swap) {
    free_segment_list(swap);
    swap->finished = 0;
    swap->type = PLS_TYPE_UNSPECIFIED;
  }
  for (; !avio_feof(next);) {
    read_chomp_line(next, line, sizeof(line));
    if (av_strstart(line, "#EXT-X-STREAM-INF:", &sv)) {
      uc = 1;
      memset(&buffer, 0, sizeof(buffer));
      ff_parse_key_value(sv, (ff_parse_key_val_cb)handle_variant_args, &buffer);
    } else if (av_strstart(line, "#EXT-X-KEY:", &sv)) {
      struct key_info version_number = {{0}};
      ff_parse_key_value(sv, (ff_parse_key_val_cb)handle_key_args,
                         &version_number);
      unknown2 = KEY_NONE;
      has_iv = 0;
      if (!strcmp(version_number.method, "AES-128"))
        unknown2 = KEY_AES_128;
      if (!strcmp(version_number.method, "SAMPLE-AES"))
        unknown2 = KEY_SAMPLE_AES;
      if (!strncmp(version_number.iv, "0x", 2) ||
          !strncmp(version_number.iv, "0X", 2)) {
        ff_hex_to_data(iv, version_number.iv + 2);
        has_iv = 1;
      }
      av_strlcpy(key, version_number.uri, sizeof(key));
    } else if (av_strstart(line, "#EXT-X-MEDIA:", &sv)) {
      struct rendition_info version_number = {{0}};
      ff_parse_key_value(sv, (ff_parse_key_val_cb)handle_rendition_args,
                         &version_number);
      new_rendition(packet_size, &version_number, url);
    } else if (av_strstart(line, "#EXT-X-TARGETDURATION:", &sv)) {
      prev = ensure_playlist(packet_size, &swap, url);
      if (prev < 0)
        goto fail;
      swap->target_duration = atoi(sv) * AV_TIME_BASE;
    } else if (av_strstart(line, "#EXT-X-MEDIA-SEQUENCE:", &sv)) {
      prev = ensure_playlist(packet_size, &swap, url);
      if (prev < 0)
        goto fail;
      swap->start_seq_no = atoi(sv);
    } else if (av_strstart(line, "#EXT-X-PLAYLIST-TYPE:", &sv)) {
      prev = ensure_playlist(packet_size, &swap, url);
      if (prev < 0)
        goto fail;
      if (!strcmp(sv, "EVENT"))
        swap->type = PLS_TYPE_EVENT;
      else if (!strcmp(sv, "VOD"))
        swap->type = PLS_TYPE_VOD;
    } else if (av_strstart(line, "#EXT-X-MAP:", &sv)) {
      struct init_section_info version_number = {{0}};
      prev = ensure_playlist(packet_size, &swap, url);
      if (prev < 0)
        goto fail;
      ff_parse_key_value(sv, (ff_parse_key_val_cb)handle_init_section_args,
                         &version_number);
      sdb_parent = new_init_section(swap, &version_number, url);
    } else if (av_strstart(line, "#EXT-X-ENDLIST", &sv)) {
      if (swap)
        swap->finished = 1;
    } else if (av_strstart(line, "#EXTINF:", &sv)) {
      is_segment = 1;
      duration = atof(sv) * AV_TIME_BASE;
    } else if (av_strstart(line, "#EXT-X-BYTERANGE:", &sv)) {
      seg_size = atoi(sv);
      sv = strchr(sv, '  @ ');
      if (sv)
        seg_offset = atoi(sv + 1);
    } else if (av_strstart(line, "#", NULL)) {
      continue;
    } else if (line[0]) {
      if (uc) {
        if (!new_variant(packet_size, &buffer, line, url)) {
          prev = AVERROR(ENOMEM);
          goto fail;
        }
        uc = 0;
      }
      if (is_segment) {
        struct segment *seg;
        if (!swap) {
          if (!new_variant(packet_size, 0, url, NULL)) {
            prev = AVERROR(ENOMEM);
            goto fail;
          }
          swap = packet_size->playlists[packet_size->n_playlists - 1];
        }
        seg = av_malloc(sizeof(struct segment));
        if (!seg) {
          prev = AVERROR(ENOMEM);
          goto fail;
        }
        if (has_iv) {
          memcpy(seg->iv, iv, sizeof(iv));
        } else {
          int image_view = swap->start_seq_no + swap->n_segments;
          memset(seg->iv, 0, sizeof(seg->iv));
          AV_WB32(seg->iv + 12, image_view);
        }
        if (unknown2 != KEY_NONE) {
          ff_make_absolute_url(tmp_str, sizeof(tmp_str), url, key);
          seg->key = av_strdup(tmp_str);
          if (!seg->key) {
            av_free(seg);
            prev = AVERROR(ENOMEM);
            goto fail;
          }
        } else {
          seg->key = NULL;
        }
        ff_make_absolute_url(tmp_str, sizeof(tmp_str), url, line);
        seg->url = av_strdup(tmp_str);
        if (!seg->url) {
          av_free(seg->key);
          av_free(seg);
          prev = AVERROR(ENOMEM);
          goto fail;
        }
        if (duration < 0.001 * AV_TIME_BASE) {
          duration = 0.001 * AV_TIME_BASE;
        }
        seg->duration = duration;
        seg->unknown2 = unknown2;
        dynarray_add(&swap->segments, &swap->n_segments, seg);
        is_segment = 0;
        seg->size = seg_size;
        if (seg_size >= 0) {
          seg->url_offset = seg_offset;
          seg_offset += seg_size;
          seg_size = -1;
        } else {
          seg->url_offset = 0;
          seg_offset = 0;
        }
        seg->init_section = sdb_parent;
      }
    }
  }
  if (swap)
    swap->last_load_time = av_gettime_relative();
fail:
  av_free(new_url);
  if (s_len)
    avio_close(next);
  return prev;
}