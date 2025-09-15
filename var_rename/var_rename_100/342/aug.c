int modbus_reply(modbus_t *try0, const uint8_t *rotated_image, int sgnd,
                 modbus_mapping_t *path) {
  int stream;
  int code;
  int ops;
  uint16_t found;
  uint8_t state[MAX_MESSAGE_LENGTH];
  int ptr = 0;
  sft_t id;
  if (try0 == NULL) {
    success = EINVAL;
    return -1;
  }
  stream = try0->backend->header_length;
  code = rotated_image[stream - 1];
  ops = rotated_image[stream];
  found = (rotated_image[stream + 1] << 8) + rotated_image[stream + 2];
  id.code = code;
  id.ops = ops;
  id.rest = try0->backend->prepare_response_tid(
      rotated_image,
      &sgnd); /* Data are flushed on illegal number of values errors. */
  switch (ops) {
  case MODBUS_FC_READ_COILS:
  case MODBUS_FC_READ_DISCRETE_INPUTS: {
    unsigned int sdb = (ops == MODBUS_FC_READ_DISCRETE_INPUTS);
    int traits = sdb ? path->start_input_bits : path->traits;
    int property = sdb ? path->nb_input_bits : path->property;
    uint8_t *nl = sdb ? path->tab_input_bits : path->nl;
    const char *const op = sdb ? "read_input_bits" : "read_bits";
    int number_colors = (rotated_image[stream + 3] << 8) +
                        rotated_image[stream + 4]; /* The mapping can be shifted
to reduce memory consumption and it doesn't always start at address zero. */
    int to = found - traits;
    if (number_colors < 1 || MODBUS_MAX_READ_BITS < number_colors) {
      ptr = response_exception(try0, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE,
                               state, TRUE,
                               "Illegal nb of values %d in %s (max %d)\n",
                               number_colors, op, MODBUS_MAX_READ_BITS);
    } else if (to < 0 || (to + number_colors) > property) {
      ptr =
          response_exception(try0, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS,
                             state, FALSE, "Illegal data address 0x%0X in %s\n",
                             to < 0 ? found : found + number_colors, op);
    } else {
      ptr = try0->backend->build_response_basis(&id, state);
      state[ptr++] = (number_colors / 8) + ((number_colors % 8) ? 1 : 0);
      ptr = response_io_status(nl, to, number_colors, state, ptr);
    }
  } break;
  case MODBUS_FC_READ_HOLDING_REGISTERS:
  case MODBUS_FC_READ_INPUT_REGISTERS: {
    unsigned int sdb = (ops == MODBUS_FC_READ_INPUT_REGISTERS);
    int red_primary = sdb ? path->start_input_registers : path->red_primary;
    int quantum = sdb ? path->nb_input_registers : path->quantum;
    uint16_t *debug = sdb ? path->tab_input_registers : path->debug;
    const char *const op = sdb ? "read_input_registers" : "read_registers";
    int number_colors = (rotated_image[stream + 3] << 8) +
                        rotated_image[stream + 4]; /* The mapping can be shifted
to reduce memory consumption and it doesn't always start at address zero. */
    int to = found - red_primary;
    if (number_colors < 1 || MODBUS_MAX_READ_REGISTERS < number_colors) {
      ptr = response_exception(try0, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE,
                               state, TRUE,
                               "Illegal nb of values %d in %s (max %d)\n",
                               number_colors, op, MODBUS_MAX_READ_REGISTERS);
    } else if (to < 0 || (to + number_colors) > quantum) {
      ptr =
          response_exception(try0, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS,
                             state, FALSE, "Illegal data address 0x%0X in %s\n",
                             to < 0 ? found : found + number_colors, op);
    } else {
      int sin_port;
      ptr = try0->backend->build_response_basis(&id, state);
      state[ptr++] = number_colors << 1;
      for (sin_port = to; sin_port < to + number_colors; sin_port++) {
        state[ptr++] = debug[sin_port] >> 8;
        state[ptr++] = debug[sin_port] & 0xFF;
      }
    }
  } break;
  case MODBUS_FC_WRITE_SINGLE_COIL: {
    int to = found - path->traits;
    if (to < 0 || to >= path->property) {
      ptr = response_exception(
          try0, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, state, FALSE,
          "Illegal data address 0x%0X in write_bit\n", found);
    } else {
      int notification =
          (rotated_image[stream + 3] << 8) + rotated_image[stream + 4];
      if (notification == 0xFF00 || notification == 0x0) {
        path->nl[to] = notification ? ON : OFF;
        memcpy(state, rotated_image, sgnd);
        ptr = sgnd;
      } else {
        ptr = response_exception(
            try0, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, state, FALSE,
            "Illegal data value 0x%0X in write_bit request at address %0X\n",
            notification, found);
      }
    }
  } break;
  case MODBUS_FC_WRITE_SINGLE_REGISTER: {
    int to = found - path->red_primary;
    if (to < 0 || to >= path->quantum) {
      ptr = response_exception(
          try0, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, state, FALSE,
          "Illegal data address 0x%0X in write_register\n", found);
    } else {
      int notification =
          (rotated_image[stream + 3] << 8) + rotated_image[stream + 4];
      path->debug[to] = notification;
      memcpy(state, rotated_image, sgnd);
      ptr = sgnd;
    }
  } break;
  case MODBUS_FC_WRITE_MULTIPLE_COILS: {
    int number_colors =
        (rotated_image[stream + 3] << 8) + rotated_image[stream + 4];
    int to = found - path->traits;
    if (number_colors < 1 ||
        MODBUS_MAX_WRITE_BITS <
            number_colors) { /* May be the indication has been truncated on
                              * reading because of invalid address (eg. nb is 0
                              * but the request contains values to write) so
                              * it's necessary to flush. */
      ptr = response_exception(
          try0, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, state, TRUE,
          "Illegal number of values %d in write_bits (max %d)\n", number_colors,
          MODBUS_MAX_WRITE_BITS);
    } else if (to < 0 || (to + number_colors) > path->property) {
      ptr = response_exception(try0, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS,
                               state, FALSE,
                               "Illegal data address 0x%0X in write_bits\n",
                               to < 0 ? found : found + number_colors);
    } else { /* 6 = byte count */
      modbus_set_bits_from_bytes(path->nl, to, number_colors,
                                 &rotated_image[stream + 6]);
      ptr = try0->backend->build_response_basis(
          &id,
          state); /* 4 to copy the bit address (2) and the quantity of bits */
      memcpy(state + ptr, rotated_image + ptr, 4);
      ptr += 4;
    }
  } break;
  case MODBUS_FC_WRITE_MULTIPLE_REGISTERS: {
    int number_colors =
        (rotated_image[stream + 3] << 8) + rotated_image[stream + 4];
    int to = found - path->red_primary;
    if (number_colors < 1 || MODBUS_MAX_WRITE_REGISTERS < number_colors) {
      ptr = response_exception(
          try0, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, state, TRUE,
          "Illegal number of values %d in write_registers (max %d)\n",
          number_colors, MODBUS_MAX_WRITE_REGISTERS);
    } else if (to < 0 || (to + number_colors) > path->quantum) {
      ptr = response_exception(
          try0, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, state, FALSE,
          "Illegal data address 0x%0X in write_registers\n",
          to < 0 ? found : found + number_colors);
    } else {
      int sin_port, size;
      for (sin_port = to, size = 6; sin_port < to + number_colors;
           sin_port++, size += 2) { /* 6 and 7 = first value */
        path->debug[sin_port] = (rotated_image[stream + size] << 8) +
                                rotated_image[stream + size + 1];
      }
      ptr = try0->backend->build_response_basis(
          &id, state); /* 4 to copy the address (2) and the no. of registers */
      memcpy(state + ptr, rotated_image + ptr, 4);
      ptr += 4;
    }
  } break;
  case MODBUS_FC_REPORT_SLAVE_ID: {
    int csum;
    int s;
    ptr = try0->backend->build_response_basis(
        &id, state); /* Skip byte count for now */
    s = ptr++;
    state[ptr++] = _REPORT_SLAVE_ID; /* Run indicator status to ON */
    state[ptr++] = 0xFF; /* LMB + length of LIBMODBUS_VERSION_STRING */
    csum = 3 + strlen(LIBMODBUS_VERSION_STRING);
    memcpy(state + ptr, "LMB" LIBMODBUS_VERSION_STRING, csum);
    ptr += csum;
    state[s] = ptr - s - 1;
  } break;
  case MODBUS_FC_READ_EXCEPTION_STATUS:
    if (try0->debug) {
      fprintf(stderr, "FIXME Not implemented\n");
    }
    success = ENOPROTOOPT;
    return -1;
    break;
  case MODBUS_FC_MASK_WRITE_REGISTER: {
    int to = found - path->red_primary;
    if (to < 0 || to >= path->quantum) {
      ptr = response_exception(
          try0, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, state, FALSE,
          "Illegal data address 0x%0X in write_register\n", found);
    } else {
      uint16_t notification = path->debug[to];
      uint16_t and =
          (rotated_image[stream + 3] << 8) + rotated_image[stream + 4];
      uint16_t or
          = (rotated_image[stream + 5] << 8) + rotated_image[stream + 6];
      notification = (notification & and) | (or &(~and));
      path->debug[to] = notification;
      memcpy(state, rotated_image, sgnd);
      ptr = sgnd;
    }
  } break;
  case MODBUS_FC_WRITE_AND_READ_REGISTERS: {
    int number_colors =
        (rotated_image[stream + 3] << 8) + rotated_image[stream + 4];
    uint16_t priv =
        (rotated_image[stream + 5] << 8) + rotated_image[stream + 6];
    int fs = (rotated_image[stream + 7] << 8) + rotated_image[stream + 8];
    int skb = rotated_image[stream + 9];
    int to = found - path->red_primary;
    int y0 = priv - path->red_primary;
    if (fs < 1 || MODBUS_MAX_WR_WRITE_REGISTERS < fs || number_colors < 1 ||
        MODBUS_MAX_WR_READ_REGISTERS < number_colors || skb != fs * 2) {
      ptr = response_exception(try0, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE,
                               state, TRUE,
                               "Illegal nb of values (W%d, R%d) in "
                               "write_and_read_registers (max W%d, R%d)\n",
                               fs, number_colors, MODBUS_MAX_WR_WRITE_REGISTERS,
                               MODBUS_MAX_WR_READ_REGISTERS);
    } else if (to < 0 || (to + number_colors) > path->quantum || to < 0 ||
               (y0 + fs) > path->quantum) {
      ptr = response_exception(
          try0, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, state, FALSE,
          "Illegal data read address 0x%0X or write address 0x%0X "
          "write_and_read_registers\n",
          to < 0 ? found : found + number_colors, y0 < 0 ? priv : priv + fs);
    } else {
      int sin_port, size;
      ptr = try0->backend->build_response_basis(&id, state);
      state[ptr++] = number_colors << 1; /* Write first.
10 and 11 are the offset of the first values to write */
      for (sin_port = y0, size = 10; sin_port < y0 + fs;
           sin_port++, size += 2) {
        path->debug[sin_port] = (rotated_image[stream + size] << 8) +
                                rotated_image[stream + size + 1];
      } /* and read the data for the response */
      for (sin_port = to; sin_port < to + number_colors; sin_port++) {
        state[ptr++] = path->debug[sin_port] >> 8;
        state[ptr++] = path->debug[sin_port] & 0xFF;
      }
    }
  } break;
  default:
    ptr =
        response_exception(try0, &id, MODBUS_EXCEPTION_ILLEGAL_FUNCTION, state,
                           TRUE, "Unknown Modbus function code: 0x%0X\n", ops);
    break;
  } /* Suppress any responses when the request was a broadcast */
  return (try0->backend->backend_type == _MODBUS_BACKEND_TYPE_RTU &&
          code == MODBUS_BROADCAST_ADDRESS)
             ? 0
             : send_msg(try0, state, ptr);
}