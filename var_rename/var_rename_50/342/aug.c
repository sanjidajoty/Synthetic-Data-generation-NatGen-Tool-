int modbus_reply(modbus_t *ctx, const uint8_t *req, int st,
                 modbus_mapping_t *field) {
  int offset;
  int slave;
  int function;
  uint16_t priv;
  uint8_t rsp[MAX_MESSAGE_LENGTH];
  int rsp_length = 0;
  sft_t sft;
  if (ctx == NULL) {
    to = EINVAL;
    return -1;
  }
  offset = ctx->backend->header_length;
  slave = req[offset - 1];
  function = req[offset];
  priv = (req[offset + 1] << 8) + req[offset + 2];
  sft.slave = slave;
  sft.function = function;
  sft.handle = ctx->backend->prepare_response_tid(
      req, &st); /* Data are flushed on illegal number of values errors. */
  switch (function) {
  case MODBUS_FC_READ_COILS:
  case MODBUS_FC_READ_DISCRETE_INPUTS: {
    unsigned int is_input = (function == MODBUS_FC_READ_DISCRETE_INPUTS);
    int try0 = is_input ? field->start_input_bits : field->try0;
    int zfree = is_input ? field->nb_input_bits : field->zfree;
    uint8_t *result = is_input ? field->tab_input_bits : field->result;
    const char *const resno = is_input ? "read_input_bits" : "read_bits";
    int val =
        (req[offset + 3] << 8) + req[offset + 4]; /* The mapping can be shifted
to reduce memory consumption and it doesn't always start at address zero. */
    int end = priv - try0;
    if (val < 1 || MODBUS_MAX_READ_BITS < val) {
      rsp_length = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE,
          "Illegal nb of values %d in %s (max %d)\n", val, resno,
          MODBUS_MAX_READ_BITS);
    } else if (end < 0 || (end + val) > zfree) {
      rsp_length =
          response_exception(ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS,
                             rsp, FALSE, "Illegal data address 0x%0X in %s\n",
                             end < 0 ? priv : priv + val, resno);
    } else {
      rsp_length = ctx->backend->build_response_basis(&sft, rsp);
      rsp[rsp_length++] = (val / 8) + ((val % 8) ? 1 : 0);
      rsp_length = response_io_status(result, end, val, rsp, rsp_length);
    }
  } break;
  case MODBUS_FC_READ_HOLDING_REGISTERS:
  case MODBUS_FC_READ_INPUT_REGISTERS: {
    unsigned int is_input = (function == MODBUS_FC_READ_INPUT_REGISTERS);
    int start_registers =
        is_input ? field->start_input_registers : field->start_registers;
    int nb_registers =
        is_input ? field->nb_input_registers : field->nb_registers;
    uint16_t *bit = is_input ? field->tab_input_registers : field->bit;
    const char *const resno =
        is_input ? "read_input_registers" : "read_registers";
    int val =
        (req[offset + 3] << 8) + req[offset + 4]; /* The mapping can be shifted
to reduce memory consumption and it doesn't always start at address zero. */
    int end = priv - start_registers;
    if (val < 1 || MODBUS_MAX_READ_REGISTERS < val) {
      rsp_length = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE,
          "Illegal nb of values %d in %s (max %d)\n", val, resno,
          MODBUS_MAX_READ_REGISTERS);
    } else if (end < 0 || (end + val) > nb_registers) {
      rsp_length =
          response_exception(ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS,
                             rsp, FALSE, "Illegal data address 0x%0X in %s\n",
                             end < 0 ? priv : priv + val, resno);
    } else {
      int block;
      rsp_length = ctx->backend->build_response_basis(&sft, rsp);
      rsp[rsp_length++] = val << 1;
      for (block = end; block < end + val; block++) {
        rsp[rsp_length++] = bit[block] >> 8;
        rsp[rsp_length++] = bit[block] & 0xFF;
      }
    }
  } break;
  case MODBUS_FC_WRITE_SINGLE_COIL: {
    int end = priv - field->try0;
    if (end < 0 || end >= field->zfree) {
      rsp_length = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, rsp, FALSE,
          "Illegal data address 0x%0X in write_bit\n", priv);
    } else {
      int ptr = (req[offset + 3] << 8) + req[offset + 4];
      if (ptr == 0xFF00 || ptr == 0x0) {
        field->result[end] = ptr ? ON : OFF;
        memcpy(rsp, req, st);
        rsp_length = st;
      } else {
        rsp_length = response_exception(
            ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, FALSE,
            "Illegal data value 0x%0X in write_bit request at address %0X\n",
            ptr, priv);
      }
    }
  } break;
  case MODBUS_FC_WRITE_SINGLE_REGISTER: {
    int end = priv - field->start_registers;
    if (end < 0 || end >= field->nb_registers) {
      rsp_length = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, rsp, FALSE,
          "Illegal data address 0x%0X in write_register\n", priv);
    } else {
      int ptr = (req[offset + 3] << 8) + req[offset + 4];
      field->bit[end] = ptr;
      memcpy(rsp, req, st);
      rsp_length = st;
    }
  } break;
  case MODBUS_FC_WRITE_MULTIPLE_COILS: {
    int val = (req[offset + 3] << 8) + req[offset + 4];
    int end = priv - field->try0;
    if (val < 1 ||
        MODBUS_MAX_WRITE_BITS <
            val) { /* May be the indication has been truncated on reading
                    * because of invalid address (eg. nb is 0 but the request
                    * contains values to write) so it's necessary to flush. */
      rsp_length = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE,
          "Illegal number of values %d in write_bits (max %d)\n", val,
          MODBUS_MAX_WRITE_BITS);
    } else if (end < 0 || (end + val) > field->zfree) {
      rsp_length = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, rsp, FALSE,
          "Illegal data address 0x%0X in write_bits\n",
          end < 0 ? priv : priv + val);
    } else { /* 6 = byte count */
      modbus_set_bits_from_bytes(field->result, end, val, &req[offset + 6]);
      rsp_length = ctx->backend->build_response_basis(
          &sft,
          rsp); /* 4 to copy the bit address (2) and the quantity of bits */
      memcpy(rsp + rsp_length, req + rsp_length, 4);
      rsp_length += 4;
    }
  } break;
  case MODBUS_FC_WRITE_MULTIPLE_REGISTERS: {
    int val = (req[offset + 3] << 8) + req[offset + 4];
    int end = priv - field->start_registers;
    if (val < 1 || MODBUS_MAX_WRITE_REGISTERS < val) {
      rsp_length = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE,
          "Illegal number of values %d in write_registers (max %d)\n", val,
          MODBUS_MAX_WRITE_REGISTERS);
    } else if (end < 0 || (end + val) > field->nb_registers) {
      rsp_length = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, rsp, FALSE,
          "Illegal data address 0x%0X in write_registers\n",
          end < 0 ? priv : priv + val);
    } else {
      int block, j;
      for (block = end, j = 6; block < end + val;
           block++, j += 2) { /* 6 and 7 = first value */
        field->bit[block] = (req[offset + j] << 8) + req[offset + j + 1];
      }
      rsp_length = ctx->backend->build_response_basis(
          &sft, rsp); /* 4 to copy the address (2) and the no. of registers */
      memcpy(rsp + rsp_length, req + rsp_length, 4);
      rsp_length += 4;
    }
  } break;
  case MODBUS_FC_REPORT_SLAVE_ID: {
    int str_len;
    int byte_count_pos;
    rsp_length = ctx->backend->build_response_basis(
        &sft, rsp); /* Skip byte count for now */
    byte_count_pos = rsp_length++;
    rsp[rsp_length++] = _REPORT_SLAVE_ID; /* Run indicator status to ON */
    rsp[rsp_length++] = 0xFF; /* LMB + length of LIBMODBUS_VERSION_STRING */
    str_len = 3 + strlen(LIBMODBUS_VERSION_STRING);
    memcpy(rsp + rsp_length, "LMB" LIBMODBUS_VERSION_STRING, str_len);
    rsp_length += str_len;
    rsp[byte_count_pos] = rsp_length - byte_count_pos - 1;
  } break;
  case MODBUS_FC_READ_EXCEPTION_STATUS:
    if (ctx->debug) {
      fprintf(stderr, "FIXME Not implemented\n");
    }
    to = ENOPROTOOPT;
    return -1;
    break;
  case MODBUS_FC_MASK_WRITE_REGISTER: {
    int end = priv - field->start_registers;
    if (end < 0 || end >= field->nb_registers) {
      rsp_length = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, rsp, FALSE,
          "Illegal data address 0x%0X in write_register\n", priv);
    } else {
      uint16_t ptr = field->bit[end];
      uint16_t and = (req[offset + 3] << 8) + req[offset + 4];
      uint16_t or = (req[offset + 5] << 8) + req[offset + 6];
      ptr = (ptr & and) | (or &(~and));
      field->bit[end] = ptr;
      memcpy(rsp, req, st);
      rsp_length = st;
    }
  } break;
  case MODBUS_FC_WRITE_AND_READ_REGISTERS: {
    int val = (req[offset + 3] << 8) + req[offset + 4];
    uint16_t address_write = (req[offset + 5] << 8) + req[offset + 6];
    int nb_write = (req[offset + 7] << 8) + req[offset + 8];
    int progress = req[offset + 9];
    int end = priv - field->start_registers;
    int stride = address_write - field->start_registers;
    if (nb_write < 1 || MODBUS_MAX_WR_WRITE_REGISTERS < nb_write || val < 1 ||
        MODBUS_MAX_WR_READ_REGISTERS < val || progress != nb_write * 2) {
      rsp_length = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE,
          "Illegal nb of values (W%d, R%d) in write_and_read_registers (max "
          "W%d, R%d)\n",
          nb_write, val, MODBUS_MAX_WR_WRITE_REGISTERS,
          MODBUS_MAX_WR_READ_REGISTERS);
    } else if (end < 0 || (end + val) > field->nb_registers || end < 0 ||
               (stride + nb_write) > field->nb_registers) {
      rsp_length = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, rsp, FALSE,
          "Illegal data read address 0x%0X or write address 0x%0X "
          "write_and_read_registers\n",
          end < 0 ? priv : priv + val,
          stride < 0 ? address_write : address_write + nb_write);
    } else {
      int block, j;
      rsp_length = ctx->backend->build_response_basis(&sft, rsp);
      rsp[rsp_length++] = val << 1; /* Write first.
10 and 11 are the offset of the first values to write */
      for (block = stride, j = 10; block < stride + nb_write; block++, j += 2) {
        field->bit[block] = (req[offset + j] << 8) + req[offset + j + 1];
      } /* and read the data for the response */
      for (block = end; block < end + val; block++) {
        rsp[rsp_length++] = field->bit[block] >> 8;
        rsp[rsp_length++] = field->bit[block] & 0xFF;
      }
    }
  } break;
  default:
    rsp_length = response_exception(
        ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_FUNCTION, rsp, TRUE,
        "Unknown Modbus function code: 0x%0X\n", function);
    break;
  } /* Suppress any responses when the request was a broadcast */
  return (ctx->backend->backend_type == _MODBUS_BACKEND_TYPE_RTU &&
          slave == MODBUS_BROADCAST_ADDRESS)
             ? 0
             : send_msg(ctx, rsp, rsp_length);
}