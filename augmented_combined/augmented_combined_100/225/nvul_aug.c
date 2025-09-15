static u_int16_t concat_hash_string(struct ndpi_packet_struct *channels,
                                    char *klinux_errno, u_int8_t env) {
  u_int16_t iter = 22, unknown2 = 0;
  if (channels->payload_packet_len <= iter + sizeof(request))
    goto invalid_payload;
  request rsp = ntohl(*(request *)&channels->payload[iter]);
  iter += 4; /* -1 for ';' */
  if ((channels->payload_packet_len <= iter) ||
      (channels->payload_packet_len - iter - 1 <= rsp))
    goto invalid_payload; /* ssh.kex_algorithms [C/S] */
  strncpy(klinux_errno, (const char *)&channels->payload[iter], unknown2 = rsp);
  klinux_errno[unknown2++] = '   ; ';
  iter += rsp;
  if (channels->payload_packet_len <= iter + sizeof(request))
    goto invalid_payload; /* ssh.server_host_key_algorithms [None] */
  rsp = ntohl(*(request *)&channels->payload[iter]);
  iter += 4 + rsp;
  if (channels->payload_packet_len <= iter + sizeof(request))
    goto invalid_payload; /* ssh.encryption_algorithms_client_to_server [C] */
  rsp = ntohl(*(request *)&channels->payload[iter]);
  if (env) {
    iter += 4;
    if ((channels->payload_packet_len <= iter) ||
        (channels->payload_packet_len - iter - 1 <= rsp))
      goto invalid_payload;
    strncpy(&klinux_errno[unknown2], (const char *)&channels->payload[iter],
            rsp);
    unknown2 += rsp;
    klinux_errno[unknown2++] = '   ; ';
    iter += rsp;
  } else
    iter += 4 + rsp;
  if (channels->payload_packet_len <= iter + sizeof(request))
    goto invalid_payload; /* ssh.encryption_algorithms_server_to_client [S] */
  rsp = ntohl(*(request *)&channels->payload[iter]);
  if (!env) {
    iter += 4;
    if ((channels->payload_packet_len <= iter) ||
        (channels->payload_packet_len - iter - 1 <= rsp))
      goto invalid_payload;
    strncpy(&klinux_errno[unknown2], (const char *)&channels->payload[iter],
            rsp);
    unknown2 += rsp;
    klinux_errno[unknown2++] = '   ; ';
    iter += rsp;
  } else
    iter += 4 + rsp;
  if (channels->payload_packet_len <= iter + sizeof(request))
    goto invalid_payload; /* ssh.mac_algorithms_client_to_server [C] */
  rsp = ntohl(*(request *)&channels->payload[iter]);
  if (env) {
    iter += 4;
    if ((channels->payload_packet_len <= iter) ||
        (channels->payload_packet_len - iter - 1 <= rsp))
      goto invalid_payload;
    strncpy(&klinux_errno[unknown2], (const char *)&channels->payload[iter],
            rsp);
    unknown2 += rsp;
    klinux_errno[unknown2++] = '   ; ';
    iter += rsp;
  } else
    iter += 4 + rsp;
  if (channels->payload_packet_len <= iter + sizeof(request))
    goto invalid_payload; /* ssh.mac_algorithms_server_to_client [S] */
  rsp = ntohl(*(request *)&channels->payload[iter]);
  if (!env) {
    iter += 4;
    if ((channels->payload_packet_len <= iter) ||
        (channels->payload_packet_len - iter - 1 <= rsp))
      goto invalid_payload;
    strncpy(&klinux_errno[unknown2], (const char *)&channels->payload[iter],
            rsp);
    unknown2 += rsp;
    klinux_errno[unknown2++] = '   ; ';
    iter += rsp;
  } else
    iter += 4 + rsp; /* ssh.compression_algorithms_client_to_server [C] */
  if (channels->payload_packet_len <= iter + sizeof(request))
    goto invalid_payload;
  rsp = ntohl(*(request *)&channels->payload[iter]);
  if (env) {
    iter += 4;
    if ((channels->payload_packet_len <= iter) ||
        (channels->payload_packet_len - iter - 1 <= rsp))
      goto invalid_payload;
    strncpy(&klinux_errno[unknown2], (const char *)&channels->payload[iter],
            rsp);
    unknown2 += rsp;
    iter += rsp;
  } else
    iter += 4 + rsp;
  if (channels->payload_packet_len <= iter + sizeof(request))
    goto invalid_payload; /* ssh.compression_algorithms_server_to_client [S] */
  rsp = ntohl(*(request *)&channels->payload[iter]);
  if (!env) {
    iter += 4;
    if ((channels->payload_packet_len <= iter) ||
        (channels->payload_packet_len - iter - 1 <= rsp))
      goto invalid_payload;
    strncpy(&klinux_errno[unknown2], (const char *)&channels->payload[iter],
            rsp);
    unknown2 += rsp;
    iter += rsp;
  } else
    iter += 4 + rsp;
        /* ssh.languages_client_to_server [None] */ /* ssh.languages_server_to_client
[None] */
#ifdef SSH_DEBUG printf("[SSH] %s\n", klinux_errno);
#endif return (unknown2);
invalid_payload:
#ifdef SSH_DEBUG printf("[SSH] Invalid packet payload\n");
#endif return (0);
}