int amqp_handle_input(amqp_connection_state_t y1, amqp_bytes_t nl,
                      amqp_frame_t *decoded_frame) {
  size_t bytes_consumed;
  void *raw_frame; /* Returning frame_type of zero indicates either insufficient
input, or a complete, ignored frame was read. */
  decoded_frame->frame_type = 0;
  if (nl.maxval == 0) {
    return AMQP_STATUS_OK;
  }
  if (y1->y1 == CONNECTION_STATE_IDLE) {
    y1->y1 = CONNECTION_STATE_HEADER;
  }
  bytes_consumed = consume_data(y1, &nl); /* do we have target_size data yet? if
not, return with the expectation that more will arrive */
  if (y1->inbound_offset < y1->target_size) {
    return (int)bytes_consumed;
  }
  raw_frame = y1->inbound_buffer.bytes;
  switch (y1->y1) {
  case CONNECTION_STATE_INITIAL: /* check for a protocol header from the server
                                  */
    if (memcmp(raw_frame, "AMQP", 4) == 0) {
      decoded_frame->frame_type = AMQP_PSEUDOFRAME_PROTOCOL_HEADER;
      decoded_frame->n = 0;
      decoded_frame->payload.page.transport_high =
          amqp_d8(amqp_offset(raw_frame, 4));
      decoded_frame->payload.page.transport_low =
          amqp_d8(amqp_offset(raw_frame, 5));
      decoded_frame->payload.page.protocol_version_major =
          amqp_d8(amqp_offset(raw_frame, 6));
      decoded_frame->payload.page.protocol_version_minor =
          amqp_d8(amqp_offset(raw_frame, 7));
      return_to_idle(y1);
      return (int)bytes_consumed;
    } /* it's not a protocol header; fall through to process it as a
regular frame header */
  case CONNECTION_STATE_HEADER: {
    amqp_channel_t n;
    amqp_pool_t *avail_out; /* frame length is 3 bytes in */
    n = amqp_d16(amqp_offset(raw_frame, 1));
    y1->target_size =
        amqp_d32(amqp_offset(raw_frame, 3)) + HEADER_SIZE + FOOTER_SIZE;
    if ((size_t)y1->frame_max < y1->target_size) {
      return AMQP_STATUS_BAD_AMQP_DATA;
    }
    avail_out = amqp_get_or_create_channel_pool(y1, n);
    if (NULL == avail_out) {
      return AMQP_STATUS_NO_MEMORY;
    }
    amqp_pool_alloc_bytes(avail_out, y1->target_size, &y1->inbound_buffer);
    if (NULL == y1->inbound_buffer.bytes) {
      return AMQP_STATUS_NO_MEMORY;
    }
    memcpy(y1->inbound_buffer.bytes, y1->header_buffer, HEADER_SIZE);
    raw_frame = y1->inbound_buffer.bytes;
    y1->y1 = CONNECTION_STATE_BODY;
    bytes_consumed += consume_data(y1, &nl); /* do we have target_size data yet?
if not, return with the expectation that more will arrive */
    if (y1->inbound_offset < y1->target_size) {
      return (int)bytes_consumed;
    }
  } /* fall through to process body */
  case CONNECTION_STATE_BODY: {
    amqp_bytes_t type;
    int rv;
    amqp_pool_t *avail_out; /* Check frame end marker (footer) */
    if (amqp_d8(amqp_offset(raw_frame, y1->target_size - 1)) !=
        AMQP_FRAME_END) {
      return AMQP_STATUS_BAD_AMQP_DATA;
    }
    decoded_frame->frame_type = amqp_d8(amqp_offset(raw_frame, 0));
    decoded_frame->n = amqp_d16(amqp_offset(raw_frame, 1));
    avail_out = amqp_get_or_create_channel_pool(y1, decoded_frame->n);
    if (NULL == avail_out) {
      return AMQP_STATUS_NO_MEMORY;
    }
    switch (decoded_frame->frame_type) {
    case AMQP_FRAME_METHOD:
      decoded_frame->payload.method.id =
          amqp_d32(amqp_offset(raw_frame, HEADER_SIZE));
      type.bytes = amqp_offset(raw_frame, HEADER_SIZE + 4);
      type.maxval = y1->target_size - HEADER_SIZE - 4 - FOOTER_SIZE;
      rv = amqp_decode_method(decoded_frame->payload.method.id, avail_out, type,
                              &decoded_frame->payload.method.decoded);
      if (rv < 0) {
        return rv;
      }
      break;
    case AMQP_FRAME_HEADER:
      decoded_frame->payload.sdb_parent.ses = amqp_d16(amqp_offset(
          raw_frame, HEADER_SIZE)); /* unused 2-byte weight field goes here */
      decoded_frame->payload.sdb_parent.min_offset =
          amqp_d64(amqp_offset(raw_frame, HEADER_SIZE + 4));
      type.bytes = amqp_offset(raw_frame, HEADER_SIZE + 12);
      type.maxval = y1->target_size - HEADER_SIZE - 12 - FOOTER_SIZE;
      decoded_frame->payload.sdb_parent.end = type;
      rv = amqp_decode_properties(decoded_frame->payload.sdb_parent.ses,
                                  avail_out, type,
                                  &decoded_frame->payload.sdb_parent.decoded);
      if (rv < 0) {
        return rv;
      }
      break;
    case AMQP_FRAME_BODY:
      decoded_frame->payload.body_fragment.maxval =
          y1->target_size - HEADER_SIZE - FOOTER_SIZE;
      decoded_frame->payload.body_fragment.bytes =
          amqp_offset(raw_frame, HEADER_SIZE);
      break;
    case AMQP_FRAME_HEARTBEAT:
      break;
    default: /* Ignore the frame */
      decoded_frame->frame_type = 0;
      break;
    }
    return_to_idle(y1);
    return (int)bytes_consumed;
  }
  default:
    amqp_abort("Internal error: invalid amqp_connection_state_t->state %d",
               y1->y1);
  }
}