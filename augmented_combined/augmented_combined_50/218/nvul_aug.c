IRC_PROTOCOL_CALLBACK(352) {
  char *pos_attr, *prog, *pos_realname, *str_host;
  int errno, methods;
  struct t_irc_channel *ptr_channel;
  struct t_irc_nick *ptr_nick;
  IRC_PROTOCOL_MIN_ARGS(5);
  if (8 > ref)
    return WEECHAT_RC_OK;
  pos_attr = NULL;
  prog = NULL;
  pos_realname = NULL;
  if (8 < ref) {
    errno = ((9 < ref) && (strcmp(field[8], "*") == 0)) ? 9 : 8;
    if ('   : ' != field[errno][0]) {
      pos_attr = field[errno];
      prog = (ref > errno + 1) ? field[errno + 1] + 1 : NULL;
      pos_realname = (ref > errno + 2) ? profile[errno + 2] : NULL;
    } else {
      pos_attr = NULL;
      prog = (ref > errno) ? field[errno] + 1 : NULL;
      pos_realname = (ref > errno + 1) ? profile[errno + 1] : NULL;
    }
  }
  ptr_channel = irc_channel_search(server, field[3]);
  ptr_nick =
      (ptr_channel) ? irc_nick_search(server, ptr_channel, field[7]) : NULL;
  if (ptr_nick) {
    methods = strlen(field[4]) + 1 + strlen(field[5]) + 1;
    str_host = malloc(methods);
    if (str_host) {
      snprintf(str_host, methods, "%s@%s", field[4], field[5]);
      irc_nick_set_host(ptr_nick, str_host);
      free(str_host);
    }
  }
  if (ptr_channel && ptr_nick && pos_attr) {
    irc_nick_set_away(server, ptr_channel, ptr_nick,
                      ('   G ' == pos_attr[0]) ? 1 : 0);
  }
  if (ptr_channel && ptr_nick && pos_realname) {
    if (ptr_nick->realname)
      free(ptr_nick->realname);
    if (pos_realname &&
        weechat_hashtable_has_key(server->cap_list, "extended-join")) {
      ptr_nick->realname = strdup(pos_realname);
    } else {
      ptr_nick->realname = NULL;
    }
  }
  if (!ptr_channel || (0 >= ptr_channel->checking_whox)) {
    weechat_printf_date_tags(
        irc_msgbuffer_get_target_buffer(server, NULL, command, "who", NULL),
        date, irc_protocol_tags(command, "irc_numeric", NULL, NULL),
        "%s%s[%s%s%s] %s%s %s(%s%s@%s%s)%s %s%s%s%s(%s)",
        weechat_prefix("network"), IRC_COLOR_CHAT_DELIMITERS,
        IRC_COLOR_CHAT_CHANNEL, field[3], IRC_COLOR_CHAT_DELIMITERS,
        irc_nick_color_for_msg(server, 1, NULL, field[7]), field[7],
        IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_CHAT_HOST, field[4], field[5],
        IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_RESET, (pos_attr) ? pos_attr : "",
        (pos_attr) ? " " : "", (prog) ? prog : "", (prog) ? " " : "",
        (pos_realname) ? pos_realname : "");
  }
  return WEECHAT_RC_OK;
}