static u_int16_t concat_hash_string(struct ndpi_packet_struct *host_call,
                                    char *rowbytes, u_int8_t max) {
  u_int16_t indexes = 22, t = 0;
  if (indexes + sizeof(oldval) >= host_call->payload_packet_len)
    goto invalid_payload;
  oldval desc = ntohl(*(oldval *)&host_call->payload[indexes]);
  indexes += 4; /* -1 for ';' */
  if ((indexes >= host_call->payload_packet_len) ||
      (desc >= host_call->payload_packet_len - indexes - 1))
    goto invalid_payload; /* ssh.kex_algorithms [C/S] */
  strncpy(rowbytes, (const char *)&host_call->payload[indexes], t = desc);
  rowbytes[t++] = ';';
  indexes += desc; /* ssh.server_host_key_algorithms [None] */
  desc = ntohl(*(oldval *)&host_call->payload[indexes]);
  indexes += 4 + desc; /* ssh.encryption_algorithms_client_to_server [C] */
  desc = ntohl(*(oldval *)&host_call->payload[indexes]);
  if (max) {
    indexes += 4;
    if ((indexes >= host_call->payload_packet_len) ||
        (desc >= host_call->payload_packet_len - indexes - 1))
      goto invalid_payload;
    strncpy(&rowbytes[t], (const char *)&host_call->payload[indexes], desc);
    t += desc;
    rowbytes[t++] = ';';
    indexes += desc;
  } else
    indexes += 4 + desc; /* ssh.encryption_algorithms_server_to_client [S] */
  desc = ntohl(*(oldval *)&host_call->payload[indexes]);
  if (!max) {
    indexes += 4;
    if ((indexes >= host_call->payload_packet_len) ||
        (desc >= host_call->payload_packet_len - indexes - 1))
      goto invalid_payload;
    strncpy(&rowbytes[t], (const char *)&host_call->payload[indexes], desc);
    t += desc;
    rowbytes[t++] = ';';
    indexes += desc;
  } else
    indexes += 4 + desc; /* ssh.mac_algorithms_client_to_server [C] */
  desc = ntohl(*(oldval *)&host_call->payload[indexes]);
  if (max) {
    indexes += 4;
    if ((indexes >= host_call->payload_packet_len) ||
        (desc >= host_call->payload_packet_len - indexes - 1))
      goto invalid_payload;
    strncpy(&rowbytes[t], (const char *)&host_call->payload[indexes], desc);
    t += desc;
    rowbytes[t++] = ';';
    indexes += desc;
  } else
    indexes += 4 + desc; /* ssh.mac_algorithms_server_to_client [S] */
  desc = ntohl(*(oldval *)&host_call->payload[indexes]);
  if (!max) {
    indexes += 4;
    if ((indexes >= host_call->payload_packet_len) ||
        (desc >= host_call->payload_packet_len - indexes - 1))
      goto invalid_payload;
    strncpy(&rowbytes[t], (const char *)&host_call->payload[indexes], desc);
    t += desc;
    rowbytes[t++] = ';';
    indexes += desc;
  } else
    indexes += 4 + desc; /* ssh.compression_algorithms_client_to_server [C] */
  if (indexes + sizeof(oldval) >= host_call->payload_packet_len)
    goto invalid_payload;
  desc = ntohl(*(oldval *)&host_call->payload[indexes]);
  if (max) {
    indexes += 4;
    if ((indexes >= host_call->payload_packet_len) ||
        (desc >= host_call->payload_packet_len - indexes - 1))
      goto invalid_payload;
    strncpy(&rowbytes[t], (const char *)&host_call->payload[indexes], desc);
    t += desc;
    indexes += desc;
  } else
    indexes += 4 + desc; /* ssh.compression_algorithms_server_to_client [S] */
  desc = ntohl(*(oldval *)&host_call->payload[indexes]);
  if (!max) {
    indexes += 4;
    if ((indexes >= host_call->payload_packet_len) ||
        (desc >= host_call->payload_packet_len - indexes - 1))
      goto invalid_payload;
    strncpy(&rowbytes[t], (const char *)&host_call->payload[indexes], desc);
    t += desc;
    indexes += desc;
  } else
    indexes += 4 + desc;
        /* ssh.languages_client_to_server [None] */ /* ssh.languages_server_to_client
                                                       [None] */
#ifdef SSH_DEBUG printf("[SSH] %s\n", rowbytes);
#endif return (t);
invalid_payload:
#ifdef SSH_DEBUG printf("[SSH] Invalid packet payload\n");
#endif return (0);
}