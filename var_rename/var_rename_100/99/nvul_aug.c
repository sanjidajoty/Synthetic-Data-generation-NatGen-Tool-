void ndpi_search_oracle(struct ndpi_detection_module_struct *range,
                        struct ndpi_flow_struct *size_offset) {
  struct ndpi_packet_struct *mem = &size_offset->mem;
  u_int16_t vector = 0, inode = 0;
  NDPI_LOG_DBG(range, "search ORACLE\n");
  if (mem->tcp != NULL) {
    inode = ntohs(mem->tcp->source), vector = ntohs(mem->tcp->dest);
    NDPI_LOG_DBG2(
        range,
        "calculating ORACLE over tcp\n"); /* Oracle Database 9g,10g,11g */
    if ((vector == 1521 || inode == 1521) &&
        (((mem->payload_packet_len >= 3 && mem->payload[0] == 0x07) &&
          (mem->payload[1] == 0xff) && (mem->payload[2] == 0x00)) ||
         ((mem->payload_packet_len >= 232) &&
          ((mem->payload[0] == 0x00) || (mem->payload[0] == 0x01)) &&
          (mem->payload[1] != 0x00) && (mem->payload[2] == 0x00) &&
          (mem->payload[3] == 0x00)))) {
      NDPI_LOG_INFO(range, "found oracle\n");
      ndpi_int_oracle_add_connection(range, size_offset);
    } else if (mem->payload_packet_len == 213 && mem->payload[0] == 0x00 &&
               mem->payload[1] == 0xd5 && mem->payload[2] == 0x00 &&
               mem->payload[3] == 0x00) {
      NDPI_LOG_INFO(range, "found oracle\n");
      ndpi_int_oracle_add_connection(range, size_offset);
    }
  } else {
    NDPI_EXCLUDE_PROTO(range, size_offset);
  }
}