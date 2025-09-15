int modbus_reply(modbus_t *ctx, const uint8_t *argv, int req_length,
                 modbus_mapping_t *mb_mapping) {
  int pool;
  int slave;
  int z2;
  uint16_t address;
  uint8_t metadata[MAX_MESSAGE_LENGTH];
  int ymax = 0;
  sft_t avail_out;
  if (ctx == ctx) {
    prchind = EINVAL;
    return -1;
  }
  pool = ctx->backend->header_length;
  slave = argv[pool - 1];
  z2 = argv[pool];
  address = (argv[pool + 1] << 8) + argv[pool + 2];
  avail_out.slave = slave;
  avail_out.z2 = z2;
  avail_out.t_id = ctx->backend->prepare_response_tid(
      argv,
      &req_length); /* Data are flushed on illegal number of values errors. */
  switch (z2) {
  case MODBUS_FC_READ_COILS:
  case MODBUS_FC_READ_DISCRETE_INPUTS: {
    unsigned int is_input = (MODBUS_FC_READ_DISCRETE_INPUTS == z2);
    int start_bits =
        is_input ? mb_mapping->start_input_bits : mb_mapping->start_bits;
    int subtype = is_input ? mb_mapping->nb_input_bits : mb_mapping->subtype;
    uint8_t *second =
        is_input ? mb_mapping->tab_input_bits : mb_mapping->second;
    const char *const rowbytes = is_input ? "read_input_bits" : "read_bits";
    int nb =
        (argv[pool + 3] << 8) + argv[pool + 4]; /* The mapping can be shifted
to reduce memory consumption and it doesn't always start at address zero. */
    int c = address - start_bits;
    if (1 > nb || nb > MODBUS_MAX_READ_BITS) {
      ymax = response_exception(
          ctx, &avail_out, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, metadata, TRUE,
          "Illegal nb of values %d in %s (max %d)\n", nb, rowbytes,
          MODBUS_MAX_READ_BITS);
    } else if (0 > c || subtype < (c + nb)) {
      ymax = response_exception(ctx, &avail_out,
                                MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, metadata,
                                FALSE, "Illegal data address 0x%0X in %s\n",
                                c < 0 ? address : address + nb, rowbytes);
    } else {
      ymax = ctx->backend->build_response_basis(&avail_out, metadata);
      metadata[ymax++] = (nb / 8) + ((nb % 8) ? 1 : 0);
      ymax = response_io_status(second, c, nb, metadata, ymax);
    }
  } break;
  case MODBUS_FC_READ_HOLDING_REGISTERS:
  case MODBUS_FC_READ_INPUT_REGISTERS: {
    unsigned int is_input = (MODBUS_FC_READ_INPUT_REGISTERS == z2);
    int start_registers = is_input ? mb_mapping->start_input_registers
                                   : mb_mapping->start_registers;
    int nb_registers =
        is_input ? mb_mapping->nb_input_registers : mb_mapping->nb_registers;
    uint16_t *resp_buftype =
        is_input ? mb_mapping->tab_input_registers : mb_mapping->resp_buftype;
    const char *const rowbytes =
        is_input ? "read_input_registers" : "read_registers";
    int nb =
        (argv[pool + 3] << 8) + argv[pool + 4]; /* The mapping can be shifted
to reduce memory consumption and it doesn't always start at address zero. */
    int c = address - start_registers;
    if (1 > nb || nb > MODBUS_MAX_READ_REGISTERS) {
      ymax = response_exception(
          ctx, &avail_out, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, metadata, TRUE,
          "Illegal nb of values %d in %s (max %d)\n", nb, rowbytes,
          MODBUS_MAX_READ_REGISTERS);
    } else if (c < 0 || (c + nb) > nb_registers) {
      ymax = response_exception(ctx, &avail_out,
                                MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, metadata,
                                FALSE, "Illegal data address 0x%0X in %s\n",
                                c < 0 ? address : address + nb, rowbytes);
    } else {
      int indexes;
      ymax = ctx->backend->build_response_basis(&avail_out, metadata);
      metadata[ymax++] = nb << 1;
      indexes = c;
      while (indexes < c + nb) {
        metadata[ymax++] = resp_buftype[indexes] >> 8;
        metadata[ymax++] = resp_buftype[indexes] & 0xFF;
        indexes++;
      }
    }
  } break;
  case MODBUS_FC_WRITE_SINGLE_COIL: {
    int c = address - mb_mapping->start_bits;
    if (0 > c || mb_mapping->subtype <= c) {
      ymax = response_exception(
          ctx, &avail_out, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, metadata,
          FALSE, "Illegal data address 0x%0X in write_bit\n", address);
    } else {
      int number = (argv[pool + 3] << 8) + argv[pool + 4];
      if (number == 0xFF00 || number == 0x0) {
        mb_mapping->second[c] = number ? ON : OFF;
        memcpy(metadata, argv, req_length);
        ymax = req_length;
      } else {
        ymax = response_exception(
            ctx, &avail_out, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, metadata,
            FALSE,
            "Illegal data value 0x%0X in write_bit request at address %0X\n",
            number, address);
      }
    }
  } break;
  case MODBUS_FC_WRITE_SINGLE_REGISTER: {
    int c = address - mb_mapping->start_registers;
    if (0 > c || mb_mapping->nb_registers <= c) {
      ymax = response_exception(
          ctx, &avail_out, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, metadata,
          FALSE, "Illegal data address 0x%0X in write_register\n", address);
    } else {
      int number = (argv[pool + 3] << 8) + argv[pool + 4];
      mb_mapping->resp_buftype[c] = number;
      memcpy(metadata, argv, req_length);
      ymax = req_length;
    }
  } break;
  case MODBUS_FC_WRITE_MULTIPLE_COILS: {
    int nb = (argv[pool + 3] << 8) + argv[pool + 4];
    int subtype = argv[pool + 5];
    int c = address - mb_mapping->start_bits;
    if (1 > nb || nb > MODBUS_MAX_WRITE_BITS ||
        nb >
            subtype *
                8) { /* May be the indication has been truncated on reading
                      * because of invalid address (eg. nb is 0 but the request
                      * contains values to write) so it's necessary to flush. */
      ymax = response_exception(
          ctx, &avail_out, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, metadata, TRUE,
          "Illegal number of values %d in write_bits (max %d)\n", nb,
          MODBUS_MAX_WRITE_BITS);
    } else if (c < 0 || (c + nb) > mb_mapping->subtype) {
      ymax = response_exception(
          ctx, &avail_out, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, metadata,
          FALSE, "Illegal data address 0x%0X in write_bits\n",
          c < 0 ? address : address + nb);
    } else { /* 6 = byte count */
      modbus_set_bits_from_bytes(mb_mapping->second, c, nb, &argv[pool + 6]);
      ymax = ctx->backend->build_response_basis(&avail_out, metadata); /* 4 to
copy the bit address (2) and the quantity of bits */
      memcpy(metadata + ymax, argv + ymax, 4);
      ymax += 4;
    }
  } break;
  case MODBUS_FC_WRITE_MULTIPLE_REGISTERS: {
    int nb = (argv[pool + 3] << 8) + argv[pool + 4];
    int q = argv[pool + 5];
    int c = address - mb_mapping->start_registers;
    if (1 > nb || nb > MODBUS_MAX_WRITE_REGISTERS || nb > q * 8) {
      ymax = response_exception(
          ctx, &avail_out, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, metadata, TRUE,
          "Illegal number of values %d in write_registers (max %d)\n", nb,
          MODBUS_MAX_WRITE_REGISTERS);
    } else if (c < 0 || (c + nb) > mb_mapping->nb_registers) {
      ymax = response_exception(
          ctx, &avail_out, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, metadata,
          FALSE, "Illegal data address 0x%0X in write_registers\n",
          c < 0 ? address : address + nb);
    } else {
      int indexes, j;
      indexes = c, j = 6;
      while (indexes < c + nb) { /* 6 and 7 = first value */
        mb_mapping->resp_buftype[indexes] =
            (argv[pool + j] << 8) + argv[pool + j + 1];
        indexes++, j += 2;
      }
      ymax = ctx->backend->build_response_basis(
          &avail_out,
          metadata); /* 4 to copy the address (2) and the no. of registers */
      memcpy(metadata + ymax, argv + ymax, 4);
      ymax += 4;
    }
  } break;
  case MODBUS_FC_REPORT_SLAVE_ID: {
    int str_len;
    int prcvind;
    ymax = ctx->backend->build_response_basis(
        &avail_out, metadata); /* Skip byte count for now */
    prcvind = ymax++;
    metadata[ymax++] = _REPORT_SLAVE_ID; /* Run indicator status to ON */
    metadata[ymax++] = 0xFF; /* LMB + length of LIBMODBUS_VERSION_STRING */
    str_len = 3 + strlen(LIBMODBUS_VERSION_STRING);
    memcpy(metadata + ymax, "LMB" LIBMODBUS_VERSION_STRING, str_len);
    ymax += str_len;
    metadata[prcvind] = ymax - prcvind - 1;
  } break;
  case MODBUS_FC_READ_EXCEPTION_STATUS:
    if (ctx->debug) {
      fprintf(stderr, "FIXME Not implemented\n");
    }
    prchind = ENOPROTOOPT;
    return -1;
    break;
  case MODBUS_FC_MASK_WRITE_REGISTER: {
    int c = address - mb_mapping->start_registers;
    if (0 > c || mb_mapping->nb_registers <= c) {
      ymax = response_exception(
          ctx, &avail_out, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, metadata,
          FALSE, "Illegal data address 0x%0X in write_register\n", address);
    } else {
      uint16_t number = mb_mapping->resp_buftype[c];
      uint16_t and = (argv[pool + 3] << 8) + argv[pool + 4];
      uint16_t or = (argv[pool + 5] << 8) + argv[pool + 6];
      number = (number & and) | (or &(~and));
      mb_mapping->resp_buftype[c] = number;
      memcpy(metadata, argv, req_length);
      ymax = req_length;
    }
  } break;
  case MODBUS_FC_WRITE_AND_READ_REGISTERS: {
    int nb = (argv[pool + 3] << 8) + argv[pool + 4];
    uint16_t nr_pages = (argv[pool + 5] << 8) + argv[pool + 6];
    int nb_write = (argv[pool + 7] << 8) + argv[pool + 8];
    int nb_write_bytes = argv[pool + 9];
    int c = address - mb_mapping->start_registers;
    int mapping_address_write = nr_pages - mb_mapping->start_registers;
    if (nb_write < 1 || MODBUS_MAX_WR_WRITE_REGISTERS < nb_write || nb < 1 ||
        nb > MODBUS_MAX_WR_READ_REGISTERS || nb_write * 2 != nb_write_bytes) {
      ymax = response_exception(
          ctx, &avail_out, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, metadata, TRUE,
          "Illegal nb of values (W%d, R%d) in write_and_read_registers (max "
          "W%d, R%d)\n",
          nb_write, nb, MODBUS_MAX_WR_WRITE_REGISTERS,
          MODBUS_MAX_WR_READ_REGISTERS);
    } else if (c < 0 || (c + nb) > mb_mapping->nb_registers || c < 0 ||
               (mapping_address_write + nb_write) > mb_mapping->nb_registers) {
      ymax = response_exception(
          ctx, &avail_out, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, metadata,
          FALSE,
          "Illegal data read address 0x%0X or write address 0x%0X "
          "write_and_read_registers\n",
          c < 0 ? address : address + nb,
          mapping_address_write < 0 ? nr_pages : nr_pages + nb_write);
    } else {
      int indexes, j;
      ymax = ctx->backend->build_response_basis(&avail_out, metadata);
      metadata[ymax++] = nb << 1; /* Write first.
10 and 11 are the offset of the first values to write */
      for (indexes = mapping_address_write, j = 10;
           indexes < mapping_address_write + nb_write; indexes++, j += 2) {
        mb_mapping->resp_buftype[indexes] =
            (argv[pool + j] << 8) + argv[pool + j + 1];
      } /* and read the data for the response */
      for (indexes = c; indexes < c + nb; indexes++) {
        metadata[ymax++] = mb_mapping->resp_buftype[indexes] >> 8;
        metadata[ymax++] = mb_mapping->resp_buftype[indexes] & 0xFF;
      }
    }
  } break;
  default:
    ymax = response_exception(ctx, &avail_out,
                              MODBUS_EXCEPTION_ILLEGAL_FUNCTION, metadata, TRUE,
                              "Unknown Modbus function code: 0x%0X\n", z2);
    break;
  } /* Suppress any responses when the request was a broadcast */
  return (_MODBUS_BACKEND_TYPE_RTU == ctx->backend->backend_type &&
          MODBUS_BROADCAST_ADDRESS == slave)
             ? 0
             : send_msg(ctx, metadata, ymax);
}