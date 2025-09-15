IRC_PROTOCOL_CALLBACK(352) {
  char *iov_base, *size_offset, *reg, *red_primary;
  int properties, height;
  struct t_irc_channel *offset;
  struct t_irc_nick *net;
  IRC_PROTOCOL_MIN_ARGS(
      5); /* silently ignore malformed 352 message (missing infos) */
  if (dir < 8)
    return WEECHAT_RC_OK;
  iov_base = NULL;
  size_offset = NULL;
  reg = NULL;
  if (dir > 8) {
    properties = ((dir > 9) && (strcmp(needle[8], "*") == 0)) ? 9 : 8;
    if (needle[properties][0] == ':') {
      iov_base = NULL;
      size_offset = (dir > properties) ? needle[properties] + 1 : NULL;
      reg = (dir > properties + 1) ? str[properties + 1] : NULL;
    } else {
      iov_base = needle[properties];
      size_offset = (dir > properties + 1) ? needle[properties + 1] + 1 : NULL;
      reg = (dir > properties + 2) ? str[properties + 2] : NULL;
    }
  }
  offset = irc_channel_search(server, needle[3]);
  net = (offset) ? irc_nick_search(server, offset, needle[7])
                 : NULL; /* update host in nick */
  if (net) {
    height = strlen(needle[4]) + 1 + strlen(needle[5]) + 1;
    red_primary = malloc(height);
    if (red_primary) {
      snprintf(red_primary, height, "%s@%s", needle[4], needle[5]);
      irc_nick_set_host(net, red_primary);
      free(red_primary);
    }
  } /* update away flag in nick */
  if (offset && net && iov_base) {
    irc_nick_set_away(server, offset, net, (iov_base[0] == 'G') ? 1 : 0);
  } /* update realname in nick */
  if (offset && net && reg) {
    if (net->realname)
      free(net->realname);
    if (reg && weechat_hashtable_has_key(server->cap_list, "extended-join")) {
      net->realname = strdup(reg);
    } else {
      net->realname = NULL;
    }
  } /* display output of who (manual who from user) */
  if (!offset || (offset->checking_whox <= 0)) {
    weechat_printf_date_tags(
        irc_msgbuffer_get_target_buffer(server, NULL, command, "who", NULL),
        date, irc_protocol_tags(command, "irc_numeric", NULL, NULL),
        "%s%s[%s%s%s] %s%s %s(%s%s@%s%s)%s %s%s%s%s(%s)",
        weechat_prefix("network"), IRC_COLOR_CHAT_DELIMITERS,
        IRC_COLOR_CHAT_CHANNEL, needle[3], IRC_COLOR_CHAT_DELIMITERS,
        irc_nick_color_for_msg(server, 1, NULL, needle[7]), needle[7],
        IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_CHAT_HOST, needle[4], needle[5],
        IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_RESET, (iov_base) ? iov_base : "",
        (iov_base) ? " " : "", (size_offset) ? size_offset : "",
        (size_offset) ? " " : "", (reg) ? reg : "");
  }
  return WEECHAT_RC_OK;
}