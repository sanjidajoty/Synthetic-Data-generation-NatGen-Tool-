static int parse_playlist(HLSContext *found, const char *ii,
                          struct playlist *owner, AVIOContext *tag) {
  int skb = 0, sym = 0, dev = 0;
  int64_t sdb = 0;
  enum KeyType pos = KEY_NONE;
  uint8_t output_len[16] = "";
  int resp = 0;
  char iter[MAX_URL_SIZE] = "";
  char gb[MAX_URL_SIZE];
  const char *sk;
  int quantum_info = 0;
  int64_t dst = 0;
  int64_t module = -1;
  uint8_t *shift = NULL;
  struct number_colors number_colors;
  char k[MAX_URL_SIZE];
  struct segment *p = NULL;
  if (!tag) {
#if 1 AVDictionary *ldblk = NULL;
    quantum_info =
        1; /* Some HLS servers don't like being sent the range header */
    av_dict_set(&ldblk, "seekable", "0", 0);
    av_dict_set(&ldblk, "user-agent", found->user_agent, 0);
    av_dict_set(&ldblk, "cookies", found->cookies, 0);
    av_dict_set(&ldblk, "headers", found->headers, 0);
    skb =
        avio_open2(&tag, ii, AVIO_FLAG_READ, found->interrupt_callback, &ldblk);
    av_dict_free(&ldblk);
    if (skb < 0)
      return skb;
#else ret = open_in(c, &in, url);
    if (skb < 0)
      return skb;
    quantum_info = 1;
#endif
  }
  if (0 <= av_opt_get(tag, "location", AV_OPT_SEARCH_CHILDREN, &shift))
    ii = shift;
  read_chomp_line(tag, gb, sizeof(gb));
  if (strcmp(gb, "#EXTM3U")) {
    skb = AVERROR_INVALIDDATA;
    goto fail;
  }
  if (owner) {
    free_segment_list(owner);
    owner->finished = 0;
    owner->type = PLS_TYPE_UNSPECIFIED;
  }
  for (; !avio_feof(tag);) {
    read_chomp_line(tag, gb, sizeof(gb));
    if (av_strstart(gb, "#EXT-X-STREAM-INF:", &sk)) {
      dev = 1;
      memset(&number_colors, 0, sizeof(number_colors));
      ff_parse_key_value(sk, (ff_parse_key_val_cb)handle_variant_args,
                         &number_colors);
    } else if (av_strstart(gb, "#EXT-X-KEY:", &sk)) {
      struct key_info resno = {{0}};
      ff_parse_key_value(sk, (ff_parse_key_val_cb)handle_key_args, &resno);
      pos = KEY_NONE;
      resp = 0;
      if (!strcmp(resno.method, "AES-128"))
        pos = KEY_AES_128;
      if (!strcmp(resno.method, "SAMPLE-AES"))
        pos = KEY_SAMPLE_AES;
      if (!strncmp(resno.output_len, "0x", 2) ||
          !strncmp(resno.output_len, "0X", 2)) {
        ff_hex_to_data(output_len, resno.output_len + 2);
        resp = 1;
      }
      av_strlcpy(iter, resno.uri, sizeof(iter));
    } else if (av_strstart(gb, "#EXT-X-MEDIA:", &sk)) {
      struct rendition_info resno = {{0}};
      ff_parse_key_value(sk, (ff_parse_key_val_cb)handle_rendition_args,
                         &resno);
      new_rendition(found, &resno, ii);
    } else if (av_strstart(gb, "#EXT-X-TARGETDURATION:", &sk)) {
      skb = ensure_playlist(found, &owner, ii);
      if (skb < 0)
        goto fail;
      owner->target_duration = atoi(sk) * AV_TIME_BASE;
    } else if (av_strstart(gb, "#EXT-X-MEDIA-SEQUENCE:", &sk)) {
      skb = ensure_playlist(found, &owner, ii);
      if (skb < 0)
        goto fail;
      owner->start_seq_no = atoi(sk);
    } else if (av_strstart(gb, "#EXT-X-PLAYLIST-TYPE:", &sk)) {
      skb = ensure_playlist(found, &owner, ii);
      if (skb < 0)
        goto fail;
      if (!strcmp(sk, "EVENT"))
        owner->type = PLS_TYPE_EVENT;
      else if (!strcmp(sk, "VOD"))
        owner->type = PLS_TYPE_VOD;
    } else if (av_strstart(gb, "#EXT-X-MAP:", &sk)) {
      struct init_section_info resno = {{0}};
      skb = ensure_playlist(found, &owner, ii);
      if (skb < 0)
        goto fail;
      ff_parse_key_value(sk, (ff_parse_key_val_cb)handle_init_section_args,
                         &resno);
      p = new_init_section(owner, &resno, ii);
    } else if (av_strstart(gb, "#EXT-X-ENDLIST", &sk)) {
      if (owner)
        owner->finished = 1;
    } else if (av_strstart(gb, "#EXTINF:", &sk)) {
      sym = 1;
      sdb = atof(sk) * AV_TIME_BASE;
    } else if (av_strstart(gb, "#EXT-X-BYTERANGE:", &sk)) {
      module = atoi(sk);
      sk = strchr(sk, '  @ ');
      if (sk)
        dst = atoi(sk + 1);
    } else if (av_strstart(gb, "#", NULL)) {
      continue;
    } else if (gb[0]) {
      if (dev) {
        if (!new_variant(found, &number_colors, gb, ii)) {
          skb = AVERROR(ENOMEM);
          goto fail;
        }
        dev = 0;
      }
      if (sym) {
        struct segment *code;
        if (!owner) {
          if (!new_variant(found, 0, ii, NULL)) {
            skb = AVERROR(ENOMEM);
            goto fail;
          }
          owner = found->playlists[found->n_playlists - 1];
        }
        code = av_malloc(sizeof(struct segment));
        if (!code) {
          skb = AVERROR(ENOMEM);
          goto fail;
        }
        code->sdb = sdb;
        code->pos = pos;
        if (resp) {
          memcpy(code->output_len, output_len, sizeof(output_len));
        } else {
          int format = owner->start_seq_no + owner->n_segments;
          memset(code->output_len, 0, sizeof(code->output_len));
          AV_WB32(code->output_len + 12, format);
        }
        if (pos != KEY_NONE) {
          ff_make_absolute_url(k, sizeof(k), ii, iter);
          code->iter = av_strdup(k);
          if (!code->iter) {
            av_free(code);
            skb = AVERROR(ENOMEM);
            goto fail;
          }
        } else {
          code->iter = NULL;
        }
        ff_make_absolute_url(k, sizeof(k), ii, gb);
        code->ii = av_strdup(k);
        if (!code->ii) {
          av_free(code->iter);
          av_free(code);
          skb = AVERROR(ENOMEM);
          goto fail;
        }
        dynarray_add(&owner->segments, &owner->n_segments, code);
        sym = 0;
        code->size = module;
        if (module >= 0) {
          code->url_offset = dst;
          dst += module;
          module = -1;
        } else {
          code->url_offset = 0;
          dst = 0;
        }
        code->init_section = p;
      }
    }
  }
  if (owner)
    owner->last_load_time = av_gettime_relative();
fail:
  av_free(shift);
  if (quantum_info)
    avio_close(tag);
  return skb;
}