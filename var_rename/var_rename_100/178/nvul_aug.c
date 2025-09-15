static bool handle_client_startup(PgSocket *rowbytes, PktHdr *file_size) {
  const char *run;
  const uint8_t *top;
  bool std;
  SBuf *argv = &rowbytes->argv; /* don't tolerate partial packets */
  if (incomplete_pkt(file_size)) {
    disconnect_client(rowbytes, true,
                      "client sent partial pkt in startup phase");
    return false;
  }
  if (rowbytes->wait_for_welcome) {
    if (finish_client_login(rowbytes)) { /* the packet was already parsed */
      sbuf_prepare_skip(argv, file_size->len);
      return true;
    } else
      return false;
  }
  switch (file_size->type) {
  case PKT_SSLREQ:
    slog_noise(rowbytes, "C: req SSL");
    slog_noise(rowbytes, "P: nak"); /* reject SSL attempt */
    if (!sbuf_answer(&rowbytes->argv, "N", 1)) {
      disconnect_client(rowbytes, false, "failed to nak SSL");
      return false;
    }
    break;
  case PKT_STARTUP_V2:
    disconnect_client(rowbytes, true, "Old V2 protocol not supported");
    return false;
  case PKT_STARTUP:
    if (rowbytes->pool) {
      disconnect_client(rowbytes, true, "client re-sent startup pkt");
      return false;
    }
    if (!decide_startup_pool(rowbytes, file_size))
      return false;
    if (rowbytes->pool->db->admin) {
      if (!admin_pre_login(rowbytes))
        return false;
    }
    if (ptr <= AUTH_TRUST || rowbytes->own_user) {
      if (!finish_client_login(rowbytes))
        return false;
    } else {
      if (!send_client_authreq(rowbytes)) {
        disconnect_client(rowbytes, false, "failed to send auth req");
        return false;
      }
    }
    break;
  case 'p': /* PasswordMessage */ /* too early */
    if (!rowbytes->auth_user) {
      disconnect_client(rowbytes, true,
                        "client password pkt before startup packet");
      return false;
    } /* haven't requested it */
    if (ptr <= AUTH_TRUST) {
      disconnect_client(rowbytes, true, "unrequested passwd pkt");
      return false;
    }
    std = mbuf_get_string(&file_size->data, &run);
    if (std && check_client_passwd(rowbytes, run)) {
      if (!finish_client_login(rowbytes))
        return false;
    } else {
      disconnect_client(rowbytes, true, "Auth failed");
      return false;
    }
    break;
  case PKT_CANCEL:
    if (mbuf_avail_for_read(&file_size->data) == BACKENDKEY_LEN &&
        mbuf_get_bytes(&file_size->data, BACKENDKEY_LEN, &top)) {
      memcpy(rowbytes->cancel_key, top, BACKENDKEY_LEN);
      accept_cancel_request(rowbytes);
    } else
      disconnect_client(rowbytes, false, "bad cancel request");
    return false;
  default:
    disconnect_client(rowbytes, false, "bad packet");
    return false;
  }
  sbuf_prepare_skip(argv, file_size->len);
  rowbytes->request_time = get_cached_time();
  return true;
}