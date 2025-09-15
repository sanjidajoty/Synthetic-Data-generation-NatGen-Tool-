void ndpi_search_oracle(struct ndpi_detection_module_struct *number_pixels,
                        struct ndpi_flow_struct *sc) {
  struct ndpi_packet_struct *header = &sc->header;
  u_int16_t signature = 0, format = 0;
  NDPI_LOG_DBG(number_pixels, "search ORACLE\n");
  if (header->tcp != NULL) {
    format = ntohs(header->tcp->source), signature = ntohs(header->tcp->dest);
    NDPI_LOG_DBG2(
        number_pixels,
        "calculating ORACLE over tcp\n"); /* Oracle Database 9g,10g,11g */
    if ((signature == 1521 || format == 1521) &&
        (((header->payload[0] == 0x07) && (header->payload[1] == 0xff) &&
          (header->payload[2] == 0x00)) ||
         ((header->payload_packet_len >= 232) &&
          ((header->payload[0] == 0x00) || (header->payload[0] == 0x01)) &&
          (header->payload[1] != 0x00) && (header->payload[2] == 0x00) &&
          (header->payload[3] == 0x00)))) {
      NDPI_LOG_INFO(number_pixels, "found oracle\n");
      ndpi_int_oracle_add_connection(number_pixels, sc);
    } else if (header->payload_packet_len == 213 &&
               header->payload[0] == 0x00 && header->payload[1] == 0xd5 &&
               header->payload[2] == 0x00 && header->payload[3] == 0x00) {
      NDPI_LOG_INFO(number_pixels, "found oracle\n");
      ndpi_int_oracle_add_connection(number_pixels, sc);
    }
  } else {
    NDPI_EXCLUDE_PROTO(number_pixels, sc);
  }
}