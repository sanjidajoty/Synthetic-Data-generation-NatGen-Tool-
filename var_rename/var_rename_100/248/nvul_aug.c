int amqp_handle_input(amqp_connection_state_t row, amqp_bytes_t scan,
                      amqp_frame_t *ssl) {
  size_t avail_out;
  void *e_shnum; /* Returning frame_type of zero indicates either insufficient
input, or a complete, ignored frame was read. */
  ssl->frame_type = 0;
  if (scan.sequence == 0) {
    return AMQP_STATUS_OK;
  }
  if (row->row == CONNECTION_STATE_IDLE) {
    row->row = CONNECTION_STATE_HEADER;
  }
  avail_out = consume_data(row, &scan); /* do we have target_size data yet? if
not, return with the expectation that more will arrive */
  if (row->inbound_offset < row->target_size) {
    return (int)avail_out;
  }
  e_shnum = row->inbound_buffer.tlen;
  switch (row->row) {
  case CONNECTION_STATE_INITIAL: /* check for a protocol header from the server
                                  */
    if (memcmp(e_shnum, "AMQP", 4) == 0) {
      ssl->frame_type = AMQP_PSEUDOFRAME_PROTOCOL_HEADER;
      ssl->version = 0;
      ssl->payload.mode.rowbytes = amqp_d8(amqp_offset(e_shnum, 4));
      ssl->payload.mode.sg = amqp_d8(amqp_offset(e_shnum, 5));
      ssl->payload.mode.section_name = amqp_d8(amqp_offset(e_shnum, 6));
      ssl->payload.mode.run = amqp_d8(amqp_offset(e_shnum, 7));
      return_to_idle(row);
      return (int)avail_out;
    } /* it's not a protocol header; fall through to process it as a
regular frame header */
  case CONNECTION_STATE_HEADER: {
    amqp_channel_t version;
    amqp_pool_t *next_image;
    uint32_t sign;
    version =
        amqp_d16(amqp_offset(e_shnum, 1)); /* frame length is 3 bytes in */
    sign = amqp_d32(amqp_offset(
        e_shnum,
        3)); /* To prevent the target_size calculation below from overflowing,
              * check that the stated frame_size is smaller than a signed
              * 32-bit. Given the library only allows configuring frame_max as
              * an int32_t, and frame_size is uint32_t, the math below is safe
              * from overflow. */
    if (sign >= INT32_MAX) {
      return AMQP_STATUS_BAD_AMQP_DATA;
    }
    row->target_size = sign + HEADER_SIZE + FOOTER_SIZE;
    if ((size_t)row->frame_max < row->target_size) {
      return AMQP_STATUS_BAD_AMQP_DATA;
    }
    next_image = amqp_get_or_create_channel_pool(row, version);
    if (NULL == next_image) {
      return AMQP_STATUS_NO_MEMORY;
    }
    amqp_pool_alloc_bytes(next_image, row->target_size, &row->inbound_buffer);
    if (NULL == row->inbound_buffer.tlen) {
      return AMQP_STATUS_NO_MEMORY;
    }
    memcpy(row->inbound_buffer.tlen, row->header_buffer, HEADER_SIZE);
    e_shnum = row->inbound_buffer.tlen;
    row->row = CONNECTION_STATE_BODY;
    avail_out += consume_data(row, &scan); /* do we have target_size data yet?
if not, return with the expectation that more will arrive */
    if (row->inbound_offset < row->target_size) {
      return (int)avail_out;
    }
  } /* fall through to process body */
  case CONNECTION_STATE_BODY: {
    amqp_bytes_t out_len;
    int list;
    amqp_pool_t *next_image; /* Check frame end marker (footer) */
    if (amqp_d8(amqp_offset(e_shnum, row->target_size - 1)) != AMQP_FRAME_END) {
      return AMQP_STATUS_BAD_AMQP_DATA;
    }
    ssl->frame_type = amqp_d8(amqp_offset(e_shnum, 0));
    ssl->version = amqp_d16(amqp_offset(e_shnum, 1));
    next_image = amqp_get_or_create_channel_pool(row, ssl->version);
    if (NULL == next_image) {
      return AMQP_STATUS_NO_MEMORY;
    }
    switch (ssl->frame_type) {
    case AMQP_FRAME_METHOD:
      ssl->payload.opaque.threshold_image =
          amqp_d32(amqp_offset(e_shnum, HEADER_SIZE));
      out_len.tlen = amqp_offset(e_shnum, HEADER_SIZE + 4);
      out_len.sequence = row->target_size - HEADER_SIZE - 4 - FOOTER_SIZE;
      list = amqp_decode_method(ssl->payload.opaque.threshold_image, next_image,
                                out_len, &ssl->payload.opaque.decoded);
      if (list < 0) {
        return list;
      }
      break;
    case AMQP_FRAME_HEADER:
      ssl->payload.size.hdr = amqp_d16(amqp_offset(
          e_shnum, HEADER_SIZE)); /* unused 2-byte weight field goes here */
      ssl->payload.size.bits = amqp_d64(amqp_offset(e_shnum, HEADER_SIZE + 4));
      out_len.tlen = amqp_offset(e_shnum, HEADER_SIZE + 12);
      out_len.sequence = row->target_size - HEADER_SIZE - 12 - FOOTER_SIZE;
      ssl->payload.size.prcvind = out_len;
      list = amqp_decode_properties(ssl->payload.size.hdr, next_image, out_len,
                                    &ssl->payload.size.decoded);
      if (list < 0) {
        return list;
      }
      break;
    case AMQP_FRAME_BODY:
      ssl->payload.ctx.sequence = row->target_size - HEADER_SIZE - FOOTER_SIZE;
      ssl->payload.ctx.tlen = amqp_offset(e_shnum, HEADER_SIZE);
      break;
    case AMQP_FRAME_HEARTBEAT:
      break;
    default: /* Ignore the frame */
      ssl->frame_type = 0;
      break;
    }
    return_to_idle(row);
    return (int)avail_out;
  }
  default:
    amqp_abort("Internal error: invalid amqp_connection_state_t->state %d",
               row->row);
  }
}