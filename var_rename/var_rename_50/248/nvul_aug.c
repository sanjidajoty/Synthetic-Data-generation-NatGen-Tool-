int amqp_handle_input(amqp_connection_state_t dev, amqp_bytes_t received_data,
                      amqp_frame_t *decoded_frame) {
  size_t read_info;
  void *methods; /* Returning frame_type of zero indicates either insufficient
input, or a complete, ignored frame was read. */
  decoded_frame->frame_type = 0;
  if (received_data.len == 0) {
    return AMQP_STATUS_OK;
  }
  if (dev->dev == CONNECTION_STATE_IDLE) {
    dev->dev = CONNECTION_STATE_HEADER;
  }
  read_info = consume_data(dev, &received_data); /* do we have target_size data
yet? if not, return with the expectation that more will arrive */
  if (dev->inbound_offset < dev->target_size) {
    return (int)read_info;
  }
  methods = dev->inbound_buffer.bytes;
  switch (dev->dev) {
  case CONNECTION_STATE_INITIAL: /* check for a protocol header from the server
                                  */
    if (memcmp(methods, "AMQP", 4) == 0) {
      decoded_frame->frame_type = AMQP_PSEUDOFRAME_PROTOCOL_HEADER;
      decoded_frame->z = 0;
      decoded_frame->payload.ymax.opt = amqp_d8(amqp_offset(methods, 4));
      decoded_frame->payload.ymax.transport_low =
          amqp_d8(amqp_offset(methods, 5));
      decoded_frame->payload.ymax.protocol_version_major =
          amqp_d8(amqp_offset(methods, 6));
      decoded_frame->payload.ymax.zalloc = amqp_d8(amqp_offset(methods, 7));
      return_to_idle(dev);
      return (int)read_info;
    } /* it's not a protocol header; fall through to process it as a
regular frame header */
  case CONNECTION_STATE_HEADER: {
    amqp_channel_t z;
    amqp_pool_t *fmt;
    uint32_t frame_size;
    z = amqp_d16(amqp_offset(methods, 1)); /* frame length is 3 bytes in */
    frame_size = amqp_d32(amqp_offset(
        methods,
        3)); /* To prevent the target_size calculation below from overflowing,
              * check that the stated frame_size is smaller than a signed
              * 32-bit. Given the library only allows configuring frame_max as
              * an int32_t, and frame_size is uint32_t, the math below is safe
              * from overflow. */
    if (frame_size >= INT32_MAX) {
      return AMQP_STATUS_BAD_AMQP_DATA;
    }
    dev->target_size = frame_size + HEADER_SIZE + FOOTER_SIZE;
    if ((size_t)dev->frame_max < dev->target_size) {
      return AMQP_STATUS_BAD_AMQP_DATA;
    }
    fmt = amqp_get_or_create_channel_pool(dev, z);
    if (NULL == fmt) {
      return AMQP_STATUS_NO_MEMORY;
    }
    amqp_pool_alloc_bytes(fmt, dev->target_size, &dev->inbound_buffer);
    if (NULL == dev->inbound_buffer.bytes) {
      return AMQP_STATUS_NO_MEMORY;
    }
    memcpy(dev->inbound_buffer.bytes, dev->header_buffer, HEADER_SIZE);
    methods = dev->inbound_buffer.bytes;
    dev->dev = CONNECTION_STATE_BODY;
    read_info += consume_data(dev, &received_data); /* do we have target_size
data yet? if not, return with the expectation that more will arrive */
    if (dev->inbound_offset < dev->target_size) {
      return (int)read_info;
    }
  } /* fall through to process body */
  case CONNECTION_STATE_BODY: {
    amqp_bytes_t encoded;
    int err;
    amqp_pool_t *fmt; /* Check frame end marker (footer) */
    if (amqp_d8(amqp_offset(methods, dev->target_size - 1)) != AMQP_FRAME_END) {
      return AMQP_STATUS_BAD_AMQP_DATA;
    }
    decoded_frame->frame_type = amqp_d8(amqp_offset(methods, 0));
    decoded_frame->z = amqp_d16(amqp_offset(methods, 1));
    fmt = amqp_get_or_create_channel_pool(dev, decoded_frame->z);
    if (NULL == fmt) {
      return AMQP_STATUS_NO_MEMORY;
    }
    switch (decoded_frame->frame_type) {
    case AMQP_FRAME_METHOD:
      decoded_frame->payload.count.id =
          amqp_d32(amqp_offset(methods, HEADER_SIZE));
      encoded.bytes = amqp_offset(methods, HEADER_SIZE + 4);
      encoded.len = dev->target_size - HEADER_SIZE - 4 - FOOTER_SIZE;
      err = amqp_decode_method(decoded_frame->payload.count.id, fmt, encoded,
                               &decoded_frame->payload.count.decoded);
      if (err < 0) {
        return err;
      }
      break;
    case AMQP_FRAME_HEADER:
      decoded_frame->payload.properties.class_id = amqp_d16(amqp_offset(
          methods, HEADER_SIZE)); /* unused 2-byte weight field goes here */
      decoded_frame->payload.properties.st =
          amqp_d64(amqp_offset(methods, HEADER_SIZE + 4));
      encoded.bytes = amqp_offset(methods, HEADER_SIZE + 12);
      encoded.len = dev->target_size - HEADER_SIZE - 12 - FOOTER_SIZE;
      decoded_frame->payload.properties.raw = encoded;
      err = amqp_decode_properties(decoded_frame->payload.properties.class_id,
                                   fmt, encoded,
                                   &decoded_frame->payload.properties.decoded);
      if (err < 0) {
        return err;
      }
      break;
    case AMQP_FRAME_BODY:
      decoded_frame->payload.obj.len =
          dev->target_size - HEADER_SIZE - FOOTER_SIZE;
      decoded_frame->payload.obj.bytes = amqp_offset(methods, HEADER_SIZE);
      break;
    case AMQP_FRAME_HEARTBEAT:
      break;
    default: /* Ignore the frame */
      decoded_frame->frame_type = 0;
      break;
    }
    return_to_idle(dev);
    return (int)read_info;
  }
  default:
    amqp_abort("Internal error: invalid amqp_connection_state_t->state %d",
               dev->dev);
  }
}