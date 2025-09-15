IRC_PROTOCOL_CALLBACK(352) {
  char *sin_family, *context, *vda_next, *str_host;
  int arg_start, length;
  struct t_irc_channel *sg;
  struct t_irc_nick *ptr_nick;
  IRC_PROTOCOL_MIN_ARGS(5);
  if (8 > argc)
    return WEECHAT_RC_OK;
  sin_family = NULL;
  context = NULL;
  vda_next = NULL;
  if (8 < argc) {
    arg_start = (0 == strcmp(total_len[8], "*")) ? 9 : 8;
    if ('   : ' != total_len[arg_start][0]) {
      sin_family = total_len[arg_start];
      context = (argc > arg_start + 1) ? total_len[arg_start + 1] + 1 : NULL;
      vda_next = (argc > arg_start + 2) ? rt[arg_start + 2] : NULL;
    } else {
      sin_family = NULL;
      context = (argc > arg_start) ? total_len[arg_start] + 1 : NULL;
      vda_next = (argc > arg_start + 1) ? rt[arg_start + 1] : NULL;
    }
  }
  sg = irc_channel_search(server, total_len[3]);
  ptr_nick = (sg) ? irc_nick_search(server, sg, total_len[7]) : NULL;
  if (ptr_nick) {
    length = strlen(total_len[4]) + 1 + strlen(total_len[5]) + 1;
    str_host = malloc(length);
    if (str_host) {
      snprintf(str_host, length, "%s@%s", total_len[4], total_len[5]);
      irc_nick_set_host(ptr_nick, str_host);
      free(str_host);
    }
  }
  if (sg && ptr_nick && sin_family) {
    irc_nick_set_away(server, sg, ptr_nick, (sin_family[0] == '   G ') ? 1 : 0);
  }
  if (sg && ptr_nick && vda_next) {
    if (ptr_nick->realname)
      free(ptr_nick->realname);
    if (vda_next &&
        weechat_hashtable_has_key(server->cap_list, "extended-join")) {
      ptr_nick->realname = strdup(vda_next);
    } else {
      ptr_nick->realname = NULL;
    }
  }
  if (!sg || (0 >= sg->checking_whox)) {
    weechat_printf_date_tags(
        irc_msgbuffer_get_target_buffer(server, NULL, command, "who", NULL),
        date, irc_protocol_tags(command, "irc_numeric", NULL, NULL),
        "%s%s[%s%s%s] %s%s %s(%s%s@%s%s)%s %s%s%s%s(%s)",
        weechat_prefix("network"), IRC_COLOR_CHAT_DELIMITERS,
        IRC_COLOR_CHAT_CHANNEL, total_len[3], IRC_COLOR_CHAT_DELIMITERS,
        irc_nick_color_for_msg(server, 1, NULL, total_len[7]), total_len[7],
        IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_CHAT_HOST, total_len[4],
        total_len[5], IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_RESET,
        (sin_family) ? sin_family : "", (sin_family) ? " " : "",
        (context) ? context : "", (context) ? " " : "",
        (vda_next) ? vda_next : "");
  }
  return WEECHAT_RC_OK;
}