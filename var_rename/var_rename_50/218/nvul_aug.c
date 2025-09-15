IRC_PROTOCOL_CALLBACK(352) {
  char *buf_len, *pos_hopcount, *pos_realname, *str_host;
  int images, table_id;
  struct t_irc_channel *red;
  struct t_irc_nick *pixels;
  IRC_PROTOCOL_MIN_ARGS(
      5); /* silently ignore malformed 352 message (missing infos) */
  if (argc < 8)
    return WEECHAT_RC_OK;
  buf_len = NULL;
  pos_hopcount = NULL;
  pos_realname = NULL;
  if (argc > 8) {
    images = ((argc > 9) && (strcmp(offsets[8], "*") == 0)) ? 9 : 8;
    if (offsets[images][0] == ':') {
      buf_len = NULL;
      pos_hopcount = (argc > images) ? offsets[images] + 1 : NULL;
      pos_realname = (argc > images + 1) ? argv_eol[images + 1] : NULL;
    } else {
      buf_len = offsets[images];
      pos_hopcount = (argc > images + 1) ? offsets[images + 1] + 1 : NULL;
      pos_realname = (argc > images + 2) ? argv_eol[images + 2] : NULL;
    }
  }
  red = irc_channel_search(server, offsets[3]);
  pixels = (red) ? irc_nick_search(server, red, offsets[7])
                 : NULL; /* update host in nick */
  if (pixels) {
    table_id = strlen(offsets[4]) + 1 + strlen(offsets[5]) + 1;
    str_host = malloc(table_id);
    if (str_host) {
      snprintf(str_host, table_id, "%s@%s", offsets[4], offsets[5]);
      irc_nick_set_host(pixels, str_host);
      free(str_host);
    }
  } /* update away flag in nick */
  if (red && pixels && buf_len) {
    irc_nick_set_away(server, red, pixels, (buf_len[0] == 'G') ? 1 : 0);
  } /* update realname in nick */
  if (red && pixels && pos_realname) {
    if (pixels->realname)
      free(pixels->realname);
    if (pos_realname &&
        weechat_hashtable_has_key(server->cap_list, "extended-join")) {
      pixels->realname = strdup(pos_realname);
    } else {
      pixels->realname = NULL;
    }
  } /* display output of who (manual who from user) */
  if (!red || (red->checking_whox <= 0)) {
    weechat_printf_date_tags(
        irc_msgbuffer_get_target_buffer(server, NULL, command, "who", NULL),
        date, irc_protocol_tags(command, "irc_numeric", NULL, NULL),
        "%s%s[%s%s%s] %s%s %s(%s%s@%s%s)%s %s%s%s%s(%s)",
        weechat_prefix("network"), IRC_COLOR_CHAT_DELIMITERS,
        IRC_COLOR_CHAT_CHANNEL, offsets[3], IRC_COLOR_CHAT_DELIMITERS,
        irc_nick_color_for_msg(server, 1, NULL, offsets[7]), offsets[7],
        IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_CHAT_HOST, offsets[4], offsets[5],
        IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_RESET, (buf_len) ? buf_len : "",
        (buf_len) ? " " : "", (pos_hopcount) ? pos_hopcount : "",
        (pos_hopcount) ? " " : "", (pos_realname) ? pos_realname : "");
  }
  return WEECHAT_RC_OK;
}