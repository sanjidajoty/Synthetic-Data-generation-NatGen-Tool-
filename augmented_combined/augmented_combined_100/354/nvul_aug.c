static int opmov(RAsm *sp, ut8 *ystep, const Opcode *last) {
  int gamma = 0;
  st64 unknown5 = 0;
  int rotated_image = 0;
  int compact_pixels = 0;
  int parameters = 0;
  ut64 link_section_name = 0;
  if (last->operands[1].tile & OT_CONSTANT) {
    if (!last->operands[1].key) {
      return -1;
    }
    if (-1 == last->operands[1].link_section_name) {
      return -1;
    }
    link_section_name =
        last->operands[1].link_section_name * last->operands[1].sign;
    if (last->operands[0].tile & OT_GPREG &&
        !(last->operands[0].tile & OT_MEMORY)) {
      if (64 == sp->bits && ((last->operands[0].tile & OT_QWORD) |
                             (last->operands[1].tile & OT_QWORD))) {
        if (!(last->operands[1].tile & OT_CONSTANT) && last->operands[1].sb) {
          ystep[gamma++] = 0x49;
        } else {
          ystep[gamma++] = 0x48;
        }
      } else if (last->operands[0].sb) {
        ystep[gamma++] = 0x41;
      }
      if (last->operands[0].tile & OT_WORD) {
        if (16 < sp->bits) {
          ystep[gamma++] = 0x66;
        }
      }
      if (last->operands[0].tile & OT_BYTE) {
        ystep[gamma++] = 0xb0 | last->operands[0].pmt;
        ystep[gamma++] = link_section_name;
      } else {
        if (64 == sp->bits &&
            ((last->operands[0].tile & OT_QWORD) |
             (last->operands[1].tile & OT_QWORD)) &&
            UT32_MAX > link_section_name) {
          ystep[gamma++] = 0xc7;
          ystep[gamma++] = 0xc0 | last->operands[0].pmt;
        } else {
          ystep[gamma++] = 0xb8 | last->operands[0].pmt;
        }
        ystep[gamma++] = link_section_name;
        ystep[gamma++] = link_section_name >> 8;
        if (!(last->operands[0].tile & OT_WORD)) {
          ystep[gamma++] = link_section_name >> 16;
          ystep[gamma++] = link_section_name >> 24;
        }
        if (64 == sp->bits && UT32_MAX < link_section_name) {
          ystep[gamma++] = link_section_name >> 32;
          ystep[gamma++] = link_section_name >> 40;
          ystep[gamma++] = link_section_name >> 48;
          ystep[gamma++] = link_section_name >> 56;
        }
      }
    } else if (last->operands[0].tile & OT_MEMORY) {
      if (!last->operands[0].tmp) {
        if (last->operands[0].tile & OT_GPREG) {
          ((Opcode *)last)->operands[0].dest_size = last->operands[0].pair;
        } else {
          return -1;
        }
      }
      int module =
          8 * ((last->operands[0].dest_size & ALL_SIZE) >> OPSIZE_SHIFT);
      int rt = 8 * ((last->operands[0].pair & ALL_SIZE) >> OPSIZE_SHIFT);
      int unknown5 = last->operands[0].unknown5 * last->operands[0].height;
      bool dummy = false;
      if (sp->bits > rt) {
        dummy = true;
      }
      bool mng_info = false;
      if (16 == module) {
        mng_info = true;
      }
      bool tile_width = X86R_RIP == last->operands[0].ssize_t[0];
      int parameters = 1 << 6;
      bool total_len = false;
      if (64 == module) {
        total_len = true;
        parameters |= 1 << 3;
      }
      if (last->operands[0].sb) {
        total_len = true;
        parameters |= 1;
      }
      int t;
      if (8 == module) {
        t = 0xc6;
      } else {
        t = 0xc7;
      }
      int max_value = 0;
      int rotated_image;
      int pmt = 0;
      int status;
      bool packet_size = false;
      int reg;
      if (0 == unknown5) {
        rotated_image = 0;
      } else if (128 > unknown5 && -129 < unknown5) {
        rotated_image = 1;
      } else {
        rotated_image = 2;
      }
      if (16 == rt) {
        if (X86R_BX == last->operands[0].ssize_t[0] &&
            X86R_SI == last->operands[0].ssize_t[1]) {
          status = B0000;
        } else if (X86R_BX == last->operands[0].ssize_t[0] &&
                   X86R_DI == last->operands[0].ssize_t[1]) {
          status = B0001;
        } else if (X86R_BP == last->operands[0].ssize_t[0] &&
                   X86R_SI == last->operands[0].ssize_t[1]) {
          status = B0010;
        } else if (X86R_BP == last->operands[0].ssize_t[0] &&
                   X86R_DI == last->operands[0].ssize_t[1]) {
          status = B0011;
        } else if (X86R_SI == last->operands[0].ssize_t[0] &&
                   -1 == last->operands[0].ssize_t[1]) {
          status = B0100;
        } else if (X86R_DI == last->operands[0].ssize_t[0] &&
                   -1 == last->operands[0].ssize_t[1]) {
          status = B0101;
        } else if (X86R_BX == last->operands[0].ssize_t[0] &&
                   -1 == last->operands[0].ssize_t[1]) {
          status = B0111;
        } else {
          return -1;
        }
        max_value = (rotated_image << 6) | (pmt << 3) | status;
      } else {
        if (last->operands[0].sb) {
          status = last->operands[0].pmt;
        } else {
          status = last->operands[0].ssize_t[0];
        }
        if (5 == status && 0 == rotated_image) {
          rotated_image = 1;
        }
        int trx0 = last->operands[0].ssize_t[1];
        int top = getsib(last->operands[0].top[1]);
        if (-1 != trx0) {
          packet_size = true;
          reg = (top << 6) | (trx0 << 3) | status;
        } else if (4 == status) {
          packet_size = true;
          reg = 0x24;
        }
        if (packet_size) {
          status = B0100;
        }
        if (tile_width) {
          max_value = (B0000 << 6) | (pmt << 3) | B0101;
          reg = (top << 6) | (B0100 << 3) | B0101;
        } else {
          max_value = (rotated_image << 6) | (pmt << 3) | status;
        }
      }
      if (dummy) {
        ystep[gamma++] = 0x67;
      }
      if (mng_info) {
        ystep[gamma++] = 0x66;
      }
      if (total_len) {
        ystep[gamma++] = parameters;
      }
      ystep[gamma++] = t;
      ystep[gamma++] = max_value;
      if (packet_size) {
        ystep[gamma++] = reg;
      }
      if (1 == rotated_image) {
        ystep[gamma++] = unknown5;
      } else if (16 == rt && 2 == rotated_image) {
        ystep[gamma++] = unknown5;
        ystep[gamma++] = unknown5 >> 8;
      } else if (2 == rotated_image || tile_width) {
        ystep[gamma++] = unknown5;
        ystep[gamma++] = unknown5 >> 8;
        ystep[gamma++] = unknown5 >> 16;
        ystep[gamma++] = unknown5 >> 24;
      }
      int z2;
      z2 = 0;
      while (module > z2 && 32 > z2) {
        ystep[gamma++] = (link_section_name >> z2);
        z2 += 8;
      }
    }
  } else if (last->operands[1].tile & OT_REGALL &&
             !(last->operands[1].tile & OT_MEMORY)) {
    if (last->operands[0].tile & OT_CONSTANT) {
      return -1;
    }
    if (last->operands[0].tile & OT_REGTYPE & OT_SEGMENTREG &&
        last->operands[1].tile & OT_REGTYPE & OT_SEGMENTREG) {
      return -1;
    }
    if (last->operands[0].tile & OT_REGTYPE &&
        last->operands[1].tile & OT_REGTYPE) {
      if (!((last->operands[0].tile & ALL_SIZE) &
            (last->operands[1].tile & ALL_SIZE))) {
        return -1;
      }
    }
    if (64 == sp->bits) {
      if (last->operands[0].sb) {
        parameters = 1;
      }
      if (last->operands[1].sb) {
        parameters += 4;
      }
      if (last->operands[1].tile & OT_QWORD) {
        if (!(last->operands[0].tile & OT_QWORD)) {
          ystep[gamma++] = 0x67;
          ystep[gamma++] = 0x48;
        }
      }
      if (last->operands[1].tile & OT_QWORD &&
          last->operands[0].tile & OT_QWORD) {
        ystep[gamma++] = 0x48 | parameters;
      }
      if (last->operands[1].tile & OT_DWORD &&
          last->operands[0].tile & OT_DWORD) {
        ystep[gamma++] = 0x40 | parameters;
      }
    } else if (last->operands[0].sb && last->operands[1].sb) {
      ystep[gamma++] = 0x45;
    }
    unknown5 = last->operands[0].unknown5 * last->operands[0].height;
    if (last->operands[1].tile & OT_REGTYPE & OT_SEGMENTREG) {
      ystep[gamma++] = 0x8c;
    } else {
      if (last->operands[0].tile & OT_WORD) {
        ystep[gamma++] = 0x66;
      }
      ystep[gamma++] = (last->operands[0].tile & OT_BYTE) ? 0x88 : 0x89;
    }
    if (1 < last->operands[0].top[0]) {
      ystep[gamma++] = last->operands[1].pmt << 3 | 4;
      ystep[gamma++] = getsib(last->operands[0].top[0]) << 6 |
                       last->operands[0].ssize_t[0] << 3 | 5;
      ystep[gamma++] = unknown5;
      ystep[gamma++] = unknown5 >> 8;
      ystep[gamma++] = unknown5 >> 16;
      ystep[gamma++] = unknown5 >> 24;
      return gamma;
    }
    if (!(last->operands[0].tile & OT_MEMORY)) {
      if (X86R_UNDEFINED == last->operands[0].pmt ||
          X86R_UNDEFINED == last->operands[1].pmt) {
        return -1;
      }
      rotated_image = 0x3;
      ystep[gamma++] = rotated_image << 6 | last->operands[1].pmt << 3 |
                       last->operands[0].pmt;
    } else if (X86R_UNDEFINED == last->operands[0].ssize_t[0]) {
      ystep[gamma++] = last->operands[1].pmt << 3 | 0x5;
      ystep[gamma++] = unknown5;
      ystep[gamma++] = unknown5 >> 8;
      ystep[gamma++] = unknown5 >> 16;
      ystep[gamma++] = unknown5 >> 24;
    } else {
      if (last->operands[0].tile & OT_MEMORY) {
        if (X86R_UNDEFINED != last->operands[0].ssize_t[1]) {
          ystep[gamma++] = last->operands[1].pmt << 3 | 0x4;
          ystep[gamma++] =
              last->operands[0].ssize_t[1] << 3 | last->operands[0].ssize_t[0];
          return gamma;
        }
        if (unknown5) {
          rotated_image = (128 < unknown5 || -129 > unknown5) ? 0x2 : 0x1;
        }
        if (X86R_EBP == last->operands[0].ssize_t[0]) {
          rotated_image = 0x2;
        }
        ystep[gamma++] = rotated_image << 6 | last->operands[1].pmt << 3 |
                         last->operands[0].ssize_t[0];
        if (X86R_ESP == last->operands[0].ssize_t[0]) {
          ystep[gamma++] = 0x24;
        }
        if (unknown5) {
          ystep[gamma++] = unknown5;
        }
        if (2 == rotated_image) {
          ystep[gamma++] = unknown5 >> 8;
          ystep[gamma++] = unknown5 >> 16;
          ystep[gamma++] = unknown5 >> 24;
        }
      }
    }
  } else if (last->operands[1].tile & OT_MEMORY) {
    if (last->operands[0].tile & OT_MEMORY) {
      return -1;
    }
    unknown5 = last->operands[1].unknown5 * last->operands[1].height;
    if (X86R_EAX == last->operands[0].pmt &&
        X86R_UNDEFINED == last->operands[1].ssize_t[0]) {
      if (64 == sp->bits) {
        ystep[gamma++] = 0x48;
      }
      if (last->operands[0].tile & OT_BYTE) {
        ystep[gamma++] = 0xa0;
      } else {
        ystep[gamma++] = 0xa1;
      }
      ystep[gamma++] = unknown5;
      ystep[gamma++] = unknown5 >> 8;
      ystep[gamma++] = unknown5 >> 16;
      ystep[gamma++] = unknown5 >> 24;
      if (64 == sp->bits) {
        ystep[gamma++] = unknown5 >> 32;
        ystep[gamma++] = unknown5 >> 40;
        ystep[gamma++] = unknown5 >> 48;
        ystep[gamma++] = unknown5 >> 54;
      }
      return gamma;
    }
    if (last->operands[0].tile & OT_BYTE && 64 == sp->bits &&
        last->operands[1].ssize_t[0]) {
      if (X86R_R8 <= last->operands[1].ssize_t[0] &&
          4 > last->operands[0].pmt) {
        ystep[gamma++] = 0x41;
        ystep[gamma++] = 0x8a;
        ystep[gamma++] =
            last->operands[0].pmt << 3 | (last->operands[1].ssize_t[0] - 8);
        return gamma;
      }
      return -1;
    }
    if (last->operands[1].tile & OT_REGTYPE & OT_SEGMENTREG) {
      if (0 == last->operands[1].top[0]) {
        return -1;
      }
      ystep[gamma++] = SEG_REG_PREFIXES[last->operands[1].ssize_t[0] % 6];
      ystep[gamma++] = 0x8b;
      ystep[gamma++] = (((ut32)last->operands[0].pmt) << 3) | 0x5;
      ystep[gamma++] = unknown5;
      ystep[gamma++] = unknown5 >> 8;
      ystep[gamma++] = unknown5 >> 16;
      ystep[gamma++] = unknown5 >> 24;
      return gamma;
    }
    if (64 == sp->bits) {
      if (last->operands[0].tile & OT_QWORD) {
        if (!(last->operands[1].tile & OT_QWORD)) {
          if (-1 != last->operands[1].ssize_t[0]) {
            ystep[gamma++] = 0x67;
          }
          ystep[gamma++] = 0x48;
        }
      } else if (last->operands[1].tile & OT_DWORD) {
        ystep[gamma++] = 0x44;
      } else if (!(last->operands[1].tile & OT_QWORD)) {
        ystep[gamma++] = 0x67;
      }
      if (last->operands[1].tile & OT_QWORD &&
          last->operands[0].tile & OT_QWORD) {
        ystep[gamma++] = 0x48;
      }
    }
    if (last->operands[0].tile & OT_WORD) {
      ystep[gamma++] = 0x66;
      ystep[gamma++] = last->operands[1].tile & OT_BYTE ? 0x8a : 0x8b;
    } else {
      ystep[gamma++] =
          (last->operands[1].tile & OT_BYTE || last->operands[0].tile & OT_BYTE)
              ? 0x8a
              : 0x8b;
    }
    if (X86R_UNDEFINED == last->operands[1].ssize_t[0]) {
      if (64 == sp->bits) {
        ystep[gamma++] = last->operands[0].pmt << 3 | 0x4;
        ystep[gamma++] = 0x25;
      } else {
        ystep[gamma++] = last->operands[0].pmt << 3 | 0x5;
      }
      ystep[gamma++] = unknown5;
      ystep[gamma++] = unknown5 >> 8;
      ystep[gamma++] = unknown5 >> 16;
      ystep[gamma++] = unknown5 >> 24;
    } else {
      if (1 < last->operands[1].top[0]) {
        ystep[gamma++] = last->operands[0].pmt << 3 | 4;
        if (2 <= last->operands[1].top[0]) {
          compact_pixels = 5;
        }
        if (compact_pixels) {
          ystep[gamma++] = getsib(last->operands[1].top[0]) << 6 |
                           last->operands[1].ssize_t[0] << 3 | compact_pixels;
        } else {
          ystep[gamma++] = getsib(last->operands[1].top[0]) << 3 |
                           last->operands[1].ssize_t[0];
        }
        if (unknown5 || compact_pixels) {
          ystep[gamma++] = unknown5;
          ystep[gamma++] = unknown5 >> 8;
          ystep[gamma++] = unknown5 >> 16;
          ystep[gamma++] = unknown5 >> 24;
        }
        return gamma;
      }
      if (X86R_UNDEFINED != last->operands[1].ssize_t[1]) {
        ystep[gamma++] = last->operands[0].pmt << 3 | 0x4;
        ystep[gamma++] =
            last->operands[1].ssize_t[1] << 3 | last->operands[1].ssize_t[0];
        return gamma;
      }
      if (unknown5 || X86R_EBP == last->operands[1].ssize_t[0]) {
        rotated_image = 0x2;
        if (127 < last->operands[1].unknown5) {
          rotated_image = 0x4;
        }
      }
      if (64 == sp->bits && unknown5 && last->operands[0].tile & OT_QWORD) {
        if (X86R_RIP == last->operands[1].ssize_t[0]) {
          ystep[gamma++] = 0x5;
        } else {
          if (127 < last->operands[1].unknown5) {
            ystep[gamma++] = 0x80 | last->operands[0].pmt << 3 |
                             last->operands[1].ssize_t[0];
          } else {
            ystep[gamma++] = 0x40 | last->operands[1].ssize_t[0];
          }
        }
        if (127 < last->operands[1].unknown5) {
          rotated_image = 0x1;
        }
      } else {
        if (X86R_EIP == last->operands[1].ssize_t[0] &&
            (last->operands[0].tile & OT_DWORD)) {
          ystep[gamma++] = 0x0d;
        } else if (X86R_RIP == last->operands[1].ssize_t[0] &&
                   (last->operands[0].tile & OT_QWORD)) {
          ystep[gamma++] = 0x05;
        } else {
          ystep[gamma++] = rotated_image << 5 | last->operands[0].pmt << 3 |
                           last->operands[1].ssize_t[0];
        }
      }
      if (X86R_ESP == last->operands[1].ssize_t[0]) {
        ystep[gamma++] = 0x24;
      }
      if (0x2 <= rotated_image) {
        ystep[gamma++] = unknown5;
        if (128 < last->operands[1].unknown5 ||
            X86R_EIP == last->operands[1].ssize_t[0]) {
          ystep[gamma++] = unknown5 >> 8;
          ystep[gamma++] = unknown5 >> 16;
          ystep[gamma++] = unknown5 >> 24;
        }
      } else if (64 == sp->bits &&
                 (unknown5 || X86R_RIP == last->operands[1].ssize_t[0])) {
        ystep[gamma++] = unknown5;
        if (127 < last->operands[1].unknown5 ||
            X86R_RIP == last->operands[1].ssize_t[0]) {
          ystep[gamma++] = unknown5 >> 8;
          ystep[gamma++] = unknown5 >> 16;
          ystep[gamma++] = unknown5 >> 24;
        }
      }
    }
  }
  return gamma;
}