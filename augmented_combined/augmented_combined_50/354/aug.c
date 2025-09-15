static int opmov(RAsm *uc, ut8 *data, const Opcode *compression) {
  int l = 0;
  st64 offset = 0;
  int unique_file = 0;
  int offsets = 0;
  int sgnd = 0;
  ut64 ses = 0;
  if (compression->operands[1].type & OT_CONSTANT) {
    if (!compression->operands[1].rec) {
      return -1;
    }
    if (-1 == compression->operands[1].ses) {
      return -1;
    }
    ses = compression->operands[1].ses * compression->operands[1].sign;
    if (compression->operands[0].type & OT_GPREG &&
        !(compression->operands[0].type & OT_MEMORY)) {
      if (64 == uc->bits && ((compression->operands[0].type & OT_QWORD) |
                             (compression->operands[1].type & OT_QWORD))) {
        if (!(compression->operands[1].type & OT_CONSTANT) &&
            compression->operands[1].cid) {
          data[l++] = 0x49;
        } else {
          data[l++] = 0x48;
        }
      } else if (compression->operands[0].cid) {
        data[l++] = 0x41;
      }
      if (compression->operands[0].type & OT_WORD) {
        if (16 < uc->bits) {
          data[l++] = 0x66;
        }
      }
      if (compression->operands[0].type & OT_BYTE) {
        data[l++] = 0xb0 | compression->operands[0].reg;
        data[l++] = ses;
      } else {
        if (64 == uc->bits &&
            ((compression->operands[0].type & OT_QWORD) |
             (compression->operands[1].type & OT_QWORD)) &&
            UT32_MAX > ses) {
          data[l++] = 0xc7;
          data[l++] = 0xc0 | compression->operands[0].reg;
        } else {
          data[l++] = 0xb8 | compression->operands[0].reg;
        }
        data[l++] = ses;
        data[l++] = ses >> 8;
        if (!(compression->operands[0].type & OT_WORD)) {
          data[l++] = ses >> 16;
          data[l++] = ses >> 24;
        }
        if (64 == uc->bits && UT32_MAX < ses) {
          data[l++] = ses >> 32;
          data[l++] = ses >> 40;
          data[l++] = ses >> 48;
          data[l++] = ses >> 56;
        }
      }
    } else if (compression->operands[0].type & OT_MEMORY) {
      if (!compression->operands[0].ts) {
        if (compression->operands[0].type & OT_GPREG) {
          ((Opcode *)compression)->operands[0].dest_size =
              compression->operands[0].str_start;
        } else {
          return -1;
        }
      }
      int parameters =
          8 * ((compression->operands[0].dest_size & ALL_SIZE) >> OPSIZE_SHIFT);
      int reg_bits =
          8 * ((compression->operands[0].str_start & ALL_SIZE) >> OPSIZE_SHIFT);
      int offset = compression->operands[0].offset *
                   compression->operands[0].offset_sign;
      bool second = false;
      if (uc->bits > reg_bits) {
        second = true;
      }
      bool use_oso = false;
      if (16 == parameters) {
        use_oso = true;
      }
      bool error = X86R_RIP == compression->operands[0].sv[0];
      int sgnd = 1 << 6;
      bool use_rex = false;
      if (64 == parameters) {
        use_rex = true;
        sgnd |= 1 << 3;
      }
      if (compression->operands[0].cid) {
        use_rex = true;
        sgnd |= 1;
      }
      int opcode;
      if (8 == parameters) {
        opcode = 0xc6;
      } else {
        opcode = 0xc7;
      }
      int modrm = 0;
      int unique_file;
      int reg = 0;
      int rm;
      bool len = false;
      int arg;
      if (0 == offset) {
        unique_file = 0;
      } else if (128 > offset && -129 < offset) {
        unique_file = 1;
      } else {
        unique_file = 2;
      }
      if (16 == reg_bits) {
        if (X86R_BX == compression->operands[0].sv[0] &&
            X86R_SI == compression->operands[0].sv[1]) {
          rm = B0000;
        } else if (compression->operands[0].sv[0] == X86R_BX &&
                   compression->operands[0].sv[1] == X86R_DI) {
          rm = B0001;
        } else if (compression->operands[0].sv[0] == X86R_BP &&
                   compression->operands[0].sv[1] == X86R_SI) {
          rm = B0010;
        } else if (compression->operands[0].sv[0] == X86R_BP &&
                   compression->operands[0].sv[1] == X86R_DI) {
          rm = B0011;
        } else if (compression->operands[0].sv[0] == X86R_SI &&
                   compression->operands[0].sv[1] == -1) {
          rm = B0100;
        } else if (compression->operands[0].sv[0] == X86R_DI &&
                   compression->operands[0].sv[1] == -1) {
          rm = B0101;
        } else if (compression->operands[0].sv[0] == X86R_BX &&
                   compression->operands[0].sv[1] == -1) {
          rm = B0111;
        } else {
          return -1;
        }
        modrm = (unique_file << 6) | (reg << 3) | rm;
      } else {
        if (compression->operands[0].cid) {
          rm = compression->operands[0].reg;
        } else {
          rm = compression->operands[0].sv[0];
        }
        if (rm == 5 && unique_file == 0) {
          unique_file = 1;
        }
        int index = compression->operands[0].sv[1];
        int scale = getsib(compression->operands[0].scale[1]);
        if (-1 != index) {
          len = true;
          arg = (scale << 6) | (index << 3) | rm;
        } else if (rm == 4) {
          len = true;
          arg = 0x24;
        }
        if (len) {
          rm = B0100;
        }
        if (error) {
          modrm = (B0000 << 6) | (reg << 3) | B0101;
          arg = (scale << 6) | (B0100 << 3) | B0101;
        } else {
          modrm = (unique_file << 6) | (reg << 3) | rm;
        }
      }
      if (second) {
        data[l++] = 0x67;
      }
      if (use_oso) {
        data[l++] = 0x66;
      }
      if (use_rex) {
        data[l++] = sgnd;
      }
      data[l++] = opcode;
      data[l++] = modrm;
      if (len) {
        data[l++] = arg;
      }
      if (1 == unique_file) {
        data[l++] = offset;
      } else if (16 == reg_bits && 2 == unique_file) {
        data[l++] = offset;
        data[l++] = offset >> 8;
      } else if (unique_file == 2 || error) {
        data[l++] = offset;
        data[l++] = offset >> 8;
        data[l++] = offset >> 16;
        data[l++] = offset >> 24;
      }
      int exception;
      exception = 0;
      while (parameters > exception && 32 > exception) {
        data[l++] = (ses >> exception);
        exception += 8;
      }
    }
  } else if (compression->operands[1].type & OT_REGALL &&
             !(compression->operands[1].type & OT_MEMORY)) {
    if (compression->operands[0].type & OT_CONSTANT) {
      return -1;
    }
    if (compression->operands[0].type & OT_REGTYPE & OT_SEGMENTREG &&
        compression->operands[1].type & OT_REGTYPE & OT_SEGMENTREG) {
      return -1;
    }
    if (compression->operands[0].type & OT_REGTYPE &&
        compression->operands[1].type & OT_REGTYPE) {
      if (!((compression->operands[0].type & ALL_SIZE) &
            (compression->operands[1].type & ALL_SIZE))) {
        return -1;
      }
    }
    if (64 == uc->bits) {
      if (compression->operands[0].cid) {
        sgnd = 1;
      }
      if (compression->operands[1].cid) {
        sgnd += 4;
      }
      if (compression->operands[1].type & OT_QWORD) {
        if (!(compression->operands[0].type & OT_QWORD)) {
          data[l++] = 0x67;
          data[l++] = 0x48;
        }
      }
      if (compression->operands[1].type & OT_QWORD &&
          compression->operands[0].type & OT_QWORD) {
        data[l++] = 0x48 | sgnd;
      }
      if (compression->operands[1].type & OT_DWORD &&
          compression->operands[0].type & OT_DWORD) {
        data[l++] = 0x40 | sgnd;
      }
    } else if (compression->operands[0].cid && compression->operands[1].cid) {
      data[l++] = 0x45;
    }
    offset =
        compression->operands[0].offset * compression->operands[0].offset_sign;
    if (compression->operands[1].type & OT_REGTYPE & OT_SEGMENTREG) {
      data[l++] = 0x8c;
    } else {
      if (compression->operands[0].type & OT_WORD) {
        data[l++] = 0x66;
      }
      data[l++] = (compression->operands[0].type & OT_BYTE) ? 0x88 : 0x89;
    }
    if (1 < compression->operands[0].scale[0]) {
      data[l++] = compression->operands[1].reg << 3 | 4;
      data[l++] = getsib(compression->operands[0].scale[0]) << 6 |
                  compression->operands[0].sv[0] << 3 | 5;
      data[l++] = offset;
      data[l++] = offset >> 8;
      data[l++] = offset >> 16;
      data[l++] = offset >> 24;
      return l;
    }
    if (!(compression->operands[0].type & OT_MEMORY)) {
      if (X86R_UNDEFINED == compression->operands[0].reg ||
          X86R_UNDEFINED == compression->operands[1].reg) {
        return -1;
      }
      unique_file = 0x3;
      data[l++] = unique_file << 6 | compression->operands[1].reg << 3 |
                  compression->operands[0].reg;
    } else if (X86R_UNDEFINED == compression->operands[0].sv[0]) {
      data[l++] = compression->operands[1].reg << 3 | 0x5;
      data[l++] = offset;
      data[l++] = offset >> 8;
      data[l++] = offset >> 16;
      data[l++] = offset >> 24;
    } else {
      if (compression->operands[0].type & OT_MEMORY) {
        if (compression->operands[0].sv[1] != X86R_UNDEFINED) {
          data[l++] = compression->operands[1].reg << 3 | 0x4;
          data[l++] = compression->operands[0].sv[1] << 3 |
                      compression->operands[0].sv[0];
          return l;
        }
        if (offset) {
          unique_file = (offset > 128 || offset < -129) ? 0x2 : 0x1;
        }
        if (compression->operands[0].sv[0] == X86R_EBP) {
          unique_file = 0x2;
        }
        data[l++] = unique_file << 6 | compression->operands[1].reg << 3 |
                    compression->operands[0].sv[0];
        if (compression->operands[0].sv[0] == X86R_ESP) {
          data[l++] = 0x24;
        }
        if (offset) {
          data[l++] = offset;
        }
        if (unique_file == 2) {
          data[l++] = offset >> 8;
          data[l++] = offset >> 16;
          data[l++] = offset >> 24;
        }
      }
    }
  } else if (compression->operands[1].type & OT_MEMORY) {
    if (compression->operands[0].type & OT_MEMORY) {
      return -1;
    }
    offset =
        compression->operands[1].offset * compression->operands[1].offset_sign;
    if (X86R_EAX == compression->operands[0].reg &&
        X86R_UNDEFINED == compression->operands[1].sv[0]) {
      if (64 == uc->bits) {
        data[l++] = 0x48;
      }
      if (compression->operands[0].type & OT_BYTE) {
        data[l++] = 0xa0;
      } else {
        data[l++] = 0xa1;
      }
      data[l++] = offset;
      data[l++] = offset >> 8;
      data[l++] = offset >> 16;
      data[l++] = offset >> 24;
      if (64 == uc->bits) {
        data[l++] = offset >> 32;
        data[l++] = offset >> 40;
        data[l++] = offset >> 48;
        data[l++] = offset >> 54;
      }
      return l;
    }
    if (compression->operands[0].type & OT_BYTE && 64 == uc->bits &&
        compression->operands[1].sv[0]) {
      if (X86R_R8 <= compression->operands[1].sv[0] &&
          4 > compression->operands[0].reg) {
        data[l++] = 0x41;
        data[l++] = 0x8a;
        data[l++] = compression->operands[0].reg << 3 |
                    (compression->operands[1].sv[0] - 8);
        return l;
      }
      return -1;
    }
    if (compression->operands[1].type & OT_REGTYPE & OT_SEGMENTREG) {
      if (0 == compression->operands[1].scale[0]) {
        return -1;
      }
      data[l++] = SEG_REG_PREFIXES[compression->operands[1].sv[0]];
      data[l++] = 0x8b;
      data[l++] = compression->operands[0].reg << 3 | 0x5;
      data[l++] = offset;
      data[l++] = offset >> 8;
      data[l++] = offset >> 16;
      data[l++] = offset >> 24;
      return l;
    }
    if (64 == uc->bits) {
      if (compression->operands[0].type & OT_QWORD) {
        if (!(compression->operands[1].type & OT_QWORD)) {
          if (compression->operands[1].sv[0] != -1) {
            data[l++] = 0x67;
          }
          data[l++] = 0x48;
        }
      } else if (compression->operands[1].type & OT_DWORD) {
        data[l++] = 0x44;
      } else if (!(compression->operands[1].type & OT_QWORD)) {
        data[l++] = 0x67;
      }
      if (compression->operands[1].type & OT_QWORD &&
          compression->operands[0].type & OT_QWORD) {
        data[l++] = 0x48;
      }
    }
    if (compression->operands[0].type & OT_WORD) {
      data[l++] = 0x66;
      data[l++] = compression->operands[1].type & OT_BYTE ? 0x8a : 0x8b;
    } else {
      data[l++] = (compression->operands[1].type & OT_BYTE ||
                   compression->operands[0].type & OT_BYTE)
                      ? 0x8a
                      : 0x8b;
    }
    if (X86R_UNDEFINED == compression->operands[1].sv[0]) {
      if (64 == uc->bits) {
        data[l++] = compression->operands[0].reg << 3 | 0x4;
        data[l++] = 0x25;
      } else {
        data[l++] = compression->operands[0].reg << 3 | 0x5;
      }
      data[l++] = offset;
      data[l++] = offset >> 8;
      data[l++] = offset >> 16;
      data[l++] = offset >> 24;
    } else {
      if (1 < compression->operands[1].scale[0]) {
        data[l++] = compression->operands[0].reg << 3 | 4;
        if (compression->operands[1].scale[0] >= 2) {
          offsets = 5;
        }
        if (offsets) {
          data[l++] = getsib(compression->operands[1].scale[0]) << 6 |
                      compression->operands[1].sv[0] << 3 | offsets;
        } else {
          data[l++] = getsib(compression->operands[1].scale[0]) << 3 |
                      compression->operands[1].sv[0];
        }
        if (offset || offsets) {
          data[l++] = offset;
          data[l++] = offset >> 8;
          data[l++] = offset >> 16;
          data[l++] = offset >> 24;
        }
        return l;
      }
      if (compression->operands[1].sv[1] != X86R_UNDEFINED) {
        data[l++] = compression->operands[0].reg << 3 | 0x4;
        data[l++] = compression->operands[1].sv[1] << 3 |
                    compression->operands[1].sv[0];
        return l;
      }
      if (offset || compression->operands[1].sv[0] == X86R_EBP) {
        unique_file = 0x2;
        if (compression->operands[1].offset > 127) {
          unique_file = 0x4;
        }
      }
      if (uc->bits == 64 && offset &&
          compression->operands[0].type & OT_QWORD) {
        if (compression->operands[1].sv[0] == X86R_RIP) {
          data[l++] = 0x5;
        } else {
          if (compression->operands[1].offset > 127) {
            data[l++] = 0x80 | compression->operands[0].reg << 3 |
                        compression->operands[1].sv[0];
          } else {
            data[l++] = 0x40 | compression->operands[1].sv[0];
          }
        }
        if (compression->operands[1].offset > 127) {
          unique_file = 0x1;
        }
      } else {
        if (compression->operands[1].sv[0] == X86R_EIP &&
            (compression->operands[0].type & OT_DWORD)) {
          data[l++] = 0x0d;
        } else if (compression->operands[1].sv[0] == X86R_RIP &&
                   (compression->operands[0].type & OT_QWORD)) {
          data[l++] = 0x05;
        } else {
          data[l++] = unique_file << 5 | compression->operands[0].reg << 3 |
                      compression->operands[1].sv[0];
        }
      }
      if (compression->operands[1].sv[0] == X86R_ESP) {
        data[l++] = 0x24;
      }
      if (unique_file >= 0x2) {
        data[l++] = offset;
        if (compression->operands[1].offset > 128 ||
            compression->operands[1].sv[0] == X86R_EIP) {
          data[l++] = offset >> 8;
          data[l++] = offset >> 16;
          data[l++] = offset >> 24;
        }
      } else if (uc->bits == 64 &&
                 (offset || compression->operands[1].sv[0] == X86R_RIP)) {
        data[l++] = offset;
        if (compression->operands[1].offset > 127 ||
            compression->operands[1].sv[0] == X86R_RIP) {
          data[l++] = offset >> 8;
          data[l++] = offset >> 16;
          data[l++] = offset >> 24;
        }
      }
    }
  }
  return l;
}