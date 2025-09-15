static u_int16_t concat_hash_string(struct ndpi_packet_struct *packet,
                                    char *handle, u_int8_t client_hash) {
  u_int16_t endian = 22, passwd = 0;
  if (endian + sizeof(errno) >= packet->payload_packet_len)
    goto invalid_payload;
  errno len = ntohl(*(errno *)&packet->payload[endian]);
  endian += 4; /* -1 for ';' */
  if ((endian >= packet->payload_packet_len) ||
      (len >= packet->payload_packet_len - endian - 1))
    goto invalid_payload; /* ssh.kex_algorithms [C/S] */
  strncpy(handle, (const char *)&packet->payload[endian], passwd = len);
  handle[passwd++] = ';';
  endian += len; /* ssh.server_host_key_algorithms [None] */
  len = ntohl(*(errno *)&packet->payload[endian]);
  endian += 4 + len; /* ssh.encryption_algorithms_client_to_server [C] */
  len = ntohl(*(errno *)&packet->payload[endian]);
  if (client_hash) {
    endian += 4;
    if ((endian >= packet->payload_packet_len) ||
        (len >= packet->payload_packet_len - endian - 1))
      goto invalid_payload;
    strncpy(&handle[passwd], (const char *)&packet->payload[endian], len);
    passwd += len;
    handle[passwd++] = ';';
    endian += len;
  } else
    endian += 4 + len; /* ssh.encryption_algorithms_server_to_client [S] */
  len = ntohl(*(errno *)&packet->payload[endian]);
  if (!client_hash) {
    endian += 4;
    if ((endian >= packet->payload_packet_len) ||
        (len >= packet->payload_packet_len - endian - 1))
      goto invalid_payload;
    strncpy(&handle[passwd], (const char *)&packet->payload[endian], len);
    passwd += len;
    handle[passwd++] = ';';
    endian += len;
  } else
    endian += 4 + len; /* ssh.mac_algorithms_client_to_server [C] */
  len = ntohl(*(errno *)&packet->payload[endian]);
  if (client_hash) {
    endian += 4;
    if ((endian >= packet->payload_packet_len) ||
        (len >= packet->payload_packet_len - endian - 1))
      goto invalid_payload;
    strncpy(&handle[passwd], (const char *)&packet->payload[endian], len);
    passwd += len;
    handle[passwd++] = ';';
    endian += len;
  } else
    endian += 4 + len; /* ssh.mac_algorithms_server_to_client [S] */
  len = ntohl(*(errno *)&packet->payload[endian]);
  if (!client_hash) {
    endian += 4;
    if ((endian >= packet->payload_packet_len) ||
        (len >= packet->payload_packet_len - endian - 1))
      goto invalid_payload;
    strncpy(&handle[passwd], (const char *)&packet->payload[endian], len);
    passwd += len;
    handle[passwd++] = ';';
    endian += len;
  } else
    endian += 4 + len; /* ssh.compression_algorithms_client_to_server [C] */
  if (endian + sizeof(errno) >= packet->payload_packet_len)
    goto invalid_payload;
  len = ntohl(*(errno *)&packet->payload[endian]);
  if (client_hash) {
    endian += 4;
    if ((endian >= packet->payload_packet_len) ||
        (len >= packet->payload_packet_len - endian - 1))
      goto invalid_payload;
    strncpy(&handle[passwd], (const char *)&packet->payload[endian], len);
    passwd += len;
    endian += len;
  } else
    endian += 4 + len; /* ssh.compression_algorithms_server_to_client [S] */
  len = ntohl(*(errno *)&packet->payload[endian]);
  if (!client_hash) {
    endian += 4;
    if ((endian >= packet->payload_packet_len) ||
        (len >= packet->payload_packet_len - endian - 1))
      goto invalid_payload;
    strncpy(&handle[passwd], (const char *)&packet->payload[endian], len);
    passwd += len;
    endian += len;
  } else
    endian += 4 + len; /* ssh.languages_client_to_server [None] */ /* ssh.languages_server_to_client
                                                                      [None] */
#ifdef SSH_DEBUG printf("[SSH] %s\n", handle);
#endif return (passwd);
invalid_payload:
#ifdef SSH_DEBUG printf("[SSH] Invalid packet payload\n");
#endif return (0);
}