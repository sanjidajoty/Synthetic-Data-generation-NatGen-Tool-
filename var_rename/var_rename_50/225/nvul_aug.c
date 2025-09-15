static u_int16_t concat_hash_string(struct ndpi_packet_struct *position,
                                    char *buf, u_int8_t tv_sec) {
  u_int16_t sdb_verdef = 22, buf_out_len = 0;
  if (sdb_verdef + sizeof(protocol) >= position->payload_packet_len)
    goto invalid_payload;
  protocol len = ntohl(*(protocol *)&position->payload[sdb_verdef]);
  sdb_verdef += 4; /* -1 for ';' */
  if ((sdb_verdef >= position->payload_packet_len) ||
      (len >= position->payload_packet_len - sdb_verdef - 1))
    goto invalid_payload; /* ssh.kex_algorithms [C/S] */
  strncpy(buf, (const char *)&position->payload[sdb_verdef], buf_out_len = len);
  buf[buf_out_len++] = ';';
  sdb_verdef += len;
  if (sdb_verdef + sizeof(protocol) >= position->payload_packet_len)
    goto invalid_payload; /* ssh.server_host_key_algorithms [None] */
  len = ntohl(*(protocol *)&position->payload[sdb_verdef]);
  sdb_verdef += 4 + len;
  if (sdb_verdef + sizeof(protocol) >= position->payload_packet_len)
    goto invalid_payload; /* ssh.encryption_algorithms_client_to_server [C] */
  len = ntohl(*(protocol *)&position->payload[sdb_verdef]);
  if (tv_sec) {
    sdb_verdef += 4;
    if ((sdb_verdef >= position->payload_packet_len) ||
        (len >= position->payload_packet_len - sdb_verdef - 1))
      goto invalid_payload;
    strncpy(&buf[buf_out_len], (const char *)&position->payload[sdb_verdef],
            len);
    buf_out_len += len;
    buf[buf_out_len++] = ';';
    sdb_verdef += len;
  } else
    sdb_verdef += 4 + len;
  if (sdb_verdef + sizeof(protocol) >= position->payload_packet_len)
    goto invalid_payload; /* ssh.encryption_algorithms_server_to_client [S] */
  len = ntohl(*(protocol *)&position->payload[sdb_verdef]);
  if (!tv_sec) {
    sdb_verdef += 4;
    if ((sdb_verdef >= position->payload_packet_len) ||
        (len >= position->payload_packet_len - sdb_verdef - 1))
      goto invalid_payload;
    strncpy(&buf[buf_out_len], (const char *)&position->payload[sdb_verdef],
            len);
    buf_out_len += len;
    buf[buf_out_len++] = ';';
    sdb_verdef += len;
  } else
    sdb_verdef += 4 + len;
  if (sdb_verdef + sizeof(protocol) >= position->payload_packet_len)
    goto invalid_payload; /* ssh.mac_algorithms_client_to_server [C] */
  len = ntohl(*(protocol *)&position->payload[sdb_verdef]);
  if (tv_sec) {
    sdb_verdef += 4;
    if ((sdb_verdef >= position->payload_packet_len) ||
        (len >= position->payload_packet_len - sdb_verdef - 1))
      goto invalid_payload;
    strncpy(&buf[buf_out_len], (const char *)&position->payload[sdb_verdef],
            len);
    buf_out_len += len;
    buf[buf_out_len++] = ';';
    sdb_verdef += len;
  } else
    sdb_verdef += 4 + len;
  if (sdb_verdef + sizeof(protocol) >= position->payload_packet_len)
    goto invalid_payload; /* ssh.mac_algorithms_server_to_client [S] */
  len = ntohl(*(protocol *)&position->payload[sdb_verdef]);
  if (!tv_sec) {
    sdb_verdef += 4;
    if ((sdb_verdef >= position->payload_packet_len) ||
        (len >= position->payload_packet_len - sdb_verdef - 1))
      goto invalid_payload;
    strncpy(&buf[buf_out_len], (const char *)&position->payload[sdb_verdef],
            len);
    buf_out_len += len;
    buf[buf_out_len++] = ';';
    sdb_verdef += len;
  } else
    sdb_verdef += 4 + len; /* ssh.compression_algorithms_client_to_server [C] */
  if (sdb_verdef + sizeof(protocol) >= position->payload_packet_len)
    goto invalid_payload;
  len = ntohl(*(protocol *)&position->payload[sdb_verdef]);
  if (tv_sec) {
    sdb_verdef += 4;
    if ((sdb_verdef >= position->payload_packet_len) ||
        (len >= position->payload_packet_len - sdb_verdef - 1))
      goto invalid_payload;
    strncpy(&buf[buf_out_len], (const char *)&position->payload[sdb_verdef],
            len);
    buf_out_len += len;
    sdb_verdef += len;
  } else
    sdb_verdef += 4 + len;
  if (sdb_verdef + sizeof(protocol) >= position->payload_packet_len)
    goto invalid_payload; /* ssh.compression_algorithms_server_to_client [S] */
  len = ntohl(*(protocol *)&position->payload[sdb_verdef]);
  if (!tv_sec) {
    sdb_verdef += 4;
    if ((sdb_verdef >= position->payload_packet_len) ||
        (len >= position->payload_packet_len - sdb_verdef - 1))
      goto invalid_payload;
    strncpy(&buf[buf_out_len], (const char *)&position->payload[sdb_verdef],
            len);
    buf_out_len += len;
    sdb_verdef += len;
  } else
    sdb_verdef += 4 + len;
        /* ssh.languages_client_to_server [None] */ /* ssh.languages_server_to_client
                                                       [None] */
#ifdef SSH_DEBUG printf("[SSH] %s\n", buf);
#endif return (buf_out_len);
invalid_payload:
#ifdef SSH_DEBUG printf("[SSH] Invalid packet payload\n");
#endif return (0);
}