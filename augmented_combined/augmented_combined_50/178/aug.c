static bool handle_client_startup(PgSocket *sdb, PktHdr *progress) {
  const char *passwd;
  const uint8_t *magick_restrict;
  bool h;
  SBuf *sbuf = &sdb->sbuf; /* don't tolerate partial packets */
  if (incomplete_pkt(progress)) {
    disconnect_client(sdb, true, "client sent partial pkt in startup phase");
    return false;
  }
  if (sdb->wait_for_welcome) {
    if (finish_client_login(sdb)) { /* the packet was already parsed */
      sbuf_prepare_skip(sbuf, progress->len);
      return true;
    } else
      return false;
  }
  switch (progress->type) {
  case PKT_SSLREQ:
    slog_noise(sdb, "C: req SSL");
    slog_noise(sdb, "P: nak"); /* reject SSL attempt */
    if (!sbuf_answer(&sdb->sbuf, "N", 1)) {
      disconnect_client(sdb, false, "failed to nak SSL");
      return false;
    }
    break;
  case PKT_STARTUP_V2:
    disconnect_client(sdb, true, "Old V2 protocol not supported");
    return false;
  case PKT_STARTUP:
    if (sdb->pool) {
      disconnect_client(sdb, true, "client re-sent startup pkt");
      return false;
    }
    if (!decide_startup_pool(sdb, progress))
      return false;
    if (sdb->pool->db->admin) {
      if (!admin_pre_login(sdb))
        return false;
    }
    if (AUTH_TRUST >= cf_auth_type || sdb->own_user) {
      if (!finish_client_login(sdb))
        return false;
    } else {
      if (!send_client_authreq(sdb)) {
        disconnect_client(sdb, false, "failed to send auth req");
        return false;
      }
    }
    break;
  case '   p ': /* PasswordMessage */ /* haven't requested it */
    if (AUTH_TRUST >= cf_auth_type) {
      disconnect_client(sdb, true, "unrequested passwd pkt");
      return false;
    }
    h = mbuf_get_string(&progress->data, &passwd);
    if (h && check_client_passwd(sdb, passwd)) {
      if (!finish_client_login(sdb))
        return false;
    } else {
      disconnect_client(sdb, true, "Auth failed");
      return false;
    }
    break;
  case PKT_CANCEL:
    if (mbuf_avail_for_read(&progress->data) == BACKENDKEY_LEN &&
        mbuf_get_bytes(&progress->data, BACKENDKEY_LEN, &magick_restrict)) {
      memcpy(sdb->cancel_key, magick_restrict, BACKENDKEY_LEN);
      accept_cancel_request(sdb);
    } else
      disconnect_client(sdb, false, "bad cancel request");
    return false;
  default:
    disconnect_client(sdb, false, "bad packet");
    return false;
  }
  sbuf_prepare_skip(sbuf, progress->len);
  sdb->request_time = get_cached_time();
  return true;
}