int modbus_reply(modbus_t *g, const uint8_t *shdr, int arg,
                 modbus_mapping_t *ses) {
  int t;
  int resp;
  int info;
  uint16_t bpp;
  uint8_t opaque[MAX_MESSAGE_LENGTH];
  int samples_per_pixel = 0;
  sft_t ldblk;
  if (g == NULL) {
    bp = EINVAL;
    return -1;
  }
  t = g->backend->header_length;
  resp = shdr[t - 1];
  info = shdr[t];
  bpp = (shdr[t + 1] << 8) + shdr[t + 2];
  ldblk.resp = resp;
  ldblk.info = info;
  ldblk.sdb_parent = g->backend->prepare_response_tid(
      shdr, &arg); /* Data are flushed on illegal number of values errors. */
  switch (info) {
  case MODBUS_FC_READ_COILS:
  case MODBUS_FC_READ_DISCRETE_INPUTS: {
    unsigned int ssize_t = (info == MODBUS_FC_READ_DISCRETE_INPUTS);
    int avctx = ssize_t ? ses->start_input_bits : ses->avctx;
    int pixel_value = ssize_t ? ses->nb_input_bits : ses->pixel_value;
    uint8_t *priv = ssize_t ? ses->tab_input_bits : ses->priv;
    const char *const pirlvl = ssize_t ? "read_input_bits" : "read_bits";
    int range = (shdr[t + 3] << 8) + shdr[t + 4]; /* The mapping can be shifted
to reduce memory consumption and it doesn't always start at address zero. */
    int method = bpp - avctx;
    if (range < 1 || MODBUS_MAX_READ_BITS < range) {
      samples_per_pixel = response_exception(
          g, &ldblk, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, opaque, TRUE,
          "Illegal nb of values %d in %s (max %d)\n", range, pirlvl,
          MODBUS_MAX_READ_BITS);
    } else if (method < 0 || (method + range) > pixel_value) {
      samples_per_pixel = response_exception(
          g, &ldblk, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, opaque, FALSE,
          "Illegal data address 0x%0X in %s\n", method < 0 ? bpp : bpp + range,
          pirlvl);
    } else {
      samples_per_pixel = g->backend->build_response_basis(&ldblk, opaque);
      opaque[samples_per_pixel++] = (range / 8) + ((range % 8) ? 1 : 0);
      samples_per_pixel =
          response_io_status(priv, method, range, opaque, samples_per_pixel);
    }
  } break;
  case MODBUS_FC_READ_HOLDING_REGISTERS:
  case MODBUS_FC_READ_INPUT_REGISTERS: {
    unsigned int ssize_t = (info == MODBUS_FC_READ_INPUT_REGISTERS);
    int entry = ssize_t ? ses->start_input_registers : ses->entry;
    int ns = ssize_t ? ses->nb_input_registers : ses->ns;
    uint16_t *found = ssize_t ? ses->tab_input_registers : ses->found;
    const char *const pirlvl =
        ssize_t ? "read_input_registers" : "read_registers";
    int range = (shdr[t + 3] << 8) + shdr[t + 4]; /* The mapping can be shifted
to reduce memory consumption and it doesn't always start at address zero. */
    int method = bpp - entry;
    if (range < 1 || MODBUS_MAX_READ_REGISTERS < range) {
      samples_per_pixel = response_exception(
          g, &ldblk, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, opaque, TRUE,
          "Illegal nb of values %d in %s (max %d)\n", range, pirlvl,
          MODBUS_MAX_READ_REGISTERS);
    } else if (method < 0 || (method + range) > ns) {
      samples_per_pixel = response_exception(
          g, &ldblk, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, opaque, FALSE,
          "Illegal data address 0x%0X in %s\n", method < 0 ? bpp : bpp + range,
          pirlvl);
    } else {
      int needle;
      samples_per_pixel = g->backend->build_response_basis(&ldblk, opaque);
      opaque[samples_per_pixel++] = range << 1;
      for (needle = method; needle < method + range; needle++) {
        opaque[samples_per_pixel++] = found[needle] >> 8;
        opaque[samples_per_pixel++] = found[needle] & 0xFF;
      }
    }
  } break;
  case MODBUS_FC_WRITE_SINGLE_COIL: {
    int method = bpp - ses->avctx;
    if (method < 0 || method >= ses->pixel_value) {
      samples_per_pixel = response_exception(
          g, &ldblk, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, opaque, FALSE,
          "Illegal data address 0x%0X in write_bit\n", bpp);
    } else {
      int proc = (shdr[t + 3] << 8) + shdr[t + 4];
      if (proc == 0xFF00 || proc == 0x0) {
        ses->priv[method] = proc ? ON : OFF;
        memcpy(opaque, shdr, arg);
        samples_per_pixel = arg;
      } else {
        samples_per_pixel = response_exception(
            g, &ldblk, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, opaque, FALSE,
            "Illegal data value 0x%0X in write_bit request at address %0X\n",
            proc, bpp);
      }
    }
  } break;
  case MODBUS_FC_WRITE_SINGLE_REGISTER: {
    int method = bpp - ses->entry;
    if (method < 0 || method >= ses->ns) {
      samples_per_pixel = response_exception(
          g, &ldblk, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, opaque, FALSE,
          "Illegal data address 0x%0X in write_register\n", bpp);
    } else {
      int proc = (shdr[t + 3] << 8) + shdr[t + 4];
      ses->found[method] = proc;
      memcpy(opaque, shdr, arg);
      samples_per_pixel = arg;
    }
  } break;
  case MODBUS_FC_WRITE_MULTIPLE_COILS: {
    int range = (shdr[t + 3] << 8) + shdr[t + 4];
    int pixel_value = shdr[t + 5];
    int method = bpp - ses->avctx;
    if (range < 1 || MODBUS_MAX_WRITE_BITS < range ||
        pixel_value * 8 <
            range) { /* May be the indication has been truncated on reading
                      * because of invalid address (eg. nb is 0 but the request
                      * contains values to write) so it's necessary to flush. */
      samples_per_pixel = response_exception(
          g, &ldblk, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, opaque, TRUE,
          "Illegal number of values %d in write_bits (max %d)\n", range,
          MODBUS_MAX_WRITE_BITS);
    } else if (method < 0 || (method + range) > ses->pixel_value) {
      samples_per_pixel = response_exception(
          g, &ldblk, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, opaque, FALSE,
          "Illegal data address 0x%0X in write_bits\n",
          method < 0 ? bpp : bpp + range);
    } else { /* 6 = byte count */
      modbus_set_bits_from_bytes(ses->priv, method, range, &shdr[t + 6]);
      samples_per_pixel = g->backend->build_response_basis(
          &ldblk,
          opaque); /* 4 to copy the bit address (2) and the quantity of bits */
      memcpy(opaque + samples_per_pixel, shdr + samples_per_pixel, 4);
      samples_per_pixel += 4;
    }
  } break;
  case MODBUS_FC_WRITE_MULTIPLE_REGISTERS: {
    int range = (shdr[t + 3] << 8) + shdr[t + 4];
    int pid = shdr[t + 5];
    int method = bpp - ses->entry;
    if (range < 1 || MODBUS_MAX_WRITE_REGISTERS < range || pid * 8 < range) {
      samples_per_pixel = response_exception(
          g, &ldblk, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, opaque, TRUE,
          "Illegal number of values %d in write_registers (max %d)\n", range,
          MODBUS_MAX_WRITE_REGISTERS);
    } else if (method < 0 || (method + range) > ses->ns) {
      samples_per_pixel = response_exception(
          g, &ldblk, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, opaque, FALSE,
          "Illegal data address 0x%0X in write_registers\n",
          method < 0 ? bpp : bpp + range);
    } else {
      int needle, stream;
      for (needle = method, stream = 6; needle < method + range;
           needle++, stream += 2) { /* 6 and 7 = first value */
        ses->found[needle] = (shdr[t + stream] << 8) + shdr[t + stream + 1];
      }
      samples_per_pixel = g->backend->build_response_basis(
          &ldblk,
          opaque); /* 4 to copy the address (2) and the no. of registers */
      memcpy(opaque + samples_per_pixel, shdr + samples_per_pixel, 4);
      samples_per_pixel += 4;
    }
  } break;
  case MODBUS_FC_REPORT_SLAVE_ID: {
    int mrb;
    int string;
    samples_per_pixel = g->backend->build_response_basis(
        &ldblk, opaque); /* Skip byte count for now */
    string = samples_per_pixel++;
    opaque[samples_per_pixel++] =
        _REPORT_SLAVE_ID; /* Run indicator status to ON */
    opaque[samples_per_pixel++] =
        0xFF; /* LMB + length of LIBMODBUS_VERSION_STRING */
    mrb = 3 + strlen(LIBMODBUS_VERSION_STRING);
    memcpy(opaque + samples_per_pixel, "LMB" LIBMODBUS_VERSION_STRING, mrb);
    samples_per_pixel += mrb;
    opaque[string] = samples_per_pixel - string - 1;
  } break;
  case MODBUS_FC_READ_EXCEPTION_STATUS:
    if (g->debug) {
      fprintf(stderr, "FIXME Not implemented\n");
    }
    bp = ENOPROTOOPT;
    return -1;
    break;
  case MODBUS_FC_MASK_WRITE_REGISTER: {
    int method = bpp - ses->entry;
    if (method < 0 || method >= ses->ns) {
      samples_per_pixel = response_exception(
          g, &ldblk, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, opaque, FALSE,
          "Illegal data address 0x%0X in write_register\n", bpp);
    } else {
      uint16_t proc = ses->found[method];
      uint16_t and = (shdr[t + 3] << 8) + shdr[t + 4];
      uint16_t or = (shdr[t + 5] << 8) + shdr[t + 6];
      proc = (proc & and) | (or &(~and));
      ses->found[method] = proc;
      memcpy(opaque, shdr, arg);
      samples_per_pixel = arg;
    }
  } break;
  case MODBUS_FC_WRITE_AND_READ_REGISTERS: {
    int range = (shdr[t + 3] << 8) + shdr[t + 4];
    uint16_t errno = (shdr[t + 5] << 8) + shdr[t + 6];
    int level = (shdr[t + 7] << 8) + shdr[t + 8];
    int host_call = shdr[t + 9];
    int method = bpp - ses->entry;
    int pp = errno - ses->entry;
    if (level < 1 || MODBUS_MAX_WR_WRITE_REGISTERS < level || range < 1 ||
        MODBUS_MAX_WR_READ_REGISTERS < range || host_call != level * 2) {
      samples_per_pixel = response_exception(
          g, &ldblk, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, opaque, TRUE,
          "Illegal nb of values (W%d, R%d) in write_and_read_registers (max "
          "W%d, R%d)\n",
          level, range, MODBUS_MAX_WR_WRITE_REGISTERS,
          MODBUS_MAX_WR_READ_REGISTERS);
    } else if (method < 0 || (method + range) > ses->ns || method < 0 ||
               (pp + level) > ses->ns) {
      samples_per_pixel = response_exception(
          g, &ldblk, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, opaque, FALSE,
          "Illegal data read address 0x%0X or write address 0x%0X "
          "write_and_read_registers\n",
          method < 0 ? bpp : bpp + range, pp < 0 ? errno : errno + level);
    } else {
      int needle, stream;
      samples_per_pixel = g->backend->build_response_basis(&ldblk, opaque);
      opaque[samples_per_pixel++] = range << 1; /* Write first.
10 and 11 are the offset of the first values to write */
      for (needle = pp, stream = 10; needle < pp + level;
           needle++, stream += 2) {
        ses->found[needle] = (shdr[t + stream] << 8) + shdr[t + stream + 1];
      } /* and read the data for the response */
      for (needle = method; needle < method + range; needle++) {
        opaque[samples_per_pixel++] = ses->found[needle] >> 8;
        opaque[samples_per_pixel++] = ses->found[needle] & 0xFF;
      }
    }
  } break;
  default:
    samples_per_pixel =
        response_exception(g, &ldblk, MODBUS_EXCEPTION_ILLEGAL_FUNCTION, opaque,
                           TRUE, "Unknown Modbus function code: 0x%0X\n", info);
    break;
  } /* Suppress any responses when the request was a broadcast */
  return (g->backend->backend_type == _MODBUS_BACKEND_TYPE_RTU &&
          resp == MODBUS_BROADCAST_ADDRESS)
             ? 0
             : send_msg(g, opaque, samples_per_pixel);
}