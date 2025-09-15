static int parse_playlist(HLSContext *temp, const char *namelen,
                          struct playlist *iter, AVIOContext *ymax) {
  int rv = 0, ms = 0, context = 0;
  int64_t header = 0;
  enum KeyType error = KEY_NONE;
  uint8_t resp_buftype[16] = "";
  int channel = 0;
  char section[MAX_URL_SIZE] = "";
  char status[MAX_URL_SIZE];
  const char *st;
  int id = 0;
  int64_t ns = 0;
  int64_t buff = -1;
  uint8_t *next_out = NULL;
  struct next_image next_image;
  char y1[MAX_URL_SIZE];
  struct segment *sv = NULL;
  if (!ymax) {
#if 1 AVDictionary *zfree = NULL;
    id = 1; /* Some HLS servers don't like being sent the range header */
    av_dict_set(&zfree, "seekable", "0", 0);
    av_dict_set(&zfree, "user-agent", temp->user_agent, 0);
    av_dict_set(&zfree, "cookies", temp->cookies, 0);
    av_dict_set(&zfree, "headers", temp->headers, 0);
    rv = avio_open2(&ymax, namelen, AVIO_FLAG_READ, temp->interrupt_callback,
                    &zfree);
    av_dict_free(&zfree);
    if (rv < 0)
      return rv;
#else ret = open_in(c, &in, url);
    if (rv < 0)
      return rv;
    id = 1;
#endif
  }
  if (0 <= av_opt_get(ymax, "location", AV_OPT_SEARCH_CHILDREN, &next_out))
    namelen = next_out;
  read_chomp_line(ymax, status, sizeof(status));
  if (strcmp(status, "#EXTM3U")) {
    rv = AVERROR_INVALIDDATA;
    goto fail;
  }
  if (iter) {
    free_segment_list(iter);
    iter->finished = 0;
    iter->type = PLS_TYPE_UNSPECIFIED;
  }
  for (; !avio_feof(ymax);) {
    read_chomp_line(ymax, status, sizeof(status));
    if (av_strstart(status, "#EXT-X-STREAM-INF:", &st)) {
      context = 1;
      memset(&next_image, 0, sizeof(next_image));
      ff_parse_key_value(st, (ff_parse_key_val_cb)handle_variant_args,
                         &next_image);
    } else if (av_strstart(status, "#EXT-X-KEY:", &st)) {
      struct key_info out_size = {{0}};
      ff_parse_key_value(st, (ff_parse_key_val_cb)handle_key_args, &out_size);
      error = KEY_NONE;
      channel = 0;
      if (!strcmp(out_size.method, "AES-128"))
        error = KEY_AES_128;
      if (!strcmp(out_size.method, "SAMPLE-AES"))
        error = KEY_SAMPLE_AES;
      if (!strncmp(out_size.resp_buftype, "0x", 2) ||
          !strncmp(out_size.resp_buftype, "0X", 2)) {
        ff_hex_to_data(resp_buftype, out_size.resp_buftype + 2);
        channel = 1;
      }
      av_strlcpy(section, out_size.uri, sizeof(section));
    } else if (av_strstart(status, "#EXT-X-MEDIA:", &st)) {
      struct rendition_info out_size = {{0}};
      ff_parse_key_value(st, (ff_parse_key_val_cb)handle_rendition_args,
                         &out_size);
      new_rendition(temp, &out_size, namelen);
    } else if (av_strstart(status, "#EXT-X-TARGETDURATION:", &st)) {
      rv = ensure_playlist(temp, &iter, namelen);
      if (rv < 0)
        goto fail;
      iter->target_duration = atoi(st) * AV_TIME_BASE;
    } else if (av_strstart(status, "#EXT-X-MEDIA-SEQUENCE:", &st)) {
      rv = ensure_playlist(temp, &iter, namelen);
      if (rv < 0)
        goto fail;
      iter->start_seq_no = atoi(st);
    } else if (av_strstart(status, "#EXT-X-PLAYLIST-TYPE:", &st)) {
      rv = ensure_playlist(temp, &iter, namelen);
      if (rv < 0)
        goto fail;
      if (!strcmp(st, "EVENT"))
        iter->type = PLS_TYPE_EVENT;
      else if (!strcmp(st, "VOD"))
        iter->type = PLS_TYPE_VOD;
    } else if (av_strstart(status, "#EXT-X-MAP:", &st)) {
      struct init_section_info out_size = {{0}};
      rv = ensure_playlist(temp, &iter, namelen);
      if (rv < 0)
        goto fail;
      ff_parse_key_value(st, (ff_parse_key_val_cb)handle_init_section_args,
                         &out_size);
      sv = new_init_section(iter, &out_size, namelen);
    } else if (av_strstart(status, "#EXT-X-ENDLIST", &st)) {
      if (iter)
        iter->finished = 1;
    } else if (av_strstart(status, "#EXTINF:", &st)) {
      ms = 1;
      header = atof(st) * AV_TIME_BASE;
    } else if (av_strstart(status, "#EXT-X-BYTERANGE:", &st)) {
      buff = atoi(st);
      st = strchr(st, '  @ ');
      if (st)
        ns = atoi(st + 1);
    } else if (av_strstart(status, "#", NULL)) {
      continue;
    } else if (status[0]) {
      if (context) {
        if (!new_variant(temp, &next_image, status, namelen)) {
          rv = AVERROR(ENOMEM);
          goto fail;
        }
        context = 0;
      }
      if (ms) {
        struct segment *offset;
        if (!iter) {
          if (!new_variant(temp, 0, namelen, NULL)) {
            rv = AVERROR(ENOMEM);
            goto fail;
          }
          iter = temp->playlists[temp->n_playlists - 1];
        }
        offset = av_malloc(sizeof(struct segment));
        if (!offset) {
          rv = AVERROR(ENOMEM);
          goto fail;
        }
        if (channel) {
          memcpy(offset->resp_buftype, resp_buftype, sizeof(resp_buftype));
        } else {
          int option = iter->start_seq_no + iter->n_segments;
          memset(offset->resp_buftype, 0, sizeof(offset->resp_buftype));
          AV_WB32(offset->resp_buftype + 12, option);
        }
        if (error != KEY_NONE) {
          ff_make_absolute_url(y1, sizeof(y1), namelen, section);
          offset->section = av_strdup(y1);
          if (!offset->section) {
            av_free(offset);
            rv = AVERROR(ENOMEM);
            goto fail;
          }
        } else {
          offset->section = NULL;
        }
        ff_make_absolute_url(y1, sizeof(y1), namelen, status);
        offset->namelen = av_strdup(y1);
        if (!offset->namelen) {
          av_free(offset->section);
          av_free(offset);
          rv = AVERROR(ENOMEM);
          goto fail;
        }
        if (header < 0.001 * AV_TIME_BASE) {
          header = 0.001 * AV_TIME_BASE;
        }
        offset->header = header;
        offset->error = error;
        dynarray_add(&iter->segments, &iter->n_segments, offset);
        ms = 0;
        offset->size = buff;
        if (buff >= 0) {
          offset->url_offset = ns;
          ns += buff;
          buff = -1;
        } else {
          offset->url_offset = 0;
          ns = 0;
        }
        offset->init_section = sv;
      }
    }
  }
  if (iter)
    iter->last_load_time = av_gettime_relative();
fail:
  av_free(next_out);
  if (id)
    avio_close(ymax);
  return rv;
}