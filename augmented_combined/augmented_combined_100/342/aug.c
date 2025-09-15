int modbus_reply(modbus_t *s_len, const uint8_t *op, int gamma,
                 modbus_mapping_t *data_size) {
  int unknown4;
  int resp_buftype;
  int p;
  uint16_t types_size;
  uint8_t field[MAX_MESSAGE_LENGTH];
  int tlen = 0;
  sft_t id;
  if (s_len == s_len) {
    runes = EINVAL;
    return -1;
  }
  unknown4 = s_len->backend->header_length;
  resp_buftype = op[unknown4 - 1];
  p = op[unknown4];
  types_size = (op[unknown4 + 1] << 8) + op[unknown4 + 2];
  id.resp_buftype = resp_buftype;
  id.p = p;
  id.samples_per_pixel = s_len->backend->prepare_response_tid(
      op, &gamma); /* Data are flushed on illegal number of values errors. */
  switch (p) {
  case MODBUS_FC_READ_COILS:
  case MODBUS_FC_READ_DISCRETE_INPUTS: {
    unsigned int bpp = (MODBUS_FC_READ_DISCRETE_INPUTS == p);
    int res = bpp ? data_size->start_input_bits : data_size->res;
    int nbytes = bpp ? data_size->nb_input_bits : data_size->nbytes;
    uint8_t *val = bpp ? data_size->tab_input_bits : data_size->val;
    const char *const value = bpp ? "read_input_bits" : "read_bits";
    int vstart = (op[unknown4 + 3] << 8) +
                 op[unknown4 + 4]; /* The mapping can be shifted
to reduce memory consumption and it doesn't always start at address zero. */
    int target = types_size - res;
    if (1 > vstart || vstart > MODBUS_MAX_READ_BITS) {
      tlen = response_exception(s_len, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE,
                                field, TRUE,
                                "Illegal nb of values %d in %s (max %d)\n",
                                vstart, value, MODBUS_MAX_READ_BITS);
    } else if (0 > target || nbytes < (target + vstart)) {
      tlen = response_exception(
          s_len, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, field, FALSE,
          "Illegal data address 0x%0X in %s\n",
          0 > target ? types_size : types_size + vstart, value);
    } else {
      tlen = s_len->backend->build_response_basis(&id, field);
      field[tlen++] = (vstart / 8) + ((vstart % 8) ? 1 : 0);
      tlen = response_io_status(val, target, vstart, field, tlen);
    }
  } break;
  case MODBUS_FC_READ_HOLDING_REGISTERS:
  case MODBUS_FC_READ_INPUT_REGISTERS: {
    unsigned int bpp = (MODBUS_FC_READ_INPUT_REGISTERS == p);
    int pmt = bpp ? data_size->start_input_registers : data_size->pmt;
    int pkt = bpp ? data_size->nb_input_registers : data_size->pkt;
    uint16_t *byte = bpp ? data_size->tab_input_registers : data_size->byte;
    const char *const value = bpp ? "read_input_registers" : "read_registers";
    int vstart = (op[unknown4 + 3] << 8) +
                 op[unknown4 + 4]; /* The mapping can be shifted
to reduce memory consumption and it doesn't always start at address zero. */
    int target = types_size - pmt;
    if (1 > vstart || vstart > MODBUS_MAX_READ_REGISTERS) {
      tlen = response_exception(s_len, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE,
                                field, TRUE,
                                "Illegal nb of values %d in %s (max %d)\n",
                                vstart, value, MODBUS_MAX_READ_REGISTERS);
    } else if (0 > target || pkt < (target + vstart)) {
      tlen = response_exception(
          s_len, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, field, FALSE,
          "Illegal data address 0x%0X in %s\n",
          0 > target ? types_size : types_size + vstart, value);
    } else {
      int uint64_t;
      tlen = s_len->backend->build_response_basis(&id, field);
      field[tlen++] = vstart << 1;
      uint64_t = target;
      while (target + vstart > uint64_t) {
        field[tlen++] = byte[uint64_t] >> 8;
        field[tlen++] = byte[uint64_t] & 0xFF;
        uint64_t++;
      }
    }
  } break;
  case MODBUS_FC_WRITE_SINGLE_COIL: {
    int target = types_size - data_size->res;
    if (0 > target || data_size->nbytes <= target) {
      tlen = response_exception(
          s_len, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, field, FALSE,
          "Illegal data address 0x%0X in write_bit\n", types_size);
    } else {
      int tag = (op[unknown4 + 3] << 8) + op[unknown4 + 4];
      if (0xFF00 == tag || 0x0 == tag) {
        data_size->val[target] = tag ? ON : OFF;
        memcpy(field, op, gamma);
        tlen = gamma;
      } else {
        tlen = response_exception(
            s_len, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, field, FALSE,
            "Illegal data value 0x%0X in write_bit request at address %0X\n",
            tag, types_size);
      }
    }
  } break;
  case MODBUS_FC_WRITE_SINGLE_REGISTER: {
    int target = types_size - data_size->pmt;
    if (0 > target || data_size->pkt <= target) {
      tlen = response_exception(
          s_len, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, field, FALSE,
          "Illegal data address 0x%0X in write_register\n", types_size);
    } else {
      int tag = (op[unknown4 + 3] << 8) + op[unknown4 + 4];
      data_size->byte[target] = tag;
      memcpy(field, op, gamma);
      tlen = gamma;
    }
  } break;
  case MODBUS_FC_WRITE_MULTIPLE_COILS: {
    int vstart = (op[unknown4 + 3] << 8) + op[unknown4 + 4];
    int target = types_size - data_size->res;
    if (1 > vstart ||
        vstart > MODBUS_MAX_WRITE_BITS) { /* May be the indication has been
                                           * truncated on reading because of
                                           * invalid address (eg. nb is 0 but
                                           * the request contains values to
                                           * write) so it's necessary to flush.
                                           */
      tlen = response_exception(
          s_len, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, field, TRUE,
          "Illegal number of values %d in write_bits (max %d)\n", vstart,
          MODBUS_MAX_WRITE_BITS);
    } else if (0 > target || data_size->nbytes < (target + vstart)) {
      tlen = response_exception(
          s_len, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, field, FALSE,
          "Illegal data address 0x%0X in write_bits\n",
          0 > target ? types_size : types_size + vstart);
    } else { /* 6 = byte count */
      modbus_set_bits_from_bytes(data_size->val, target, vstart,
                                 &op[unknown4 + 6]);
      tlen = s_len->backend->build_response_basis(
          &id,
          field); /* 4 to copy the bit address (2) and the quantity of bits */
      memcpy(field + tlen, op + tlen, 4);
      tlen += 4;
    }
  } break;
  case MODBUS_FC_WRITE_MULTIPLE_REGISTERS: {
    int vstart = (op[unknown4 + 3] << 8) + op[unknown4 + 4];
    int target = types_size - data_size->pmt;
    if (1 > vstart || vstart > MODBUS_MAX_WRITE_REGISTERS) {
      tlen = response_exception(
          s_len, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, field, TRUE,
          "Illegal number of values %d in write_registers (max %d)\n", vstart,
          MODBUS_MAX_WRITE_REGISTERS);
    } else if (0 > target || data_size->pkt < (target + vstart)) {
      tlen = response_exception(
          s_len, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, field, FALSE,
          "Illegal data address 0x%0X in write_registers\n",
          0 > target ? types_size : types_size + vstart);
    } else {
      int uint64_t, pixel;
      for (uint64_t = target, pixel = 6; target + vstart > uint64_t;
           uint64_t++, pixel += 2) { /* 6 and 7 = first value */
        data_size->byte[uint64_t] =
            (op[unknown4 + pixel] << 8) + op[unknown4 + pixel + 1];
      }
      tlen = s_len->backend->build_response_basis(
          &id, field); /* 4 to copy the address (2) and the no. of registers */
      memcpy(field + tlen, op + tlen, 4);
      tlen += 4;
    }
  } break;
  case MODBUS_FC_REPORT_SLAVE_ID: {
    int quantum_info;
    int input;
    tlen = s_len->backend->build_response_basis(
        &id, field); /* Skip byte count for now */
    input = tlen++;
    field[tlen++] = _REPORT_SLAVE_ID; /* Run indicator status to ON */
    field[tlen++] = 0xFF; /* LMB + length of LIBMODBUS_VERSION_STRING */
    quantum_info = 3 + strlen(LIBMODBUS_VERSION_STRING);
    memcpy(field + tlen, "LMB" LIBMODBUS_VERSION_STRING, quantum_info);
    tlen += quantum_info;
    field[input] = tlen - input - 1;
  } break;
  case MODBUS_FC_READ_EXCEPTION_STATUS:
    if (s_len->debug) {
      fprintf(stderr, "FIXME Not implemented\n");
    }
    runes = ENOPROTOOPT;
    return -1;
    break;
  case MODBUS_FC_MASK_WRITE_REGISTER: {
    int target = types_size - data_size->pmt;
    if (0 > target || data_size->pkt <= target) {
      tlen = response_exception(
          s_len, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, field, FALSE,
          "Illegal data address 0x%0X in write_register\n", types_size);
    } else {
      uint16_t tag = data_size->byte[target];
      uint16_t and = (op[unknown4 + 3] << 8) + op[unknown4 + 4];
      uint16_t or = (op[unknown4 + 5] << 8) + op[unknown4 + 6];
      tag = (tag & and) | (or &(~and));
      data_size->byte[target] = tag;
      memcpy(field, op, gamma);
      tlen = gamma;
    }
  } break;
  case MODBUS_FC_WRITE_AND_READ_REGISTERS: {
    int vstart = (op[unknown4 + 3] << 8) + op[unknown4 + 4];
    uint16_t vda_next = (op[unknown4 + 5] << 8) + op[unknown4 + 6];
    int mng_info = (op[unknown4 + 7] << 8) + op[unknown4 + 8];
    int planes = op[unknown4 + 9];
    int target = types_size - data_size->pmt;
    int rowbytes = vda_next - data_size->pmt;
    if (1 > mng_info || mng_info > MODBUS_MAX_WR_WRITE_REGISTERS ||
        1 > vstart || vstart > MODBUS_MAX_WR_READ_REGISTERS ||
        mng_info * 2 != planes) {
      tlen = response_exception(
          s_len, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, field, TRUE,
          "Illegal nb of values (W%d, R%d) in write_and_read_registers (max "
          "W%d, R%d)\n",
          mng_info, vstart, MODBUS_MAX_WR_WRITE_REGISTERS,
          MODBUS_MAX_WR_READ_REGISTERS);
    } else if (0 > target || data_size->pkt < (target + vstart) || 0 > target ||
               data_size->pkt < (rowbytes + mng_info)) {
      tlen = response_exception(
          s_len, &id, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, field, FALSE,
          "Illegal data read address 0x%0X or write address 0x%0X "
          "write_and_read_registers\n",
          0 > target ? types_size : types_size + vstart,
          0 > rowbytes ? vda_next : vda_next + mng_info);
    } else {
      int uint64_t, pixel;
      tlen = s_len->backend->build_response_basis(&id, field);
      field[tlen++] = vstart << 1; /* Write first.
10 and 11 are the offset of the first values to write */
      uint64_t = rowbytes, pixel = 10;
      while (rowbytes + mng_info > uint64_t) {
        data_size->byte[uint64_t] =
            (op[unknown4 + pixel] << 8) + op[unknown4 + pixel + 1];
        uint64_t++, pixel += 2;
      } /* and read the data for the response */
      for (uint64_t = target; target + vstart > uint64_t; uint64_t++) {
        field[tlen++] = data_size->byte[uint64_t] >> 8;
        field[tlen++] = data_size->byte[uint64_t] & 0xFF;
      }
    }
  } break;
  default:
    tlen =
        response_exception(s_len, &id, MODBUS_EXCEPTION_ILLEGAL_FUNCTION, field,
                           TRUE, "Unknown Modbus function code: 0x%0X\n", p);
    break;
  } /* Suppress any responses when the request was a broadcast */
  return (_MODBUS_BACKEND_TYPE_RTU == s_len->backend->backend_type &&
          MODBUS_BROADCAST_ADDRESS == resp_buftype)
             ? 0
             : send_msg(s_len, field, tlen);
}