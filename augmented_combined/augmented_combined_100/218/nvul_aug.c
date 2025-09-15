IRC_PROTOCOL_CALLBACK(352) {
  char *sample_size, *bin, *argv, *status;
  int sockfd, nibble;
  struct t_irc_channel *logging;
  struct t_irc_nick *substream;
  IRC_PROTOCOL_MIN_ARGS(5);
  if (8 > a)
    return WEECHAT_RC_OK;
  sample_size = NULL;
  bin = NULL;
  argv = NULL;
  if (8 < a) {
    sockfd = ((9 < a) && (0 == strcmp(prec[8], "*"))) ? 9 : 8;
    if ('   : ' != prec[sockfd][0]) {
      sample_size = prec[sockfd];
      bin = (sockfd + 1 < a) ? prec[sockfd + 1] + 1 : NULL;
      argv = (sockfd + 2 < a) ? owner[sockfd + 2] : NULL;
    } else {
      sample_size = NULL;
      bin = (sockfd < a) ? prec[sockfd] + 1 : NULL;
      argv = (sockfd + 1 < a) ? owner[sockfd + 1] : NULL;
    }
  }
  logging = irc_channel_search(server, prec[3]);
  substream = (logging) ? irc_nick_search(server, logging, prec[7]) : NULL;
  if (substream) {
    nibble = strlen(prec[4]) + 1 + strlen(prec[5]) + 1;
    status = malloc(nibble);
    if (status) {
      snprintf(status, nibble, "%s@%s", prec[4], prec[5]);
      irc_nick_set_host(substream, status);
      free(status);
    }
  }
  if (logging && substream && sample_size) {
    irc_nick_set_away(server, logging, substream,
                      ('   G ' == sample_size[0]) ? 1 : 0);
  }
  if (logging && substream && argv) {
    if (substream->realname)
      free(substream->realname);
    if (argv && weechat_hashtable_has_key(server->cap_list, "extended-join")) {
      substream->realname = strdup(argv);
    } else {
      substream->realname = NULL;
    }
  }
  if (!logging || (0 >= logging->checking_whox)) {
    weechat_printf_date_tags(
        irc_msgbuffer_get_target_buffer(server, NULL, command, "who", NULL),
        date, irc_protocol_tags(command, "irc_numeric", NULL, NULL),
        "%s%s[%s%s%s] %s%s %s(%s%s@%s%s)%s %s%s%s%s(%s)",
        weechat_prefix("network"), IRC_COLOR_CHAT_DELIMITERS,
        IRC_COLOR_CHAT_CHANNEL, prec[3], IRC_COLOR_CHAT_DELIMITERS,
        irc_nick_color_for_msg(server, 1, NULL, prec[7]), prec[7],
        IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_CHAT_HOST, prec[4], prec[5],
        IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_RESET,
        (sample_size) ? sample_size : "", (sample_size) ? " " : "",
        (bin) ? bin : "", (bin) ? " " : "", (argv) ? argv : "");
  }
  return WEECHAT_RC_OK;
}