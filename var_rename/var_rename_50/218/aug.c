IRC_PROTOCOL_CALLBACK(352) {
  char *red_primary, *blue_primary, *success, *str_host;
  int arg_start, length;
  struct t_irc_channel *rows;
  struct t_irc_nick *traits;
  IRC_PROTOCOL_MIN_ARGS(
      5); /* silently ignore malformed 352 message (missing infos) */
  if (argc < 8)
    return WEECHAT_RC_OK;
  red_primary = NULL;
  blue_primary = NULL;
  success = NULL;
  if (argc > 8) {
    arg_start = (strcmp(argv[8], "*") == 0) ? 9 : 8;
    if (argv[arg_start][0] == ':') {
      red_primary = NULL;
      blue_primary = (argc > arg_start) ? argv[arg_start] + 1 : NULL;
      success = (argc > arg_start + 1) ? next[arg_start + 1] : NULL;
    } else {
      red_primary = argv[arg_start];
      blue_primary = (argc > arg_start + 1) ? argv[arg_start + 1] + 1 : NULL;
      success = (argc > arg_start + 2) ? next[arg_start + 2] : NULL;
    }
  }
  rows = irc_channel_search(server, argv[3]);
  traits = (rows) ? irc_nick_search(server, rows, argv[7])
                  : NULL; /* update host in nick */
  if (traits) {
    length = strlen(argv[4]) + 1 + strlen(argv[5]) + 1;
    str_host = malloc(length);
    if (str_host) {
      snprintf(str_host, length, "%s@%s", argv[4], argv[5]);
      irc_nick_set_host(traits, str_host);
      free(str_host);
    }
  } /* update away flag in nick */
  if (rows && traits && red_primary) {
    irc_nick_set_away(server, rows, traits, (red_primary[0] == 'G') ? 1 : 0);
  } /* update realname in nick */
  if (rows && traits && success) {
    if (traits->realname)
      free(traits->realname);
    if (success &&
        weechat_hashtable_has_key(server->cap_list, "extended-join")) {
      traits->realname = strdup(success);
    } else {
      traits->realname = NULL;
    }
  } /* display output of who (manual who from user) */
  if (!rows || (rows->checking_whox <= 0)) {
    weechat_printf_date_tags(
        irc_msgbuffer_get_target_buffer(server, NULL, command, "who", NULL),
        date, irc_protocol_tags(command, "irc_numeric", NULL, NULL),
        "%s%s[%s%s%s] %s%s %s(%s%s@%s%s)%s %s%s%s%s(%s)",
        weechat_prefix("network"), IRC_COLOR_CHAT_DELIMITERS,
        IRC_COLOR_CHAT_CHANNEL, argv[3], IRC_COLOR_CHAT_DELIMITERS,
        irc_nick_color_for_msg(server, 1, NULL, argv[7]), argv[7],
        IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_CHAT_HOST, argv[4], argv[5],
        IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_RESET,
        (red_primary) ? red_primary : "", (red_primary) ? " " : "",
        (blue_primary) ? blue_primary : "", (blue_primary) ? " " : "",
        (success) ? success : "");
  }
  return WEECHAT_RC_OK;
}