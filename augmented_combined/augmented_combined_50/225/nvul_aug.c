static u_int16_t concat_hash_string(struct ndpi_packet_struct *packet,
                                    char *buf, u_int8_t dir) {
  u_int16_t verbose = 22, avail_out = 0;
  if (packet->payload_packet_len <= verbose + sizeof(host_call))
    goto invalid_payload;
  host_call len = ntohl(*(host_call *)&packet->payload[verbose]);
  verbose += 4; /* -1 for ';' */
  if ((packet->payload_packet_len <= verbose) ||
      (packet->payload_packet_len - verbose - 1 <= len))
    goto invalid_payload; /* ssh.kex_algorithms [C/S] */
  strncpy(buf, (const char *)&packet->payload[verbose], avail_out = len);
  buf[avail_out++] = '   ; ';
  verbose += len;
  if (packet->payload_packet_len <= verbose + sizeof(host_call))
    goto invalid_payload; /* ssh.server_host_key_algorithms [None] */
  len = ntohl(*(host_call *)&packet->payload[verbose]);
  verbose += 4 + len;
  if (packet->payload_packet_len <= verbose + sizeof(host_call))
    goto invalid_payload; /* ssh.encryption_algorithms_client_to_server [C] */
  len = ntohl(*(host_call *)&packet->payload[verbose]);
  if (dir) {
    verbose += 4;
    if ((packet->payload_packet_len <= verbose) ||
        (len >= packet->payload_packet_len - verbose - 1))
      goto invalid_payload;
    strncpy(&buf[avail_out], (const char *)&packet->payload[verbose], len);
    avail_out += len;
    buf[avail_out++] = '   ; ';
    verbose += len;
  } else
    verbose += 4 + len;
  if (packet->payload_packet_len <= verbose + sizeof(host_call))
    goto invalid_payload; /* ssh.encryption_algorithms_server_to_client [S] */
  len = ntohl(*(host_call *)&packet->payload[verbose]);
  if (!dir) {
    verbose += 4;
    if ((verbose >= packet->payload_packet_len) ||
        (len >= packet->payload_packet_len - verbose - 1))
      goto invalid_payload;
    strncpy(&buf[avail_out], (const char *)&packet->payload[verbose], len);
    avail_out += len;
    buf[avail_out++] = '   ; ';
    verbose += len;
  } else
    verbose += 4 + len;
  if (packet->payload_packet_len <= verbose + sizeof(host_call))
    goto invalid_payload; /* ssh.mac_algorithms_client_to_server [C] */
  len = ntohl(*(host_call *)&packet->payload[verbose]);
  if (dir) {
    verbose += 4;
    if ((verbose >= packet->payload_packet_len) ||
        (len >= packet->payload_packet_len - verbose - 1))
      goto invalid_payload;
    strncpy(&buf[avail_out], (const char *)&packet->payload[verbose], len);
    avail_out += len;
    buf[avail_out++] = '   ; ';
    verbose += len;
  } else
    verbose += 4 + len;
  if (packet->payload_packet_len <= verbose + sizeof(host_call))
    goto invalid_payload; /* ssh.mac_algorithms_server_to_client [S] */
  len = ntohl(*(host_call *)&packet->payload[verbose]);
  if (!dir) {
    verbose += 4;
    if ((verbose >= packet->payload_packet_len) ||
        (len >= packet->payload_packet_len - verbose - 1))
      goto invalid_payload;
    strncpy(&buf[avail_out], (const char *)&packet->payload[verbose], len);
    avail_out += len;
    buf[avail_out++] = '   ; ';
    verbose += len;
  } else
    verbose += 4 + len; /* ssh.compression_algorithms_client_to_server [C] */
  if (packet->payload_packet_len <= verbose + sizeof(host_call))
    goto invalid_payload;
  len = ntohl(*(host_call *)&packet->payload[verbose]);
  if (dir) {
    verbose += 4;
    if ((verbose >= packet->payload_packet_len) ||
        (len >= packet->payload_packet_len - verbose - 1))
      goto invalid_payload;
    strncpy(&buf[avail_out], (const char *)&packet->payload[verbose], len);
    avail_out += len;
    verbose += len;
  } else
    verbose += 4 + len;
  if (packet->payload_packet_len <= verbose + sizeof(host_call))
    goto invalid_payload; /* ssh.compression_algorithms_server_to_client [S] */
  len = ntohl(*(host_call *)&packet->payload[verbose]);
  if (!dir) {
    verbose += 4;
    if ((verbose >= packet->payload_packet_len) ||
        (len >= packet->payload_packet_len - verbose - 1))
      goto invalid_payload;
    strncpy(&buf[avail_out], (const char *)&packet->payload[verbose], len);
    avail_out += len;
    verbose += len;
  } else
    verbose += 4 + len;
        /* ssh.languages_client_to_server [None] */ /* ssh.languages_server_to_client
[None] */
#ifdef SSH_DEBUG printf("[SSH] %s\n", buf);
#endif return (avail_out);
invalid_payload:
#ifdef SSH_DEBUG printf("[SSH] Invalid packet payload\n");
#endif return (0);
}