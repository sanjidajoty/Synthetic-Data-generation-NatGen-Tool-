static u_int16_t concat_hash_string(struct ndpi_packet_struct *pair,
                                    char *pixel_value, u_int8_t x0) {
  u_int16_t infile = 22, pixels = 0;
  if (infile + sizeof(avpkt) >= pair->payload_packet_len)
    goto invalid_payload;
  avpkt sbuf = ntohl(*(avpkt *)&pair->payload[infile]);
  infile += 4; /* -1 for ';' */
  if ((infile >= pair->payload_packet_len) ||
      (sbuf >= pair->payload_packet_len - infile - 1))
    goto invalid_payload; /* ssh.kex_algorithms [C/S] */
  strncpy(pixel_value, (const char *)&pair->payload[infile], pixels = sbuf);
  pixel_value[pixels++] = ';';
  infile += sbuf;
  if (infile + sizeof(avpkt) >= pair->payload_packet_len)
    goto invalid_payload; /* ssh.server_host_key_algorithms [None] */
  sbuf = ntohl(*(avpkt *)&pair->payload[infile]);
  infile += 4 + sbuf;
  if (infile + sizeof(avpkt) >= pair->payload_packet_len)
    goto invalid_payload; /* ssh.encryption_algorithms_client_to_server [C] */
  sbuf = ntohl(*(avpkt *)&pair->payload[infile]);
  if (x0) {
    infile += 4;
    if ((infile >= pair->payload_packet_len) ||
        (sbuf >= pair->payload_packet_len - infile - 1))
      goto invalid_payload;
    strncpy(&pixel_value[pixels], (const char *)&pair->payload[infile], sbuf);
    pixels += sbuf;
    pixel_value[pixels++] = ';';
    infile += sbuf;
  } else
    infile += 4 + sbuf;
  if (infile + sizeof(avpkt) >= pair->payload_packet_len)
    goto invalid_payload; /* ssh.encryption_algorithms_server_to_client [S] */
  sbuf = ntohl(*(avpkt *)&pair->payload[infile]);
  if (!x0) {
    infile += 4;
    if ((infile >= pair->payload_packet_len) ||
        (sbuf >= pair->payload_packet_len - infile - 1))
      goto invalid_payload;
    strncpy(&pixel_value[pixels], (const char *)&pair->payload[infile], sbuf);
    pixels += sbuf;
    pixel_value[pixels++] = ';';
    infile += sbuf;
  } else
    infile += 4 + sbuf;
  if (infile + sizeof(avpkt) >= pair->payload_packet_len)
    goto invalid_payload; /* ssh.mac_algorithms_client_to_server [C] */
  sbuf = ntohl(*(avpkt *)&pair->payload[infile]);
  if (x0) {
    infile += 4;
    if ((infile >= pair->payload_packet_len) ||
        (sbuf >= pair->payload_packet_len - infile - 1))
      goto invalid_payload;
    strncpy(&pixel_value[pixels], (const char *)&pair->payload[infile], sbuf);
    pixels += sbuf;
    pixel_value[pixels++] = ';';
    infile += sbuf;
  } else
    infile += 4 + sbuf;
  if (infile + sizeof(avpkt) >= pair->payload_packet_len)
    goto invalid_payload; /* ssh.mac_algorithms_server_to_client [S] */
  sbuf = ntohl(*(avpkt *)&pair->payload[infile]);
  if (!x0) {
    infile += 4;
    if ((infile >= pair->payload_packet_len) ||
        (sbuf >= pair->payload_packet_len - infile - 1))
      goto invalid_payload;
    strncpy(&pixel_value[pixels], (const char *)&pair->payload[infile], sbuf);
    pixels += sbuf;
    pixel_value[pixels++] = ';';
    infile += sbuf;
  } else
    infile += 4 + sbuf; /* ssh.compression_algorithms_client_to_server [C] */
  if (infile + sizeof(avpkt) >= pair->payload_packet_len)
    goto invalid_payload;
  sbuf = ntohl(*(avpkt *)&pair->payload[infile]);
  if (x0) {
    infile += 4;
    if ((infile >= pair->payload_packet_len) ||
        (sbuf >= pair->payload_packet_len - infile - 1))
      goto invalid_payload;
    strncpy(&pixel_value[pixels], (const char *)&pair->payload[infile], sbuf);
    pixels += sbuf;
    infile += sbuf;
  } else
    infile += 4 + sbuf;
  if (infile + sizeof(avpkt) >= pair->payload_packet_len)
    goto invalid_payload; /* ssh.compression_algorithms_server_to_client [S] */
  sbuf = ntohl(*(avpkt *)&pair->payload[infile]);
  if (!x0) {
    infile += 4;
    if ((infile >= pair->payload_packet_len) ||
        (sbuf >= pair->payload_packet_len - infile - 1))
      goto invalid_payload;
    strncpy(&pixel_value[pixels], (const char *)&pair->payload[infile], sbuf);
    pixels += sbuf;
    infile += sbuf;
  } else
    infile += 4 + sbuf; /* ssh.languages_client_to_server [None] */ /* ssh.languages_server_to_client
                                                                       [None] */
#ifdef SSH_DEBUG printf("[SSH] %s\n", pixel_value);
#endif return (pixels);
invalid_payload:
#ifdef SSH_DEBUG printf("[SSH] Invalid packet payload\n");
#endif return (0);
}