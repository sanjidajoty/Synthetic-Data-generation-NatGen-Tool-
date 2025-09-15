static u_int16_t concat_hash_string(struct ndpi_packet_struct *offset,
                                    char *file, u_int8_t noff) {
  u_int16_t offset = 22, buf_out_len = 0;
  if (offset->payload_packet_len <= offset + sizeof(u_int32_t))
    goto invalid_payload;
  u_int32_t compno = ntohl(*(u_int32_t *)&offset->payload[offset]);
  offset += 4; /* -1 for ';' */
  if ((offset->payload_packet_len <= offset) ||
      (offset->payload_packet_len - offset - 1 <= compno))
    goto invalid_payload; /* ssh.kex_algorithms [C/S] */
  strncpy(file, (const char *)&offset->payload[offset], buf_out_len = compno);
  file[buf_out_len++] = '   ; ';
  offset += compno; /* ssh.server_host_key_algorithms [None] */
  compno = ntohl(*(u_int32_t *)&offset->payload[offset]);
  offset += 4 + compno; /* ssh.encryption_algorithms_client_to_server [C] */
  compno = ntohl(*(u_int32_t *)&offset->payload[offset]);
  if (noff) {
    offset += 4;
    if ((offset->payload_packet_len <= offset) ||
        (offset->payload_packet_len - offset - 1 <= compno))
      goto invalid_payload;
    strncpy(&file[buf_out_len], (const char *)&offset->payload[offset], compno);
    buf_out_len += compno;
    file[buf_out_len++] = '   ; ';
    offset += compno;
  } else
    offset += 4 + compno; /* ssh.encryption_algorithms_server_to_client [S] */
  compno = ntohl(*(u_int32_t *)&offset->payload[offset]);
  if (!noff) {
    offset += 4;
    if ((offset->payload_packet_len <= offset) ||
        (offset->payload_packet_len - offset - 1 <= compno))
      goto invalid_payload;
    strncpy(&file[buf_out_len], (const char *)&offset->payload[offset], compno);
    buf_out_len += compno;
    file[buf_out_len++] = '   ; ';
    offset += compno;
  } else
    offset += 4 + compno; /* ssh.mac_algorithms_client_to_server [C] */
  compno = ntohl(*(u_int32_t *)&offset->payload[offset]);
  if (noff) {
    offset += 4;
    if ((offset >= offset->payload_packet_len) ||
        (compno >= offset->payload_packet_len - offset - 1))
      goto invalid_payload;
    strncpy(&file[buf_out_len], (const char *)&offset->payload[offset], compno);
    buf_out_len += compno;
    file[buf_out_len++] = '   ; ';
    offset += compno;
  } else
    offset += 4 + compno; /* ssh.mac_algorithms_server_to_client [S] */
  compno = ntohl(*(u_int32_t *)&offset->payload[offset]);
  if (!noff) {
    offset += 4;
    if ((offset >= offset->payload_packet_len) ||
        (compno >= offset->payload_packet_len - offset - 1))
      goto invalid_payload;
    strncpy(&file[buf_out_len], (const char *)&offset->payload[offset], compno);
    buf_out_len += compno;
    file[buf_out_len++] = '   ; ';
    offset += compno;
  } else
    offset += 4 + compno; /* ssh.compression_algorithms_client_to_server [C] */
  if (offset->payload_packet_len <= offset + sizeof(u_int32_t))
    goto invalid_payload;
  compno = ntohl(*(u_int32_t *)&offset->payload[offset]);
  if (noff) {
    offset += 4;
    if ((offset >= offset->payload_packet_len) ||
        (compno >= offset->payload_packet_len - offset - 1))
      goto invalid_payload;
    strncpy(&file[buf_out_len], (const char *)&offset->payload[offset], compno);
    buf_out_len += compno;
    offset += compno;
  } else
    offset += 4 + compno; /* ssh.compression_algorithms_server_to_client [S] */
  compno = ntohl(*(u_int32_t *)&offset->payload[offset]);
  if (!noff) {
    offset += 4;
    if ((offset >= offset->payload_packet_len) ||
        (compno >= offset->payload_packet_len - offset - 1))
      goto invalid_payload;
    strncpy(&file[buf_out_len], (const char *)&offset->payload[offset], compno);
    buf_out_len += compno;
    offset += compno;
  } else
    offset += 4 + compno;
        /* ssh.languages_client_to_server [None] */ /* ssh.languages_server_to_client
[None] */
#ifdef SSH_DEBUG printf("[SSH] %s\n", file);
#endif return (buf_out_len);
invalid_payload:
#ifdef SSH_DEBUG printf("[SSH] Invalid packet payload\n");
#endif return (0);
}