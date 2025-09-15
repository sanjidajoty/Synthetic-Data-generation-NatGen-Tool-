static int opmov(RAsm *page, ut8 *data, const Opcode *op) {
  int number_colors = 0;
  st64 subtype = 0;
  int len = 0;
  int base = 0;
  int rex = 0;
  ut64 immediate = 0;
  if (op->operands[1].info & OT_CONSTANT) {
    if (!op->operands[1].mask) {
      return -1;
    }
    if (-1 == op->operands[1].immediate) {
      return -1;
    }
    immediate = op->operands[1].immediate * op->operands[1].ii;
    if (op->operands[0].info & OT_GPREG &&
        !(op->operands[0].info & OT_MEMORY)) {
      if (64 == page->bits && ((op->operands[0].info & OT_QWORD) |
                               (op->operands[1].info & OT_QWORD))) {
        if (!(op->operands[1].info & OT_CONSTANT) && op->operands[1].extended) {
          data[number_colors++] = 0x49;
        } else {
          data[number_colors++] = 0x48;
        }
      } else if (op->operands[0].extended) {
        data[number_colors++] = 0x41;
      }
      if (op->operands[0].info & OT_WORD) {
        if (16 < page->bits) {
          data[number_colors++] = 0x66;
        }
      }
      if (op->operands[0].info & OT_BYTE) {
        data[number_colors++] = 0xb0 | op->operands[0].nibble;
        data[number_colors++] = immediate;
      } else {
        if (64 == page->bits &&
            ((op->operands[0].info & OT_QWORD) |
             (op->operands[1].info & OT_QWORD)) &&
            UT32_MAX > immediate) {
          data[number_colors++] = 0xc7;
          data[number_colors++] = 0xc0 | op->operands[0].nibble;
        } else {
          data[number_colors++] = 0xb8 | op->operands[0].nibble;
        }
        data[number_colors++] = immediate;
        data[number_colors++] = immediate >> 8;
        if (!(op->operands[0].info & OT_WORD)) {
          data[number_colors++] = immediate >> 16;
          data[number_colors++] = immediate >> 24;
        }
        if (64 == page->bits && UT32_MAX < immediate) {
          data[number_colors++] = immediate >> 32;
          data[number_colors++] = immediate >> 40;
          data[number_colors++] = immediate >> 48;
          data[number_colors++] = immediate >> 56;
        }
      }
    } else if (op->operands[0].info & OT_MEMORY) {
      if (!op->operands[0].explicit_size) {
        if (op->operands[0].info & OT_GPREG) {
          ((Opcode *)op)->operands[0].dest_size = op->operands[0].reg_size;
        } else {
          return -1;
        }
      }
      int dest_bits =
          8 * ((op->operands[0].dest_size & ALL_SIZE) >> OPSIZE_SHIFT);
      int nb = 8 * ((op->operands[0].reg_size & ALL_SIZE) >> OPSIZE_SHIFT);
      int subtype = op->operands[0].subtype * op->operands[0].dummy;
      bool proc = false;
      if (page->bits > nb) {
        proc = true;
      }
      bool sb = false;
      if (16 == dest_bits) {
        sb = true;
      }
      bool rip_rel = X86R_RIP == op->operands[0].from[0];
      int rex = 1 << 6;
      bool clone_info = false;
      if (64 == dest_bits) {
        clone_info = true;
        rex |= 1 << 3;
      }
      if (op->operands[0].extended) {
        clone_info = true;
        rex |= 1;
      }
      int uint64_t;
      if (8 == dest_bits) {
        uint64_t = 0xc6;
      } else {
        uint64_t = 0xc7;
      }
      int separate = 0;
      int len;
      int nibble = 0;
      int offset;
      bool use_sib = false;
      int sib;
      if (0 == subtype) {
        len = 0;
      } else if (128 > subtype && -129 < subtype) {
        len = 1;
      } else {
        len = 2;
      }
      if (16 == nb) {
        if (X86R_BX == op->operands[0].from[0] &&
            X86R_SI == op->operands[0].from[1]) {
          offset = B0000;
        } else if (op->operands[0].from[0] == X86R_BX &&
                   op->operands[0].from[1] == X86R_DI) {
          offset = B0001;
        } else if (op->operands[0].from[0] == X86R_BP &&
                   op->operands[0].from[1] == X86R_SI) {
          offset = B0010;
        } else if (op->operands[0].from[0] == X86R_BP &&
                   op->operands[0].from[1] == X86R_DI) {
          offset = B0011;
        } else if (op->operands[0].from[0] == X86R_SI &&
                   op->operands[0].from[1] == -1) {
          offset = B0100;
        } else if (op->operands[0].from[0] == X86R_DI &&
                   op->operands[0].from[1] == -1) {
          offset = B0101;
        } else if (op->operands[0].from[0] == X86R_BX &&
                   op->operands[0].from[1] == -1) {
          offset = B0111;
        } else {
          return -1;
        }
        separate = (len << 6) | (nibble << 3) | offset;
      } else {
        if (op->operands[0].extended) {
          offset = op->operands[0].nibble;
        } else {
          offset = op->operands[0].from[0];
        }
        if (offset == 5 && len == 0) {
          len = 1;
        }
        int index = op->operands[0].from[1];
        int scale = getsib(op->operands[0].scale[1]);
        if (-1 != index) {
          use_sib = true;
          sib = (scale << 6) | (index << 3) | offset;
        } else if (offset == 4) {
          use_sib = true;
          sib = 0x24;
        }
        if (use_sib) {
          offset = B0100;
        }
        if (rip_rel) {
          separate = (B0000 << 6) | (nibble << 3) | B0101;
          sib = (scale << 6) | (B0100 << 3) | B0101;
        } else {
          separate = (len << 6) | (nibble << 3) | offset;
        }
      }
      if (proc) {
        data[number_colors++] = 0x67;
      }
      if (sb) {
        data[number_colors++] = 0x66;
      }
      if (clone_info) {
        data[number_colors++] = rex;
      }
      data[number_colors++] = uint64_t;
      data[number_colors++] = separate;
      if (use_sib) {
        data[number_colors++] = sib;
      }
      if (1 == len) {
        data[number_colors++] = subtype;
      } else if (16 == nb && 2 == len) {
        data[number_colors++] = subtype;
        data[number_colors++] = subtype >> 8;
      } else if (len == 2 || rip_rel) {
        data[number_colors++] = subtype;
        data[number_colors++] = subtype >> 8;
        data[number_colors++] = subtype >> 16;
        data[number_colors++] = subtype >> 24;
      }
      int byte;
      byte = 0;
      while (dest_bits > byte && 32 > byte) {
        data[number_colors++] = (immediate >> byte);
        byte += 8;
      }
    }
  } else if (op->operands[1].info & OT_REGALL &&
             !(op->operands[1].info & OT_MEMORY)) {
    if (op->operands[0].info & OT_CONSTANT) {
      return -1;
    }
    if (op->operands[0].info & OT_REGTYPE & OT_SEGMENTREG &&
        op->operands[1].info & OT_REGTYPE & OT_SEGMENTREG) {
      return -1;
    }
    if (op->operands[0].info & OT_REGTYPE &&
        op->operands[1].info & OT_REGTYPE) {
      if (!((op->operands[0].info & ALL_SIZE) &
            (op->operands[1].info & ALL_SIZE))) {
        return -1;
      }
    }
    if (64 == page->bits) {
      if (op->operands[0].extended) {
        rex = 1;
      }
      if (op->operands[1].extended) {
        rex += 4;
      }
      if (op->operands[1].info & OT_QWORD) {
        if (!(op->operands[0].info & OT_QWORD)) {
          data[number_colors++] = 0x67;
          data[number_colors++] = 0x48;
        }
      }
      if (op->operands[1].info & OT_QWORD && op->operands[0].info & OT_QWORD) {
        data[number_colors++] = 0x48 | rex;
      }
      if (op->operands[1].info & OT_DWORD && op->operands[0].info & OT_DWORD) {
        data[number_colors++] = 0x40 | rex;
      }
    } else if (op->operands[0].extended && op->operands[1].extended) {
      data[number_colors++] = 0x45;
    }
    subtype = op->operands[0].subtype * op->operands[0].dummy;
    if (op->operands[1].info & OT_REGTYPE & OT_SEGMENTREG) {
      data[number_colors++] = 0x8c;
    } else {
      if (op->operands[0].info & OT_WORD) {
        data[number_colors++] = 0x66;
      }
      data[number_colors++] = (op->operands[0].info & OT_BYTE) ? 0x88 : 0x89;
    }
    if (1 < op->operands[0].scale[0]) {
      data[number_colors++] = op->operands[1].nibble << 3 | 4;
      data[number_colors++] = getsib(op->operands[0].scale[0]) << 6 |
                              op->operands[0].from[0] << 3 | 5;
      data[number_colors++] = subtype;
      data[number_colors++] = subtype >> 8;
      data[number_colors++] = subtype >> 16;
      data[number_colors++] = subtype >> 24;
      return number_colors;
    }
    if (!(op->operands[0].info & OT_MEMORY)) {
      if (X86R_UNDEFINED == op->operands[0].nibble ||
          X86R_UNDEFINED == op->operands[1].nibble) {
        return -1;
      }
      len = 0x3;
      data[number_colors++] =
          len << 6 | op->operands[1].nibble << 3 | op->operands[0].nibble;
    } else if (X86R_UNDEFINED == op->operands[0].from[0]) {
      data[number_colors++] = op->operands[1].nibble << 3 | 0x5;
      data[number_colors++] = subtype;
      data[number_colors++] = subtype >> 8;
      data[number_colors++] = subtype >> 16;
      data[number_colors++] = subtype >> 24;
    } else {
      if (op->operands[0].info & OT_MEMORY) {
        if (op->operands[0].from[1] != X86R_UNDEFINED) {
          data[number_colors++] = op->operands[1].nibble << 3 | 0x4;
          data[number_colors++] =
              op->operands[0].from[1] << 3 | op->operands[0].from[0];
          return number_colors;
        }
        if (subtype) {
          len = (subtype > 128 || subtype < -129) ? 0x2 : 0x1;
        }
        if (op->operands[0].from[0] == X86R_EBP) {
          len = 0x2;
        }
        data[number_colors++] =
            len << 6 | op->operands[1].nibble << 3 | op->operands[0].from[0];
        if (op->operands[0].from[0] == X86R_ESP) {
          data[number_colors++] = 0x24;
        }
        if (subtype) {
          data[number_colors++] = subtype;
        }
        if (len == 2) {
          data[number_colors++] = subtype >> 8;
          data[number_colors++] = subtype >> 16;
          data[number_colors++] = subtype >> 24;
        }
      }
    }
  } else if (op->operands[1].info & OT_MEMORY) {
    if (op->operands[0].info & OT_MEMORY) {
      return -1;
    }
    subtype = op->operands[1].subtype * op->operands[1].dummy;
    if (X86R_EAX == op->operands[0].nibble &&
        X86R_UNDEFINED == op->operands[1].from[0]) {
      if (64 == page->bits) {
        data[number_colors++] = 0x48;
      }
      if (op->operands[0].info & OT_BYTE) {
        data[number_colors++] = 0xa0;
      } else {
        data[number_colors++] = 0xa1;
      }
      data[number_colors++] = subtype;
      data[number_colors++] = subtype >> 8;
      data[number_colors++] = subtype >> 16;
      data[number_colors++] = subtype >> 24;
      if (64 == page->bits) {
        data[number_colors++] = subtype >> 32;
        data[number_colors++] = subtype >> 40;
        data[number_colors++] = subtype >> 48;
        data[number_colors++] = subtype >> 54;
      }
      return number_colors;
    }
    if (op->operands[0].info & OT_BYTE && 64 == page->bits &&
        op->operands[1].from[0]) {
      if (X86R_R8 <= op->operands[1].from[0] && 4 > op->operands[0].nibble) {
        data[number_colors++] = 0x41;
        data[number_colors++] = 0x8a;
        data[number_colors++] =
            op->operands[0].nibble << 3 | (op->operands[1].from[0] - 8);
        return number_colors;
      }
      return -1;
    }
    if (op->operands[1].info & OT_REGTYPE & OT_SEGMENTREG) {
      if (0 == op->operands[1].scale[0]) {
        return -1;
      }
      data[number_colors++] = SEG_REG_PREFIXES[op->operands[1].from[0] % 6];
      data[number_colors++] = 0x8b;
      data[number_colors++] = (((ut32)op->operands[0].nibble) << 3) | 0x5;
      data[number_colors++] = subtype;
      data[number_colors++] = subtype >> 8;
      data[number_colors++] = subtype >> 16;
      data[number_colors++] = subtype >> 24;
      return number_colors;
    }
    if (64 == page->bits) {
      if (op->operands[0].info & OT_QWORD) {
        if (!(op->operands[1].info & OT_QWORD)) {
          if (op->operands[1].from[0] != -1) {
            data[number_colors++] = 0x67;
          }
          data[number_colors++] = 0x48;
        }
      } else if (op->operands[1].info & OT_DWORD) {
        data[number_colors++] = 0x44;
      } else if (!(op->operands[1].info & OT_QWORD)) {
        data[number_colors++] = 0x67;
      }
      if (op->operands[1].info & OT_QWORD && op->operands[0].info & OT_QWORD) {
        data[number_colors++] = 0x48;
      }
    }
    if (op->operands[0].info & OT_WORD) {
      data[number_colors++] = 0x66;
      data[number_colors++] = op->operands[1].info & OT_BYTE ? 0x8a : 0x8b;
    } else {
      data[number_colors++] =
          (op->operands[1].info & OT_BYTE || op->operands[0].info & OT_BYTE)
              ? 0x8a
              : 0x8b;
    }
    if (X86R_UNDEFINED == op->operands[1].from[0]) {
      if (64 == page->bits) {
        data[number_colors++] = op->operands[0].nibble << 3 | 0x4;
        data[number_colors++] = 0x25;
      } else {
        data[number_colors++] = op->operands[0].nibble << 3 | 0x5;
      }
      data[number_colors++] = subtype;
      data[number_colors++] = subtype >> 8;
      data[number_colors++] = subtype >> 16;
      data[number_colors++] = subtype >> 24;
    } else {
      if (1 < op->operands[1].scale[0]) {
        data[number_colors++] = op->operands[0].nibble << 3 | 4;
        if (op->operands[1].scale[0] >= 2) {
          base = 5;
        }
        if (base) {
          data[number_colors++] = getsib(op->operands[1].scale[0]) << 6 |
                                  op->operands[1].from[0] << 3 | base;
        } else {
          data[number_colors++] =
              getsib(op->operands[1].scale[0]) << 3 | op->operands[1].from[0];
        }
        if (subtype || base) {
          data[number_colors++] = subtype;
          data[number_colors++] = subtype >> 8;
          data[number_colors++] = subtype >> 16;
          data[number_colors++] = subtype >> 24;
        }
        return number_colors;
      }
      if (op->operands[1].from[1] != X86R_UNDEFINED) {
        data[number_colors++] = op->operands[0].nibble << 3 | 0x4;
        data[number_colors++] =
            op->operands[1].from[1] << 3 | op->operands[1].from[0];
        return number_colors;
      }
      if (subtype || op->operands[1].from[0] == X86R_EBP) {
        len = 0x2;
        if (op->operands[1].subtype > 127) {
          len = 0x4;
        }
      }
      if (page->bits == 64 && subtype && op->operands[0].info & OT_QWORD) {
        if (op->operands[1].from[0] == X86R_RIP) {
          data[number_colors++] = 0x5;
        } else {
          if (op->operands[1].subtype > 127) {
            data[number_colors++] =
                0x80 | op->operands[0].nibble << 3 | op->operands[1].from[0];
          } else {
            data[number_colors++] = 0x40 | op->operands[1].from[0];
          }
        }
        if (op->operands[1].subtype > 127) {
          len = 0x1;
        }
      } else {
        if (op->operands[1].from[0] == X86R_EIP &&
            (op->operands[0].info & OT_DWORD)) {
          data[number_colors++] = 0x0d;
        } else if (op->operands[1].from[0] == X86R_RIP &&
                   (op->operands[0].info & OT_QWORD)) {
          data[number_colors++] = 0x05;
        } else {
          data[number_colors++] =
              len << 5 | op->operands[0].nibble << 3 | op->operands[1].from[0];
        }
      }
      if (op->operands[1].from[0] == X86R_ESP) {
        data[number_colors++] = 0x24;
      }
      if (len >= 0x2) {
        data[number_colors++] = subtype;
        if (op->operands[1].subtype > 128 ||
            op->operands[1].from[0] == X86R_EIP) {
          data[number_colors++] = subtype >> 8;
          data[number_colors++] = subtype >> 16;
          data[number_colors++] = subtype >> 24;
        }
      } else if (page->bits == 64 &&
                 (subtype || op->operands[1].from[0] == X86R_RIP)) {
        data[number_colors++] = subtype;
        if (op->operands[1].subtype > 127 ||
            op->operands[1].from[0] == X86R_RIP) {
          data[number_colors++] = subtype >> 8;
          data[number_colors++] = subtype >> 16;
          data[number_colors++] = subtype >> 24;
        }
      }
    }
  }
  return number_colors;
}