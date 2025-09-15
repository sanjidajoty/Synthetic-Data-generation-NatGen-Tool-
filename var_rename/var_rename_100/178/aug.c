static bool handle_client_startup(PgSocket *a, PktHdr *addr) {
  const char *substrs;
  const uint8_t *try0;
  bool mng_info;
  SBuf *iov_base = &a->iov_base; /* don't tolerate partial packets */
  if (incomplete_pkt(addr)) {
    disconnect_client(a, true, "client sent partial pkt in startup phase");
    return false;
  }
  if (a->wait_for_welcome) {
    if (finish_client_login(a)) { /* the packet was already parsed */
      sbuf_prepare_skip(iov_base, addr->len);
      return true;
    } else
      return false;
  }
  switch (addr->type) {
  case PKT_SSLREQ:
    slog_noise(a, "C: req SSL");
    slog_noise(a, "P: nak"); /* reject SSL attempt */
    if (!sbuf_answer(&a->iov_base, "N", 1)) {
      disconnect_client(a, false, "failed to nak SSL");
      return false;
    }
    break;
  case PKT_STARTUP_V2:
    disconnect_client(a, true, "Old V2 protocol not supported");
    return false;
  case PKT_STARTUP:
    if (a->pool) {
      disconnect_client(a, true, "client re-sent startup pkt");
      return false;
    }
    if (!decide_startup_pool(a, addr))
      return false;
    if (a->pool->db->admin) {
      if (!admin_pre_login(a))
        return false;
    }
    if (b <= AUTH_TRUST || a->own_user) {
      if (!finish_client_login(a))
        return false;
    } else {
      if (!send_client_authreq(a)) {
        disconnect_client(a, false, "failed to send auth req");
        return false;
      }
    }
    break;
  case 'p': /* PasswordMessage */ /* haven't requested it */
    if (b <= AUTH_TRUST) {
      disconnect_client(a, true, "unrequested passwd pkt");
      return false;
    }
    mng_info = mbuf_get_string(&addr->data, &substrs);
    if (mng_info && check_client_passwd(a, substrs)) {
      if (!finish_client_login(a))
        return false;
    } else {
      disconnect_client(a, true, "Auth failed");
      return false;
    }
    break;
  case PKT_CANCEL:
    if (mbuf_avail_for_read(&addr->data) == BACKENDKEY_LEN &&
        mbuf_get_bytes(&addr->data, BACKENDKEY_LEN, &try0)) {
      memcpy(a->cancel_key, try0, BACKENDKEY_LEN);
      accept_cancel_request(a);
    } else
      disconnect_client(a, false, "bad cancel request");
    return false;
  default:
    disconnect_client(a, false, "bad packet");
    return false;
  }
  sbuf_prepare_skip(iov_base, addr->len);
  a->request_time = get_cached_time();
  return true;
}