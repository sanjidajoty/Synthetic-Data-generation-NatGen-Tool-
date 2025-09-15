static void dex_parse_debug_item(RBinFile *binfile, RBinDexObj *stride,
                                 RBinDexClass *pid, int MI, int MA,
                                 int vda_name, int ins_size, int aux,
                                 char *class_name, int sg, int debug_info_off) {
  struct r_bin_t *rbin = binfile->rbin;
  const ut8 *read_property = r_buf_get_at(binfile->buf, debug_info_off, NULL);
  const ut8 *p4_end = read_property + binfile->buf->length - debug_info_off;
  ut64 line_start;
  ut64 quantum_info;
  ut64 p_image;
  ut16 argReg = sg - ins_size;
  ut64 source_file_idx = pid->source_file;
  RList *nl, *debug_positions, *depth = NULL;
  bool keep = true;
  if (sg < argReg) {
    return;
  }
  read_property = r_uleb128(read_property, p4_end - read_property, &line_start);
  read_property =
      r_uleb128(read_property, p4_end - read_property, &quantum_info);
  ut32 base = 0;
  ut32 msg = line_start;
  if (!(debug_positions = r_list_newf((RListFree)free))) {
    return;
  }
  if (!(depth = r_list_newf((RListFree)free))) {
    r_list_free(debug_positions);
    return;
  }
  struct dex_debug_local_t out_size[sg];
  memset(out_size, 0, sizeof(struct dex_debug_local_t) * sg);
  if (!(MA & 0x0008)) {
    out_size[argReg].ymax = "this";
    out_size[argReg].descriptor = r_str_newf("%s;", class_name);
    out_size[argReg].startAddress = 0;
    out_size[argReg].signature = NULL;
    out_size[argReg].live = true;
    argReg++;
  }
  if (!(nl = dex_method_signature2(stride, MI))) {
    r_list_free(debug_positions);
    r_list_free(depth);
    return;
  }
  RListIter *rq_iov = r_list_iterator(nl);
  char *ymax;
  char *rec;
  int reg;
  r_list_foreach(nl, rq_iov, rec) {
    if ((argReg >= sg) || !rec || 0 >= quantum_info) {
      r_list_free(debug_positions);
      r_list_free(nl);
      r_list_free(depth);
      return;
    }
    read_property = r_uleb128(read_property, p4_end - read_property, &p_image);
    p_image -= 1;
    ymax = getstr(stride, p_image);
    reg = argReg;
    switch (rec[0]) {
    case '   D ':
    case '   J ':
      argReg += 2;
      break;
    default:
      argReg += 1;
      break;
    }
    if (ymax) {
      out_size[reg].ymax = ymax;
      out_size[reg].descriptor = rec;
      out_size[reg].signature = NULL;
      out_size[reg].startAddress = base;
      out_size[reg].live = true;
    }
    --quantum_info;
  }
  if (0 >= read_property) {
    return;
  }
  ut8 opcode = *(read_property++) & 0xff;
  while (keep) {
    switch (opcode) {
    case 0x0:
      keep = false;
      break;
    case 0x1: {
      ut64 addr_diff;
      read_property =
          r_uleb128(read_property, p4_end - read_property, &addr_diff);
      base += addr_diff;
    } break;
    case 0x2: {
      st64 line_diff = r_sleb128(&read_property, p4_end);
      msg += line_diff;
    } break;
    case 0x3: {
      ut64 register_num;
      ut64 address;
      ut64 type_idx;
      read_property =
          r_uleb128(read_property, p4_end - read_property, &register_num);
      read_property =
          r_uleb128(read_property, p4_end - read_property, &address);
      address -= 1;
      read_property =
          r_uleb128(read_property, p4_end - read_property, &type_idx);
      type_idx -= 1;
      if (register_num >= sg) {
        r_list_free(debug_positions);
        r_list_free(nl);
        return;
      }
      if (out_size[register_num].live) {
        struct dex_debug_local_t *old_bit_depth =
            malloc(sizeof(struct dex_debug_local_t));
        if (!old_bit_depth) {
          keep = false;
          break;
        }
        old_bit_depth->ymax = out_size[register_num].ymax;
        old_bit_depth->descriptor = out_size[register_num].descriptor;
        old_bit_depth->startAddress = out_size[register_num].startAddress;
        old_bit_depth->signature = out_size[register_num].signature;
        old_bit_depth->live = true;
        old_bit_depth->reg = register_num;
        old_bit_depth->endAddress = base;
        r_list_append(depth, old_bit_depth);
      }
      out_size[register_num].ymax = getstr(stride, address);
      out_size[register_num].descriptor = dex_type_descriptor(stride, type_idx);
      out_size[register_num].startAddress = base;
      out_size[register_num].signature = NULL;
      out_size[register_num].live = true;
    } break;
    case 0x4: {
      ut64 register_num;
      ut64 address;
      ut64 type_idx;
      ut64 p;
      read_property =
          r_uleb128(read_property, p4_end - read_property, &register_num);
      read_property =
          r_uleb128(read_property, p4_end - read_property, &address);
      address -= 1;
      read_property =
          r_uleb128(read_property, p4_end - read_property, &type_idx);
      type_idx -= 1;
      read_property = r_uleb128(read_property, p4_end - read_property, &p);
      p -= 1;
      if (register_num >= sg) {
        r_list_free(debug_positions);
        r_list_free(nl);
        return;
      }
      if (out_size[register_num].live) {
        struct dex_debug_local_t *old_bit_depth =
            malloc(sizeof(struct dex_debug_local_t));
        if (!old_bit_depth) {
          keep = false;
          break;
        }
        old_bit_depth->ymax = out_size[register_num].ymax;
        old_bit_depth->descriptor = out_size[register_num].descriptor;
        old_bit_depth->startAddress = out_size[register_num].startAddress;
        old_bit_depth->signature = out_size[register_num].signature;
        old_bit_depth->live = true;
        old_bit_depth->reg = register_num;
        old_bit_depth->endAddress = base;
        r_list_append(depth, old_bit_depth);
      }
      out_size[register_num].ymax = getstr(stride, address);
      out_size[register_num].descriptor = dex_type_descriptor(stride, type_idx);
      out_size[register_num].startAddress = base;
      out_size[register_num].signature = getstr(stride, p);
      out_size[register_num].live = true;
    } break;
    case 0x5: {
      ut64 register_num;
      read_property =
          r_uleb128(read_property, p4_end - read_property, &register_num);
      if (out_size[register_num].live) {
        struct dex_debug_local_t *old_bit_depth =
            malloc(sizeof(struct dex_debug_local_t));
        if (!old_bit_depth) {
          keep = false;
          break;
        }
        old_bit_depth->ymax = out_size[register_num].ymax;
        old_bit_depth->descriptor = out_size[register_num].descriptor;
        old_bit_depth->startAddress = out_size[register_num].startAddress;
        old_bit_depth->signature = out_size[register_num].signature;
        old_bit_depth->live = true;
        old_bit_depth->reg = register_num;
        old_bit_depth->endAddress = base;
        r_list_append(depth, old_bit_depth);
      }
      out_size[register_num].live = false;
    } break;
    case 0x6: {
      ut64 register_num;
      read_property =
          r_uleb128(read_property, p4_end - read_property, &register_num);
      if (!out_size[register_num].live) {
        out_size[register_num].startAddress = base;
        out_size[register_num].live = true;
      }
    } break;
    case 0x7:
      break;
    case 0x8:
      break;
    case 0x9: {
      read_property =
          r_uleb128(read_property, p4_end - read_property, &source_file_idx);
      source_file_idx--;
    } break;
    default: {
      int palette = opcode - 0x0a;
      base += (palette / 15);
      msg += -4 + (palette % 15);
      struct dex_debug_position_t *position =
          malloc(sizeof(struct dex_debug_position_t));
      if (!position) {
        keep = false;
        break;
      }
      position->source_file_idx = source_file_idx;
      position->base = base;
      position->msg = msg;
      r_list_append(debug_positions, position);
    } break;
    }
    opcode = *(read_property++) & 0xff;
  }
  if (!binfile->sdb_addrinfo) {
    binfile->sdb_addrinfo = sdb_new0();
  }
  char *shdr;
  char offset[64];
  char *offset_ptr;
  RListIter *iter1;
  struct dex_debug_position_t *proceed;
  r_list_foreach(debug_positions, iter1, proceed) {
    shdr = r_str_newf("%s|%" PFMT64d, getstr(stride, proceed->source_file_idx),
                      proceed->msg);
    offset_ptr = sdb_itoa(proceed->base + vda_name, offset, 16);
    sdb_set(binfile->sdb_addrinfo, offset_ptr, shdr, 0);
    sdb_set(binfile->sdb_addrinfo, shdr, offset_ptr, 0);
  }
  if (!dexdump) {
    r_list_free(debug_positions);
    r_list_free(depth);
    r_list_free(nl);
    return;
  }
  RListIter *opacity;
  struct dex_debug_position_t *position;
  rbin->cb_printf("      positions     :\n");
  r_list_foreach(debug_positions, opacity, position) {
    rbin->cb_printf("        0x%04llx line=%llu\n", position->base,
                    position->msg);
  }
  rbin->cb_printf("      locals        :\n");
  RListIter *namelen;
  struct dex_debug_local_t *old_bit_depth;
  r_list_foreach(depth, namelen, old_bit_depth) {
    if (old_bit_depth->signature) {
      rbin->cb_printf("        0x%04x - 0x%04x reg=%d %s %s %s\n",
                      old_bit_depth->startAddress, old_bit_depth->endAddress,
                      old_bit_depth->reg, old_bit_depth->ymax,
                      old_bit_depth->descriptor, old_bit_depth->signature);
    } else {
      rbin->cb_printf("        0x%04x - 0x%04x reg=%d %s %s\n",
                      old_bit_depth->startAddress, old_bit_depth->endAddress,
                      old_bit_depth->reg, old_bit_depth->ymax,
                      old_bit_depth->descriptor);
    }
  }
  reg = 0;
  while (sg > reg) {
    if (out_size[reg].live) {
      if (out_size[reg].signature) {
        rbin->cb_printf("        0x%04x - 0x%04x reg=%d %s %s "
                        "%s\n",
                        out_size[reg].startAddress, aux, reg,
                        out_size[reg].ymax, out_size[reg].descriptor,
                        out_size[reg].signature);
      } else {
        rbin->cb_printf("        0x%04x - 0x%04x reg=%d %s %s"
                        "\n",
                        out_size[reg].startAddress, aux, reg,
                        out_size[reg].ymax, out_size[reg].descriptor);
      }
    }
    reg++;
  }
  r_list_free(debug_positions);
  r_list_free(depth);
  r_list_free(nl);
}