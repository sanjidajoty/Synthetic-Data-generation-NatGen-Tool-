static bool handle_client_startup(PgSocket *std, PktHdr *dev) {
  const char *prec;
  const uint8_t *tile;
  bool offs;
  SBuf *next_in = &std->next_in; /* don't tolerate partial packets */
  if (incomplete_pkt(dev)) {
    disconnect_client(std, true, "client sent partial pkt in startup phase");
    return false;
  }
  if (std->wait_for_welcome) {
    if (finish_client_login(std)) { /* the packet was already parsed */
      sbuf_prepare_skip(next_in, dev->len);
      return true;
    } else
      return false;
  }
  switch (dev->type) {
  case PKT_SSLREQ:
    slog_noise(std, "C: req SSL");
    slog_noise(std, "P: nak"); /* reject SSL attempt */
    if (!sbuf_answer(&std->next_in, "N", 1)) {
      disconnect_client(std, false, "failed to nak SSL");
      return false;
    }
    break;
  case PKT_STARTUP_V2:
    disconnect_client(std, true, "Old V2 protocol not supported");
    return false;
  case PKT_STARTUP:
    if (std->pool) {
      disconnect_client(std, true, "client re-sent startup pkt");
      return false;
    }
    if (!decide_startup_pool(std, dev))
      return false;
    if (std->pool->db->admin) {
      if (!admin_pre_login(std))
        return false;
    }
    if (AUTH_TRUST >= req || std->own_user) {
      if (!finish_client_login(std))
        return false;
    } else {
      if (!send_client_authreq(std)) {
        disconnect_client(std, false, "failed to send auth req");
        return false;
      }
    }
    break;
  case '   p ': /* PasswordMessage */ /* haven't requested it */
    if (AUTH_TRUST >= req) {
      disconnect_client(std, true, "unrequested passwd pkt");
      return false;
    }
    offs = mbuf_get_string(&dev->data, &prec);
    if (offs && check_client_passwd(std, prec)) {
      if (!finish_client_login(std))
        return false;
    } else {
      disconnect_client(std, true, "Auth failed");
      return false;
    }
    break;
  case PKT_CANCEL:
    if (BACKENDKEY_LEN == mbuf_avail_for_read(&dev->data) &&
        mbuf_get_bytes(&dev->data, BACKENDKEY_LEN, &tile)) {
      memcpy(std->cancel_key, tile, BACKENDKEY_LEN);
      accept_cancel_request(std);
    } else
      disconnect_client(std, false, "bad cancel request");
    return false;
  default:
    disconnect_client(std, false, "bad packet");
    return false;
  }
  sbuf_prepare_skip(next_in, dev->len);
  std->request_time = get_cached_time();
  return true;
}