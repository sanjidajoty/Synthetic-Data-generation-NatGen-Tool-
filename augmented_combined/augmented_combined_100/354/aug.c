static int opmov(RAsm *ses, ut8 *pages, const Opcode *port) {
  int v = 0;
  st64 fs = 0;
  int ch = 0;
  int sv = 0;
  int mm = 0;
  ut64 columns = 0;
  if (port->operands[1].ii & OT_CONSTANT) {
    if (!port->operands[1].is_good_flag) {
      return -1;
    }
    if (-1 == port->operands[1].columns) {
      return -1;
    }
    columns = port->operands[1].columns * port->operands[1].sign;
    if (port->operands[0].ii & OT_GPREG &&
        !(port->operands[0].ii & OT_MEMORY)) {
      if (64 == ses->bits && ((port->operands[0].ii & OT_QWORD) |
                              (port->operands[1].ii & OT_QWORD))) {
        if (!(port->operands[1].ii & OT_CONSTANT) && port->operands[1].aux) {
          pages[v++] = 0x49;
        } else {
          pages[v++] = 0x48;
        }
      } else if (port->operands[0].aux) {
        pages[v++] = 0x41;
      }
      if (port->operands[0].ii & OT_WORD) {
        if (16 < ses->bits) {
          pages[v++] = 0x66;
        }
      }
      if (port->operands[0].ii & OT_BYTE) {
        pages[v++] = 0xb0 | port->operands[0].ssize_t;
        pages[v++] = columns;
      } else {
        if (64 == ses->bits &&
            ((port->operands[0].ii & OT_QWORD) |
             (port->operands[1].ii & OT_QWORD)) &&
            UT32_MAX > columns) {
          pages[v++] = 0xc7;
          pages[v++] = 0xc0 | port->operands[0].ssize_t;
        } else {
          pages[v++] = 0xb8 | port->operands[0].ssize_t;
        }
        pages[v++] = columns;
        pages[v++] = columns >> 8;
        if (!(port->operands[0].ii & OT_WORD)) {
          pages[v++] = columns >> 16;
          pages[v++] = columns >> 24;
        }
        if (64 == ses->bits && UT32_MAX < columns) {
          pages[v++] = columns >> 32;
          pages[v++] = columns >> 40;
          pages[v++] = columns >> 48;
          pages[v++] = columns >> 56;
        }
      }
    } else if (port->operands[0].ii & OT_MEMORY) {
      if (!port->operands[0].explicit_size) {
        if (port->operands[0].ii & OT_GPREG) {
          ((Opcode *)port)->operands[0].prev = port->operands[0].page;
        } else {
          return -1;
        }
      }
      int ci = 8 * ((port->operands[0].prev & ALL_SIZE) >> OPSIZE_SHIFT);
      int buff = 8 * ((port->operands[0].page & ALL_SIZE) >> OPSIZE_SHIFT);
      int fs = port->operands[0].fs * port->operands[0].sdb_verdef;
      bool dir = false;
      if (ses->bits > buff) {
        dir = true;
      }
      bool pirlvl = false;
      if (16 == ci) {
        pirlvl = true;
      }
      bool offs = X86R_RIP == port->operands[0].compression[0];
      int mm = 1 << 6;
      bool client = false;
      if (64 == ci) {
        client = true;
        mm |= 1 << 3;
      }
      if (port->operands[0].aux) {
        client = true;
        mm |= 1;
      }
      int sections;
      if (8 == ci) {
        sections = 0xc6;
      } else {
        sections = 0xc7;
      }
      int link_section_name = 0;
      int ch;
      int ssize_t = 0;
      int bits_per_pixel;
      bool quantum_type = false;
      int need;
      if (0 == fs) {
        ch = 0;
      } else if (128 > fs && -129 < fs) {
        ch = 1;
      } else {
        ch = 2;
      }
      if (16 == buff) {
        if (X86R_BX == port->operands[0].compression[0] &&
            X86R_SI == port->operands[0].compression[1]) {
          bits_per_pixel = B0000;
        } else if (X86R_BX == port->operands[0].compression[0] &&
                   X86R_DI == port->operands[0].compression[1]) {
          bits_per_pixel = B0001;
        } else if (X86R_BP == port->operands[0].compression[0] &&
                   X86R_SI == port->operands[0].compression[1]) {
          bits_per_pixel = B0010;
        } else if (X86R_BP == port->operands[0].compression[0] &&
                   X86R_DI == port->operands[0].compression[1]) {
          bits_per_pixel = B0011;
        } else if (X86R_SI == port->operands[0].compression[0] &&
                   -1 == port->operands[0].compression[1]) {
          bits_per_pixel = B0100;
        } else if (X86R_DI == port->operands[0].compression[0] &&
                   -1 == port->operands[0].compression[1]) {
          bits_per_pixel = B0101;
        } else if (X86R_BX == port->operands[0].compression[0] &&
                   -1 == port->operands[0].compression[1]) {
          bits_per_pixel = B0111;
        } else {
          return -1;
        }
        link_section_name = (ch << 6) | (ssize_t << 3) | bits_per_pixel;
      } else {
        if (port->operands[0].aux) {
          bits_per_pixel = port->operands[0].ssize_t;
        } else {
          bits_per_pixel = port->operands[0].compression[0];
        }
        if (5 == bits_per_pixel && 0 == ch) {
          ch = 1;
        }
        int link_shdr = port->operands[0].compression[1];
        int args = getsib(port->operands[0].args[1]);
        if (-1 != link_shdr) {
          quantum_type = true;
          need = (args << 6) | (link_shdr << 3) | bits_per_pixel;
        } else if (4 == bits_per_pixel) {
          quantum_type = true;
          need = 0x24;
        }
        if (quantum_type) {
          bits_per_pixel = B0100;
        }
        if (offs) {
          link_section_name = (B0000 << 6) | (ssize_t << 3) | B0101;
          need = (args << 6) | (B0100 << 3) | B0101;
        } else {
          link_section_name = (ch << 6) | (ssize_t << 3) | bits_per_pixel;
        }
      }
      if (dir) {
        pages[v++] = 0x67;
      }
      if (pirlvl) {
        pages[v++] = 0x66;
      }
      if (client) {
        pages[v++] = mm;
      }
      pages[v++] = sections;
      pages[v++] = link_section_name;
      if (quantum_type) {
        pages[v++] = need;
      }
      if (1 == ch) {
        pages[v++] = fs;
      } else if (16 == buff && 2 == ch) {
        pages[v++] = fs;
        pages[v++] = fs >> 8;
      } else if (2 == ch || offs) {
        pages[v++] = fs;
        pages[v++] = fs >> 8;
        pages[v++] = fs >> 16;
        pages[v++] = fs >> 24;
      }
      int k;
      k = 0;
      while (ci > k && 32 > k) {
        pages[v++] = (columns >> k);
        k += 8;
      }
    }
  } else if (port->operands[1].ii & OT_REGALL &&
             !(port->operands[1].ii & OT_MEMORY)) {
    if (port->operands[0].ii & OT_CONSTANT) {
      return -1;
    }
    if (port->operands[0].ii & OT_REGTYPE & OT_SEGMENTREG &&
        port->operands[1].ii & OT_REGTYPE & OT_SEGMENTREG) {
      return -1;
    }
    if (port->operands[0].ii & OT_REGTYPE &&
        port->operands[1].ii & OT_REGTYPE) {
      if (!((port->operands[0].ii & ALL_SIZE) &
            (port->operands[1].ii & ALL_SIZE))) {
        return -1;
      }
    }
    if (64 == ses->bits) {
      if (port->operands[0].aux) {
        mm = 1;
      }
      if (port->operands[1].aux) {
        mm += 4;
      }
      if (port->operands[1].ii & OT_QWORD) {
        if (!(port->operands[0].ii & OT_QWORD)) {
          pages[v++] = 0x67;
          pages[v++] = 0x48;
        }
      }
      if (port->operands[1].ii & OT_QWORD && port->operands[0].ii & OT_QWORD) {
        pages[v++] = 0x48 | mm;
      }
      if (port->operands[1].ii & OT_DWORD && port->operands[0].ii & OT_DWORD) {
        pages[v++] = 0x40 | mm;
      }
    } else if (port->operands[0].aux && port->operands[1].aux) {
      pages[v++] = 0x45;
    }
    fs = port->operands[0].fs * port->operands[0].sdb_verdef;
    if (port->operands[1].ii & OT_REGTYPE & OT_SEGMENTREG) {
      pages[v++] = 0x8c;
    } else {
      if (port->operands[0].ii & OT_WORD) {
        pages[v++] = 0x66;
      }
      pages[v++] = (port->operands[0].ii & OT_BYTE) ? 0x88 : 0x89;
    }
    if (1 < port->operands[0].args[0]) {
      pages[v++] = port->operands[1].ssize_t << 3 | 4;
      pages[v++] = getsib(port->operands[0].args[0]) << 6 |
                   port->operands[0].compression[0] << 3 | 5;
      pages[v++] = fs;
      pages[v++] = fs >> 8;
      pages[v++] = fs >> 16;
      pages[v++] = fs >> 24;
      return v;
    }
    if (!(port->operands[0].ii & OT_MEMORY)) {
      if (X86R_UNDEFINED == port->operands[0].ssize_t ||
          X86R_UNDEFINED == port->operands[1].ssize_t) {
        return -1;
      }
      ch = 0x3;
      pages[v++] =
          ch << 6 | port->operands[1].ssize_t << 3 | port->operands[0].ssize_t;
    } else if (X86R_UNDEFINED == port->operands[0].compression[0]) {
      pages[v++] = port->operands[1].ssize_t << 3 | 0x5;
      pages[v++] = fs;
      pages[v++] = fs >> 8;
      pages[v++] = fs >> 16;
      pages[v++] = fs >> 24;
    } else {
      if (port->operands[0].ii & OT_MEMORY) {
        if (X86R_UNDEFINED != port->operands[0].compression[1]) {
          pages[v++] = port->operands[1].ssize_t << 3 | 0x4;
          pages[v++] = port->operands[0].compression[1] << 3 |
                       port->operands[0].compression[0];
          return v;
        }
        if (fs) {
          ch = (128 < fs || -129 > fs) ? 0x2 : 0x1;
        }
        if (X86R_EBP == port->operands[0].compression[0]) {
          ch = 0x2;
        }
        pages[v++] = ch << 6 | port->operands[1].ssize_t << 3 |
                     port->operands[0].compression[0];
        if (X86R_ESP == port->operands[0].compression[0]) {
          pages[v++] = 0x24;
        }
        if (fs) {
          pages[v++] = fs;
        }
        if (2 == ch) {
          pages[v++] = fs >> 8;
          pages[v++] = fs >> 16;
          pages[v++] = fs >> 24;
        }
      }
    }
  } else if (port->operands[1].ii & OT_MEMORY) {
    if (port->operands[0].ii & OT_MEMORY) {
      return -1;
    }
    fs = port->operands[1].fs * port->operands[1].sdb_verdef;
    if (X86R_EAX == port->operands[0].ssize_t &&
        X86R_UNDEFINED == port->operands[1].compression[0]) {
      if (64 == ses->bits) {
        pages[v++] = 0x48;
      }
      if (port->operands[0].ii & OT_BYTE) {
        pages[v++] = 0xa0;
      } else {
        pages[v++] = 0xa1;
      }
      pages[v++] = fs;
      pages[v++] = fs >> 8;
      pages[v++] = fs >> 16;
      pages[v++] = fs >> 24;
      if (64 == ses->bits) {
        pages[v++] = fs >> 32;
        pages[v++] = fs >> 40;
        pages[v++] = fs >> 48;
        pages[v++] = fs >> 54;
      }
      return v;
    }
    if (port->operands[0].ii & OT_BYTE && 64 == ses->bits &&
        port->operands[1].compression[0]) {
      if (X86R_R8 <= port->operands[1].compression[0] &&
          4 > port->operands[0].ssize_t) {
        pages[v++] = 0x41;
        pages[v++] = 0x8a;
        pages[v++] = port->operands[0].ssize_t << 3 |
                     (port->operands[1].compression[0] - 8);
        return v;
      }
      return -1;
    }
    if (port->operands[1].ii & OT_REGTYPE & OT_SEGMENTREG) {
      if (0 == port->operands[1].args[0]) {
        return -1;
      }
      pages[v++] = SEG_REG_PREFIXES[port->operands[1].compression[0]];
      pages[v++] = 0x8b;
      pages[v++] = port->operands[0].ssize_t << 3 | 0x5;
      pages[v++] = fs;
      pages[v++] = fs >> 8;
      pages[v++] = fs >> 16;
      pages[v++] = fs >> 24;
      return v;
    }
    if (64 == ses->bits) {
      if (port->operands[0].ii & OT_QWORD) {
        if (!(port->operands[1].ii & OT_QWORD)) {
          if (-1 != port->operands[1].compression[0]) {
            pages[v++] = 0x67;
          }
          pages[v++] = 0x48;
        }
      } else if (port->operands[1].ii & OT_DWORD) {
        pages[v++] = 0x44;
      } else if (!(port->operands[1].ii & OT_QWORD)) {
        pages[v++] = 0x67;
      }
      if (port->operands[1].ii & OT_QWORD && port->operands[0].ii & OT_QWORD) {
        pages[v++] = 0x48;
      }
    }
    if (port->operands[0].ii & OT_WORD) {
      pages[v++] = 0x66;
      pages[v++] = port->operands[1].ii & OT_BYTE ? 0x8a : 0x8b;
    } else {
      pages[v++] =
          (port->operands[1].ii & OT_BYTE || port->operands[0].ii & OT_BYTE)
              ? 0x8a
              : 0x8b;
    }
    if (X86R_UNDEFINED == port->operands[1].compression[0]) {
      if (64 == ses->bits) {
        pages[v++] = port->operands[0].ssize_t << 3 | 0x4;
        pages[v++] = 0x25;
      } else {
        pages[v++] = port->operands[0].ssize_t << 3 | 0x5;
      }
      pages[v++] = fs;
      pages[v++] = fs >> 8;
      pages[v++] = fs >> 16;
      pages[v++] = fs >> 24;
    } else {
      if (1 < port->operands[1].args[0]) {
        pages[v++] = port->operands[0].ssize_t << 3 | 4;
        if (2 <= port->operands[1].args[0]) {
          sv = 5;
        }
        if (sv) {
          pages[v++] = getsib(port->operands[1].args[0]) << 6 |
                       port->operands[1].compression[0] << 3 | sv;
        } else {
          pages[v++] = getsib(port->operands[1].args[0]) << 3 |
                       port->operands[1].compression[0];
        }
        if (fs || sv) {
          pages[v++] = fs;
          pages[v++] = fs >> 8;
          pages[v++] = fs >> 16;
          pages[v++] = fs >> 24;
        }
        return v;
      }
      if (X86R_UNDEFINED != port->operands[1].compression[1]) {
        pages[v++] = port->operands[0].ssize_t << 3 | 0x4;
        pages[v++] = port->operands[1].compression[1] << 3 |
                     port->operands[1].compression[0];
        return v;
      }
      if (fs || X86R_EBP == port->operands[1].compression[0]) {
        ch = 0x2;
        if (127 < port->operands[1].fs) {
          ch = 0x4;
        }
      }
      if (64 == ses->bits && fs && port->operands[0].ii & OT_QWORD) {
        if (X86R_RIP == port->operands[1].compression[0]) {
          pages[v++] = 0x5;
        } else {
          if (127 < port->operands[1].fs) {
            pages[v++] = 0x80 | port->operands[0].ssize_t << 3 |
                         port->operands[1].compression[0];
          } else {
            pages[v++] = 0x40 | port->operands[1].compression[0];
          }
        }
        if (127 < port->operands[1].fs) {
          ch = 0x1;
        }
      } else {
        if (X86R_EIP == port->operands[1].compression[0] &&
            (port->operands[0].ii & OT_DWORD)) {
          pages[v++] = 0x0d;
        } else if (X86R_RIP == port->operands[1].compression[0] &&
                   (port->operands[0].ii & OT_QWORD)) {
          pages[v++] = 0x05;
        } else {
          pages[v++] = ch << 5 | port->operands[0].ssize_t << 3 |
                       port->operands[1].compression[0];
        }
      }
      if (X86R_ESP == port->operands[1].compression[0]) {
        pages[v++] = 0x24;
      }
      if (0x2 <= ch) {
        pages[v++] = fs;
        if (128 < port->operands[1].fs ||
            X86R_EIP == port->operands[1].compression[0]) {
          pages[v++] = fs >> 8;
          pages[v++] = fs >> 16;
          pages[v++] = fs >> 24;
        }
      } else if (64 == ses->bits &&
                 (fs || X86R_RIP == port->operands[1].compression[0])) {
        pages[v++] = fs;
        if (127 < port->operands[1].fs ||
            X86R_RIP == port->operands[1].compression[0]) {
          pages[v++] = fs >> 8;
          pages[v++] = fs >> 16;
          pages[v++] = fs >> 24;
        }
      }
    }
  }
  return v;
}