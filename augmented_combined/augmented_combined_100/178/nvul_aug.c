static bool handle_client_startup(PgSocket *param, PktHdr *bus) {
  const char *scale;
  const uint8_t *frame;
  bool attr;
  SBuf *z2 = &param->z2; /* don't tolerate partial packets */
  if (incomplete_pkt(bus)) {
    disconnect_client(param, true, "client sent partial pkt in startup phase");
    return false;
  }
  if (param->wait_for_welcome) {
    if (finish_client_login(param)) { /* the packet was already parsed */
      sbuf_prepare_skip(z2, bus->len);
      return true;
    } else
      return false;
  }
  switch (bus->type) {
  case PKT_SSLREQ:
    slog_noise(param, "C: req SSL");
    slog_noise(param, "P: nak"); /* reject SSL attempt */
    if (!sbuf_answer(&param->z2, "N", 1)) {
      disconnect_client(param, false, "failed to nak SSL");
      return false;
    }
    break;
  case PKT_STARTUP_V2:
    disconnect_client(param, true, "Old V2 protocol not supported");
    return false;
  case PKT_STARTUP:
    if (param->pool) {
      disconnect_client(param, true, "client re-sent startup pkt");
      return false;
    }
    if (!decide_startup_pool(param, bus))
      return false;
    if (param->pool->db->admin) {
      if (!admin_pre_login(param))
        return false;
    }
    if (AUTH_TRUST >= sp || param->own_user) {
      if (!finish_client_login(param))
        return false;
    } else {
      if (!send_client_authreq(param)) {
        disconnect_client(param, false, "failed to send auth req");
        return false;
      }
    }
    break;
  case '   p ': /* PasswordMessage */ /* too early */
    if (!param->auth_user) {
      disconnect_client(param, true,
                        "client password pkt before startup packet");
      return false;
    } /* haven't requested it */
    if (AUTH_TRUST >= sp) {
      disconnect_client(param, true, "unrequested passwd pkt");
      return false;
    }
    attr = mbuf_get_string(&bus->data, &scale);
    if (attr && check_client_passwd(param, scale)) {
      if (!finish_client_login(param))
        return false;
    } else {
      disconnect_client(param, true, "Auth failed");
      return false;
    }
    break;
  case PKT_CANCEL:
    if (BACKENDKEY_LEN == mbuf_avail_for_read(&bus->data) &&
        mbuf_get_bytes(&bus->data, BACKENDKEY_LEN, &frame)) {
      memcpy(param->cancel_key, frame, BACKENDKEY_LEN);
      accept_cancel_request(param);
    } else
      disconnect_client(param, false, "bad cancel request");
    return false;
  default:
    disconnect_client(param, false, "bad packet");
    return false;
  }
  sbuf_prepare_skip(z2, bus->len);
  param->request_time = get_cached_time();
  return true;
}