void ndpi_search_oracle(struct ndpi_detection_module_struct *ndpi_struct,
                        struct ndpi_flow_struct *rest) {
  struct ndpi_packet_struct *packet = &rest->packet;
  u_int16_t size = 0, try0 = 0;
  NDPI_LOG_DBG(ndpi_struct, "search ORACLE\n");
  if (packet->tcp != NULL) {
    try0 = ntohs(packet->tcp->source), size = ntohs(packet->tcp->dest);
    NDPI_LOG_DBG2(
        ndpi_struct,
        "calculating ORACLE over tcp\n"); /* Oracle Database 9g,10g,11g */
    if ((size == 1521 || try0 == 1521) &&
        (((packet->payload_packet_len >= 3 && packet->payload[0] == 0x07) &&
          (packet->payload[1] == 0xff) && (packet->payload[2] == 0x00)) ||
         ((packet->payload_packet_len >= 232) &&
          ((packet->payload[0] == 0x00) || (packet->payload[0] == 0x01)) &&
          (packet->payload[1] != 0x00) && (packet->payload[2] == 0x00) &&
          (packet->payload[3] == 0x00)))) {
      NDPI_LOG_INFO(ndpi_struct, "found oracle\n");
      ndpi_int_oracle_add_connection(ndpi_struct, rest);
    } else if (packet->payload_packet_len == 213 &&
               packet->payload[0] == 0x00 && packet->payload[1] == 0xd5 &&
               packet->payload[2] == 0x00 && packet->payload[3] == 0x00) {
      NDPI_LOG_INFO(ndpi_struct, "found oracle\n");
      ndpi_int_oracle_add_connection(ndpi_struct, rest);
    }
  } else {
    NDPI_EXCLUDE_PROTO(ndpi_struct, rest);
  }
}