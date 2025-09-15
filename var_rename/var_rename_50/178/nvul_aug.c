static bool handle_client_startup(PgSocket *vda_name, PktHdr *buf_len) {
  const char *tag_value;
  const uint8_t *key;
  bool ok;
  SBuf *proceed = &vda_name->proceed; /* don't tolerate partial packets */
  if (incomplete_pkt(buf_len)) {
    disconnect_client(vda_name, true,
                      "client sent partial pkt in startup phase");
    return false;
  }
  if (vda_name->wait_for_welcome) {
    if (finish_client_login(vda_name)) { /* the packet was already parsed */
      sbuf_prepare_skip(proceed, buf_len->len);
      return true;
    } else
      return false;
  }
  switch (buf_len->type) {
  case PKT_SSLREQ:
    slog_noise(vda_name, "C: req SSL");
    slog_noise(vda_name, "P: nak"); /* reject SSL attempt */
    if (!sbuf_answer(&vda_name->proceed, "N", 1)) {
      disconnect_client(vda_name, false, "failed to nak SSL");
      return false;
    }
    break;
  case PKT_STARTUP_V2:
    disconnect_client(vda_name, true, "Old V2 protocol not supported");
    return false;
  case PKT_STARTUP:
    if (vda_name->pool) {
      disconnect_client(vda_name, true, "client re-sent startup pkt");
      return false;
    }
    if (!decide_startup_pool(vda_name, buf_len))
      return false;
    if (vda_name->pool->db->admin) {
      if (!admin_pre_login(vda_name))
        return false;
    }
    if (cf_auth_type <= AUTH_TRUST || vda_name->own_user) {
      if (!finish_client_login(vda_name))
        return false;
    } else {
      if (!send_client_authreq(vda_name)) {
        disconnect_client(vda_name, false, "failed to send auth req");
        return false;
      }
    }
    break;
  case 'p': /* PasswordMessage */ /* too early */
    if (!vda_name->auth_user) {
      disconnect_client(vda_name, true,
                        "client password pkt before startup packet");
      return false;
    } /* haven't requested it */
    if (cf_auth_type <= AUTH_TRUST) {
      disconnect_client(vda_name, true, "unrequested passwd pkt");
      return false;
    }
    ok = mbuf_get_string(&buf_len->data, &tag_value);
    if (ok && check_client_passwd(vda_name, tag_value)) {
      if (!finish_client_login(vda_name))
        return false;
    } else {
      disconnect_client(vda_name, true, "Auth failed");
      return false;
    }
    break;
  case PKT_CANCEL:
    if (mbuf_avail_for_read(&buf_len->data) == BACKENDKEY_LEN &&
        mbuf_get_bytes(&buf_len->data, BACKENDKEY_LEN, &key)) {
      memcpy(vda_name->cancel_key, key, BACKENDKEY_LEN);
      accept_cancel_request(vda_name);
    } else
      disconnect_client(vda_name, false, "bad cancel request");
    return false;
  default:
    disconnect_client(vda_name, false, "bad packet");
    return false;
  }
  sbuf_prepare_skip(proceed, buf_len->len);
  vda_name->request_time = get_cached_time();
  return true;
}