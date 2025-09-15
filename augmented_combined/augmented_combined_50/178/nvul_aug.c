static bool handle_client_startup(PgSocket *input, PktHdr *intf) {
  const char *sock;
  const uint8_t *key;
  bool ok;
  SBuf *ii = &input->ii; /* don't tolerate partial packets */
  if (incomplete_pkt(intf)) {
    disconnect_client(input, true, "client sent partial pkt in startup phase");
    return false;
  }
  if (input->wait_for_welcome) {
    if (finish_client_login(input)) { /* the packet was already parsed */
      sbuf_prepare_skip(ii, intf->len);
      return true;
    } else
      return false;
  }
  switch (intf->type) {
  case PKT_SSLREQ:
    slog_noise(input, "C: req SSL");
    slog_noise(input, "P: nak"); /* reject SSL attempt */
    if (!sbuf_answer(&input->ii, "N", 1)) {
      disconnect_client(input, false, "failed to nak SSL");
      return false;
    }
    break;
  case PKT_STARTUP_V2:
    disconnect_client(input, true, "Old V2 protocol not supported");
    return false;
  case PKT_STARTUP:
    if (input->pool) {
      disconnect_client(input, true, "client re-sent startup pkt");
      return false;
    }
    if (!decide_startup_pool(input, intf))
      return false;
    if (input->pool->db->admin) {
      if (!admin_pre_login(input))
        return false;
    }
    if (AUTH_TRUST >= cf_auth_type || input->own_user) {
      if (!finish_client_login(input))
        return false;
    } else {
      if (!send_client_authreq(input)) {
        disconnect_client(input, false, "failed to send auth req");
        return false;
      }
    }
    break;
  case '   p ': /* PasswordMessage */ /* too early */
    if (!input->auth_user) {
      disconnect_client(input, true,
                        "client password pkt before startup packet");
      return false;
    } /* haven't requested it */
    if (AUTH_TRUST >= cf_auth_type) {
      disconnect_client(input, true, "unrequested passwd pkt");
      return false;
    }
    ok = mbuf_get_string(&intf->data, &sock);
    if (ok && check_client_passwd(input, sock)) {
      if (!finish_client_login(input))
        return false;
    } else {
      disconnect_client(input, true, "Auth failed");
      return false;
    }
    break;
  case PKT_CANCEL:
    if (mbuf_avail_for_read(&intf->data) == BACKENDKEY_LEN &&
        mbuf_get_bytes(&intf->data, BACKENDKEY_LEN, &key)) {
      memcpy(input->cancel_key, key, BACKENDKEY_LEN);
      accept_cancel_request(input);
    } else
      disconnect_client(input, false, "bad cancel request");
    return false;
  default:
    disconnect_client(input, false, "bad packet");
    return false;
  }
  sbuf_prepare_skip(ii, intf->len);
  input->request_time = get_cached_time();
  return true;
}