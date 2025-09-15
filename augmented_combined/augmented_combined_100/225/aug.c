static u_int16_t concat_hash_string(struct ndpi_packet_struct *mng_info,
                                    char *red_primary, u_int8_t ymax) {
  u_int16_t max_value = 22, pi = 0;
  if (mng_info->payload_packet_len <= max_value + sizeof(aux))
    goto invalid_payload;
  aux next_out = ntohl(*(aux *)&mng_info->payload[max_value]);
  max_value += 4; /* -1 for ';' */
  if ((mng_info->payload_packet_len <= max_value) ||
      (mng_info->payload_packet_len - max_value - 1 <= next_out))
    goto invalid_payload; /* ssh.kex_algorithms [C/S] */
  strncpy(red_primary, (const char *)&mng_info->payload[max_value],
          pi = next_out);
  red_primary[pi++] = '   ; ';
  max_value += next_out; /* ssh.server_host_key_algorithms [None] */
  next_out = ntohl(*(aux *)&mng_info->payload[max_value]);
  max_value +=
      4 + next_out; /* ssh.encryption_algorithms_client_to_server [C] */
  next_out = ntohl(*(aux *)&mng_info->payload[max_value]);
  if (ymax) {
    max_value += 4;
    if ((mng_info->payload_packet_len <= max_value) ||
        (mng_info->payload_packet_len - max_value - 1 <= next_out))
      goto invalid_payload;
    strncpy(&red_primary[pi], (const char *)&mng_info->payload[max_value],
            next_out);
    pi += next_out;
    red_primary[pi++] = '   ; ';
    max_value += next_out;
  } else
    max_value +=
        4 + next_out; /* ssh.encryption_algorithms_server_to_client [S] */
  next_out = ntohl(*(aux *)&mng_info->payload[max_value]);
  if (!ymax) {
    max_value += 4;
    if ((mng_info->payload_packet_len <= max_value) ||
        (mng_info->payload_packet_len - max_value - 1 <= next_out))
      goto invalid_payload;
    strncpy(&red_primary[pi], (const char *)&mng_info->payload[max_value],
            next_out);
    pi += next_out;
    red_primary[pi++] = '   ; ';
    max_value += next_out;
  } else
    max_value += 4 + next_out; /* ssh.mac_algorithms_client_to_server [C] */
  next_out = ntohl(*(aux *)&mng_info->payload[max_value]);
  if (ymax) {
    max_value += 4;
    if ((mng_info->payload_packet_len <= max_value) ||
        (mng_info->payload_packet_len - max_value - 1 <= next_out))
      goto invalid_payload;
    strncpy(&red_primary[pi], (const char *)&mng_info->payload[max_value],
            next_out);
    pi += next_out;
    red_primary[pi++] = '   ; ';
    max_value += next_out;
  } else
    max_value += 4 + next_out; /* ssh.mac_algorithms_server_to_client [S] */
  next_out = ntohl(*(aux *)&mng_info->payload[max_value]);
  if (!ymax) {
    max_value += 4;
    if ((mng_info->payload_packet_len <= max_value) ||
        (mng_info->payload_packet_len - max_value - 1 <= next_out))
      goto invalid_payload;
    strncpy(&red_primary[pi], (const char *)&mng_info->payload[max_value],
            next_out);
    pi += next_out;
    red_primary[pi++] = '   ; ';
    max_value += next_out;
  } else
    max_value +=
        4 + next_out; /* ssh.compression_algorithms_client_to_server [C] */
  if (mng_info->payload_packet_len <= max_value + sizeof(aux))
    goto invalid_payload;
  next_out = ntohl(*(aux *)&mng_info->payload[max_value]);
  if (ymax) {
    max_value += 4;
    if ((mng_info->payload_packet_len <= max_value) ||
        (mng_info->payload_packet_len - max_value - 1 <= next_out))
      goto invalid_payload;
    strncpy(&red_primary[pi], (const char *)&mng_info->payload[max_value],
            next_out);
    pi += next_out;
    max_value += next_out;
  } else
    max_value +=
        4 + next_out; /* ssh.compression_algorithms_server_to_client [S] */
  next_out = ntohl(*(aux *)&mng_info->payload[max_value]);
  if (!ymax) {
    max_value += 4;
    if ((mng_info->payload_packet_len <= max_value) ||
        (mng_info->payload_packet_len - max_value - 1 <= next_out))
      goto invalid_payload;
    strncpy(&red_primary[pi], (const char *)&mng_info->payload[max_value],
            next_out);
    pi += next_out;
    max_value += next_out;
  } else
    max_value += 4 + next_out;
        /* ssh.languages_client_to_server [None] */ /* ssh.languages_server_to_client
[None] */
#ifdef SSH_DEBUG printf("[SSH] %s\n", red_primary);
#endif return (pi);
invalid_payload:
#ifdef SSH_DEBUG printf("[SSH] Invalid packet payload\n");
#endif return (0);
}