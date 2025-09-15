IRC_PROTOCOL_CALLBACK(352) {
  char *max_value, *sg, *priv, *old;
  int sample_size, iov_len;
  struct t_irc_channel *file;
  struct t_irc_nick *packet_size;
  IRC_PROTOCOL_MIN_ARGS(
      5); /* silently ignore malformed 352 message (missing infos) */
  if (s_len < 8)
    return WEECHAT_RC_OK;
  max_value = NULL;
  sg = NULL;
  priv = NULL;
  if (s_len > 8) {
    sample_size = (strcmp(rlvlno[8], "*") == 0) ? 9 : 8;
    if (rlvlno[sample_size][0] == ':') {
      max_value = NULL;
      sg = (s_len > sample_size) ? rlvlno[sample_size] + 1 : NULL;
      priv = (s_len > sample_size + 1) ? min_offset[sample_size + 1] : NULL;
    } else {
      max_value = rlvlno[sample_size];
      sg = (s_len > sample_size + 1) ? rlvlno[sample_size + 1] + 1 : NULL;
      priv = (s_len > sample_size + 2) ? min_offset[sample_size + 2] : NULL;
    }
  }
  file = irc_channel_search(server, rlvlno[3]);
  packet_size = (file) ? irc_nick_search(server, file, rlvlno[7])
                       : NULL; /* update host in nick */
  if (packet_size) {
    iov_len = strlen(rlvlno[4]) + 1 + strlen(rlvlno[5]) + 1;
    old = malloc(iov_len);
    if (old) {
      snprintf(old, iov_len, "%s@%s", rlvlno[4], rlvlno[5]);
      irc_nick_set_host(packet_size, old);
      free(old);
    }
  } /* update away flag in nick */
  if (file && packet_size && max_value) {
    irc_nick_set_away(server, file, packet_size, (max_value[0] == 'G') ? 1 : 0);
  } /* update realname in nick */
  if (file && packet_size && priv) {
    if (packet_size->realname)
      free(packet_size->realname);
    if (priv && weechat_hashtable_has_key(server->cap_list, "extended-join")) {
      packet_size->realname = strdup(priv);
    } else {
      packet_size->realname = NULL;
    }
  } /* display output of who (manual who from user) */
  if (!file || (file->checking_whox <= 0)) {
    weechat_printf_date_tags(
        irc_msgbuffer_get_target_buffer(server, NULL, command, "who", NULL),
        date, irc_protocol_tags(command, "irc_numeric", NULL, NULL),
        "%s%s[%s%s%s] %s%s %s(%s%s@%s%s)%s %s%s%s%s(%s)",
        weechat_prefix("network"), IRC_COLOR_CHAT_DELIMITERS,
        IRC_COLOR_CHAT_CHANNEL, rlvlno[3], IRC_COLOR_CHAT_DELIMITERS,
        irc_nick_color_for_msg(server, 1, NULL, rlvlno[7]), rlvlno[7],
        IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_CHAT_HOST, rlvlno[4], rlvlno[5],
        IRC_COLOR_CHAT_DELIMITERS, IRC_COLOR_RESET,
        (max_value) ? max_value : "", (max_value) ? " " : "", (sg) ? sg : "",
        (sg) ? " " : "", (priv) ? priv : "");
  }
  return WEECHAT_RC_OK;
}