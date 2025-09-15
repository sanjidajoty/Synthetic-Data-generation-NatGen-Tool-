int modbus_reply(modbus_t *ctx, const uint8_t *opcode, int req_length,
                 modbus_mapping_t *avail_out) {
  int offset;
  int slave;
  int clone_info;
  uint16_t sockfd;
  uint8_t rsp[MAX_MESSAGE_LENGTH];
  int bytes_per_pixel = 0;
  sft_t sft;
  if (ctx == NULL) {
    ret = EINVAL;
    return -1;
  }
  offset = ctx->backend->header_length;
  slave = opcode[offset - 1];
  clone_info = opcode[offset];
  sockfd = (opcode[offset + 1] << 8) + opcode[offset + 2];
  sft.slave = slave;
  sft.clone_info = clone_info;
  sft.t_id = ctx->backend->prepare_response_tid(
      opcode,
      &req_length); /* Data are flushed on illegal number of values errors. */
  switch (clone_info) {
  case MODBUS_FC_READ_COILS:
  case MODBUS_FC_READ_DISCRETE_INPUTS: {
    unsigned int is_input = (clone_info == MODBUS_FC_READ_DISCRETE_INPUTS);
    int data_size =
        is_input ? avail_out->start_input_bits : avail_out->data_size;
    int nb_bits = is_input ? avail_out->nb_input_bits : avail_out->nb_bits;
    uint8_t *tab_bits =
        is_input ? avail_out->tab_input_bits : avail_out->tab_bits;
    const char *const name = is_input ? "read_input_bits" : "read_bits";
    int iov = (opcode[offset + 3] << 8) +
              opcode[offset + 4]; /* The mapping can be shifted to reduce memory
consumption and it doesn't always start at address zero. */
    int sdb_parent = sockfd - data_size;
    if (iov < 1 || MODBUS_MAX_READ_BITS < iov) {
      bytes_per_pixel = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE,
          "Illegal nb of values %d in %s (max %d)\n", iov, name,
          MODBUS_MAX_READ_BITS);
    } else if (sdb_parent < 0 || (sdb_parent + iov) > nb_bits) {
      bytes_per_pixel =
          response_exception(ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS,
                             rsp, FALSE, "Illegal data address 0x%0X in %s\n",
                             sdb_parent < 0 ? sockfd : sockfd + iov, name);
    } else {
      bytes_per_pixel = ctx->backend->build_response_basis(&sft, rsp);
      rsp[bytes_per_pixel++] = (iov / 8) + ((iov % 8) ? 1 : 0);
      bytes_per_pixel =
          response_io_status(tab_bits, sdb_parent, iov, rsp, bytes_per_pixel);
    }
  } break;
  case MODBUS_FC_READ_HOLDING_REGISTERS:
  case MODBUS_FC_READ_INPUT_REGISTERS: {
    unsigned int is_input = (clone_info == MODBUS_FC_READ_INPUT_REGISTERS);
    int p = is_input ? avail_out->start_input_registers : avail_out->p;
    int tag_value =
        is_input ? avail_out->nb_input_registers : avail_out->tag_value;
    uint16_t *tab_registers =
        is_input ? avail_out->tab_input_registers : avail_out->tab_registers;
    const char *const name =
        is_input ? "read_input_registers" : "read_registers";
    int iov = (opcode[offset + 3] << 8) +
              opcode[offset + 4]; /* The mapping can be shifted to reduce memory
consumption and it doesn't always start at address zero. */
    int sdb_parent = sockfd - p;
    if (iov < 1 || MODBUS_MAX_READ_REGISTERS < iov) {
      bytes_per_pixel = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE,
          "Illegal nb of values %d in %s (max %d)\n", iov, name,
          MODBUS_MAX_READ_REGISTERS);
    } else if (sdb_parent < 0 || (sdb_parent + iov) > tag_value) {
      bytes_per_pixel =
          response_exception(ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS,
                             rsp, FALSE, "Illegal data address 0x%0X in %s\n",
                             sdb_parent < 0 ? sockfd : sockfd + iov, name);
    } else {
      int i;
      bytes_per_pixel = ctx->backend->build_response_basis(&sft, rsp);
      rsp[bytes_per_pixel++] = iov << 1;
      for (i = sdb_parent; i < sdb_parent + iov; i++) {
        rsp[bytes_per_pixel++] = tab_registers[i] >> 8;
        rsp[bytes_per_pixel++] = tab_registers[i] & 0xFF;
      }
    }
  } break;
  case MODBUS_FC_WRITE_SINGLE_COIL: {
    int sdb_parent = sockfd - avail_out->data_size;
    if (sdb_parent < 0 || sdb_parent >= avail_out->nb_bits) {
      bytes_per_pixel = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, rsp, FALSE,
          "Illegal data address 0x%0X in write_bit\n", sockfd);
    } else {
      int ci = (opcode[offset + 3] << 8) + opcode[offset + 4];
      if (ci == 0xFF00 || ci == 0x0) {
        avail_out->tab_bits[sdb_parent] = ci ? ON : OFF;
        memcpy(rsp, opcode, req_length);
        bytes_per_pixel = req_length;
      } else {
        bytes_per_pixel = response_exception(
            ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, FALSE,
            "Illegal data value 0x%0X in write_bit request at address %0X\n",
            ci, sockfd);
      }
    }
  } break;
  case MODBUS_FC_WRITE_SINGLE_REGISTER: {
    int sdb_parent = sockfd - avail_out->p;
    if (sdb_parent < 0 || sdb_parent >= avail_out->tag_value) {
      bytes_per_pixel = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, rsp, FALSE,
          "Illegal data address 0x%0X in write_register\n", sockfd);
    } else {
      int ci = (opcode[offset + 3] << 8) + opcode[offset + 4];
      avail_out->tab_registers[sdb_parent] = ci;
      memcpy(rsp, opcode, req_length);
      bytes_per_pixel = req_length;
    }
  } break;
  case MODBUS_FC_WRITE_MULTIPLE_COILS: {
    int iov = (opcode[offset + 3] << 8) + opcode[offset + 4];
    int nb_bits = opcode[offset + 5];
    int sdb_parent = sockfd - avail_out->data_size;
    if (iov < 1 || MODBUS_MAX_WRITE_BITS < iov ||
        nb_bits * 8 <
            iov) { /* May be the indication has been truncated on reading
                    * because of invalid address (eg. nb is 0 but the request
                    * contains values to write) so it's necessary to flush. */
      bytes_per_pixel = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE,
          "Illegal number of values %d in write_bits (max %d)\n", iov,
          MODBUS_MAX_WRITE_BITS);
    } else if (sdb_parent < 0 || (sdb_parent + iov) > avail_out->nb_bits) {
      bytes_per_pixel = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, rsp, FALSE,
          "Illegal data address 0x%0X in write_bits\n",
          sdb_parent < 0 ? sockfd : sockfd + iov);
    } else { /* 6 = byte count */
      modbus_set_bits_from_bytes(avail_out->tab_bits, sdb_parent, iov,
                                 &opcode[offset + 6]);
      bytes_per_pixel = ctx->backend->build_response_basis(
          &sft,
          rsp); /* 4 to copy the bit address (2) and the quantity of bits */
      memcpy(rsp + bytes_per_pixel, opcode + bytes_per_pixel, 4);
      bytes_per_pixel += 4;
    }
  } break;
  case MODBUS_FC_WRITE_MULTIPLE_REGISTERS: {
    int iov = (opcode[offset + 3] << 8) + opcode[offset + 4];
    int op = opcode[offset + 5];
    int sdb_parent = sockfd - avail_out->p;
    if (iov < 1 || MODBUS_MAX_WRITE_REGISTERS < iov || op * 8 < iov) {
      bytes_per_pixel = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE,
          "Illegal number of values %d in write_registers (max %d)\n", iov,
          MODBUS_MAX_WRITE_REGISTERS);
    } else if (sdb_parent < 0 || (sdb_parent + iov) > avail_out->tag_value) {
      bytes_per_pixel = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, rsp, FALSE,
          "Illegal data address 0x%0X in write_registers\n",
          sdb_parent < 0 ? sockfd : sockfd + iov);
    } else {
      int i, message;
      for (i = sdb_parent, message = 6; i < sdb_parent + iov;
           i++, message += 2) { /* 6 and 7 = first value */
        avail_out->tab_registers[i] =
            (opcode[offset + message] << 8) + opcode[offset + message + 1];
      }
      bytes_per_pixel = ctx->backend->build_response_basis(
          &sft, rsp); /* 4 to copy the address (2) and the no. of registers */
      memcpy(rsp + bytes_per_pixel, opcode + bytes_per_pixel, 4);
      bytes_per_pixel += 4;
    }
  } break;
  case MODBUS_FC_REPORT_SLAVE_ID: {
    int den;
    int byte_count_pos;
    bytes_per_pixel = ctx->backend->build_response_basis(
        &sft, rsp); /* Skip byte count for now */
    byte_count_pos = bytes_per_pixel++;
    rsp[bytes_per_pixel++] = _REPORT_SLAVE_ID; /* Run indicator status to ON */
    rsp[bytes_per_pixel++] =
        0xFF; /* LMB + length of LIBMODBUS_VERSION_STRING */
    den = 3 + strlen(LIBMODBUS_VERSION_STRING);
    memcpy(rsp + bytes_per_pixel, "LMB" LIBMODBUS_VERSION_STRING, den);
    bytes_per_pixel += den;
    rsp[byte_count_pos] = bytes_per_pixel - byte_count_pos - 1;
  } break;
  case MODBUS_FC_READ_EXCEPTION_STATUS:
    if (ctx->debug) {
      fprintf(stderr, "FIXME Not implemented\n");
    }
    ret = ENOPROTOOPT;
    return -1;
    break;
  case MODBUS_FC_MASK_WRITE_REGISTER: {
    int sdb_parent = sockfd - avail_out->p;
    if (sdb_parent < 0 || sdb_parent >= avail_out->tag_value) {
      bytes_per_pixel = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, rsp, FALSE,
          "Illegal data address 0x%0X in write_register\n", sockfd);
    } else {
      uint16_t ci = avail_out->tab_registers[sdb_parent];
      uint16_t and = (opcode[offset + 3] << 8) + opcode[offset + 4];
      uint16_t or = (opcode[offset + 5] << 8) + opcode[offset + 6];
      ci = (ci & and) | (or &(~and));
      avail_out->tab_registers[sdb_parent] = ci;
      memcpy(rsp, opcode, req_length);
      bytes_per_pixel = req_length;
    }
  } break;
  case MODBUS_FC_WRITE_AND_READ_REGISTERS: {
    int iov = (opcode[offset + 3] << 8) + opcode[offset + 4];
    uint16_t link_section_name = (opcode[offset + 5] << 8) + opcode[offset + 6];
    int nb_write = (opcode[offset + 7] << 8) + opcode[offset + 8];
    int nb_write_bytes = opcode[offset + 9];
    int sdb_parent = sockfd - avail_out->p;
    int list = link_section_name - avail_out->p;
    if (nb_write < 1 || MODBUS_MAX_WR_WRITE_REGISTERS < nb_write || iov < 1 ||
        MODBUS_MAX_WR_READ_REGISTERS < iov || nb_write_bytes != nb_write * 2) {
      bytes_per_pixel = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE,
          "Illegal nb of values (W%d, R%d) in write_and_read_registers (max "
          "W%d, R%d)\n",
          nb_write, iov, MODBUS_MAX_WR_WRITE_REGISTERS,
          MODBUS_MAX_WR_READ_REGISTERS);
    } else if (sdb_parent < 0 || (sdb_parent + iov) > avail_out->tag_value ||
               sdb_parent < 0 || (list + nb_write) > avail_out->tag_value) {
      bytes_per_pixel = response_exception(
          ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, rsp, FALSE,
          "Illegal data read address 0x%0X or write address 0x%0X "
          "write_and_read_registers\n",
          sdb_parent < 0 ? sockfd : sockfd + iov,
          list < 0 ? link_section_name : link_section_name + nb_write);
    } else {
      int i, message;
      bytes_per_pixel = ctx->backend->build_response_basis(&sft, rsp);
      rsp[bytes_per_pixel++] = iov << 1; /* Write first.
10 and 11 are the offset of the first values to write */
      for (i = list, message = 10; i < list + nb_write; i++, message += 2) {
        avail_out->tab_registers[i] =
            (opcode[offset + message] << 8) + opcode[offset + message + 1];
      } /* and read the data for the response */
      for (i = sdb_parent; i < sdb_parent + iov; i++) {
        rsp[bytes_per_pixel++] = avail_out->tab_registers[i] >> 8;
        rsp[bytes_per_pixel++] = avail_out->tab_registers[i] & 0xFF;
      }
    }
  } break;
  default:
    bytes_per_pixel = response_exception(
        ctx, &sft, MODBUS_EXCEPTION_ILLEGAL_FUNCTION, rsp, TRUE,
        "Unknown Modbus function code: 0x%0X\n", clone_info);
    break;
  } /* Suppress any responses when the request was a broadcast */
  return (ctx->backend->backend_type == _MODBUS_BACKEND_TYPE_RTU &&
          slave == MODBUS_BROADCAST_ADDRESS)
             ? 0
             : send_msg(ctx, rsp, bytes_per_pixel);
}