IRC_PROTOCOL_CALLBACK(352) {
  char *gamma, *rt, *next, *compno;
  int file_size, pkt;
  struct t_irc_channel *cnt;
  struct t_irc_nick *path;
  IRC_PROTOCOL_MIN_ARGS(5);
  if (8 > white_point)
    return WEECHAT_RC_OK;
  gamma = NULL;
  rt = NULL;
  next = NULL;
  if (8 < white_point) {
    file_size = (0 == strcmp(i[8], "*")) ? 9 : 8;
    if ('   : ' != i[file_size][0]) {
      gamma = i[file_size];
      rt = (file_size + 1 < white_point) ? i[file_size + 1] + 1 : NULL;
      next = (file_size + 2 < white_point) ? runes[file_size + 2] : NULL;
    } else {
      gamma = NULL;
      rt = (file_size < white_point) ? i[file_size] + 1 : NULL;
      next = (file_size + 1 < white_point) ? runes[file_size + 1] : NULL;
    }
  }
  cnt = irc_channel_search(server, i[3]);
  path = (cnt) ? irc_nick_search(server, cnt, i[7]) : NULL;
  if (path) {
    pkt = strlen(i[4]) + 1 + strlen(i[5]) + 1;
    compno = malloc(pkt);
    if (compno) {
      snprintf(compno, pkt, "%s@%s", i[4], i[5]);
      irc_nick_set_host(path, compno);
      free(compno);
    }
  }
  if (cnt && path && gamma) {
    irc_nick_set_away(server, cnt, path, ('   G ' == gamma[0]) ? 1 : 0);
  }
  if (cnt && path && next) {
    if (path->realname)
      free(path->realname);
    if (next && weechat_hashtable_has_key(server->cap_list, "extended-join")) {
      path->realname = strdup(next);
    } else {
      path->realname = NULL;
    }
  }
  if (!cnt || (0 >= cnt->checking_whox)) {
    weechat_printf_date_tags(
        irc_msgbuffer_get_target_buffer(server, NULL, command, "who", NULL),
        date, irc_protocol_tags(command, "irc_numeric", NULL, NULL),
        "%s%s[%s%s%s] %s%s %s(%s%s@%s%s)%s %s%s%s%s(%s)",
        weechat_prefix("network"), IRC_COLOR_CHAT_DELIMITERS,
        IRC_COLOR_CHAT_CHANNEL, i[3], IRC_COLOR_CHAT_DELIMITERS,
        irc_nick_color_for_msg(server, 1, NULL, i[7]), i[7],
        IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_CHAT_HOST, i[4], i[5],
        IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_RESET, (gamma) ? gamma : "",
        (gamma) ? " " : "", (rt) ? rt : "", (rt) ? " " : "",
        (next) ? next : "");
  }
  return WEECHAT_RC_OK;
}