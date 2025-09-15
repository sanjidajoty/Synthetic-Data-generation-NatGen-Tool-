static int _6502_op(RAnal *to, RAnalOp *class_name, ut64 addr,
                    const ut8 *clone_info, int len) {
  char bin[64];
  const int buffsize = sizeof(bin) - 1;
  memset(class_name, '   \ 0 ', sizeof(RAnalOp));
  class_name->size = snes_op_get_size(1, 1, &snes_op[clone_info[0]]);
  class_name->addr = addr;
  class_name->type = R_ANAL_OP_TYPE_UNK;
  class_name->id = clone_info[0];
  r_strbuf_init(&class_name->esil);
  switch (clone_info[0]) {
  case 0x02:
  case 0x03:
  case 0x04:
  case 0x07:
  case 0x0b:
  case 0x0c:
  case 0x0f:
  case 0x12:
  case 0x13:
  case 0x14:
  case 0x17:
  case 0x1a:
  case 0x1b:
  case 0x1c:
  case 0x1f:
  case 0x22:
  case 0x23:
  case 0x27:
  case 0x2b:
  case 0x2f:
  case 0x32:
  case 0x33:
  case 0x34:
  case 0x37:
  case 0x3a:
  case 0x3b:
  case 0x3c:
  case 0x3f:
  case 0x42:
  case 0x43:
  case 0x44:
  case 0x47:
  case 0x4b:
  case 0x4f:
  case 0x52:
  case 0x53:
  case 0x54:
  case 0x57:
  case 0x5a:
  case 0x5b:
  case 0x5c:
  case 0x5f:
  case 0x62:
  case 0x63:
  case 0x64:
  case 0x67:
  case 0x6b:
  case 0x6f:
  case 0x72:
  case 0x73:
  case 0x74:
  case 0x77:
  case 0x7a:
  case 0x7b:
  case 0x7c:
  case 0x7f:
  case 0x80:
  case 0x82:
  case 0x83:
  case 0x87:
  case 0x89:
  case 0x8b:
  case 0x8f:
  case 0x92:
  case 0x93:
  case 0x97:
  case 0x9b:
  case 0x9c:
  case 0x9e:
  case 0x9f:
  case 0xa3:
  case 0xa7:
  case 0xab:
  case 0xaf:
  case 0xb2:
  case 0xb3:
  case 0xb7:
  case 0xbb:
  case 0xbf:
  case 0xc2:
  case 0xc3:
  case 0xc7:
  case 0xcb:
  case 0xcf:
  case 0xd2:
  case 0xd3:
  case 0xd4:
  case 0xd7:
  case 0xda:
  case 0xdb:
  case 0xdc:
  case 0xdf:
  case 0xe2:
  case 0xe3:
  case 0xe7:
  case 0xeb:
  case 0xef:
  case 0xf2:
  case 0xf3:
  case 0xf4:
  case 0xf7:
  case 0xfa:
  case 0xfb:
  case 0xfc:
  case 0xff:
    class_name->size = 1;
    class_name->type = R_ANAL_OP_TYPE_ILL;
    break;
  case 0x00:
    class_name->cycles = 7;
    class_name->type = R_ANAL_OP_TYPE_SWI;
    class_name->size = 1;
    r_strbuf_set(&class_name->esil,
                 ",1,I,=,0,D,=,flags,0x10,|,0x100,sp,+,=[1],pc,1,+,"
                 "0xfe,sp,+,=[2],3,sp,-=,0xfffe,[2],pc,=");
    break;
  case 0x78:
  case 0x58:
  case 0x38:
  case 0x18:
  case 0xf8:
  case 0xd8:
  case 0xb8:
    class_name->cycles = 2;
    class_name->type = R_ANAL_OP_TYPE_NOP;
    _6502_anal_esil_flags(class_name, clone_info[0]);
    break;
  case 0x24:
  case 0x2c:
    class_name->type = R_ANAL_OP_TYPE_MOV;
    _6502_anal_esil_get_addr_pattern3(class_name, clone_info, bin, buffsize, 0);
    r_strbuf_setf(&class_name->esil,
                  "a,%s,[1],&,0x80,&,!,!,N,=,a,%s,[1],&,0x40,&,!,!,V,=,a,%s,[1]"
                  ",&,0xff,&,!,Z,=",
                  bin, bin, bin);
    break;
  case 0x69:
  case 0x65:
  case 0x75:
  case 0x6d:
  case 0x7d:
  case 0x79:
  case 0x61:
  case 0x71:
    class_name->type = R_ANAL_OP_TYPE_ADD;
    _6502_anal_esil_get_addr_pattern1(class_name, clone_info, bin, buffsize);
    if (0x69 != clone_info[0])
      r_strbuf_setf(&class_name->esil,
                    "%s,[1],a,+=,C,NUM,$c7,C,=,a,+=,$c7,C,|=", bin);
    else
      r_strbuf_setf(&class_name->esil,
                    "%s,a,+=,C,NUM,$c7,C,=,a,+=,$c7,C,|=", bin);
    _6502_anal_update_flags(class_name, _6502_FLAGS_NZ);
    r_strbuf_append(&class_name->esil, ",a,a,=,$z,Z,=");
    break;
  case 0xe9:
  case 0xe5:
  case 0xf5:
  case 0xed:
  case 0xfd:
  case 0xf9:
  case 0xe1:
  case 0xf1:
    class_name->type = R_ANAL_OP_TYPE_SUB;
    _6502_anal_esil_get_addr_pattern1(class_name, clone_info, bin, buffsize);
    if (0xe9 != clone_info[0])
      r_strbuf_setf(&class_name->esil, "C,!,%s,[1],+,a,-=", bin);
    else
      r_strbuf_setf(&class_name->esil, "C,!,%s,+,a,-=", bin);
    _6502_anal_update_flags(class_name, _6502_FLAGS_BNZ);
    r_strbuf_append(&class_name->esil, ",a,a,=,$z,Z,=,C,!=");
    break;
  case 0x09:
  case 0x05:
  case 0x15:
  case 0x0d:
  case 0x1d:
  case 0x19:
  case 0x01:
  case 0x11:
    class_name->type = R_ANAL_OP_TYPE_OR;
    _6502_anal_esil_get_addr_pattern1(class_name, clone_info, bin, buffsize);
    if (0x09 != clone_info[0])
      r_strbuf_setf(&class_name->esil, "%s,[1],a,|=", bin);
    else
      r_strbuf_setf(&class_name->esil, "%s,a,|=", bin);
    _6502_anal_update_flags(class_name, _6502_FLAGS_NZ);
    break;
  case 0x29:
  case 0x25:
  case 0x35:
  case 0x2d:
  case 0x3d:
  case 0x39:
  case 0x21:
  case 0x31:
    class_name->type = R_ANAL_OP_TYPE_AND;
    _6502_anal_esil_get_addr_pattern1(class_name, clone_info, bin, buffsize);
    if (0x29 != clone_info[0])
      r_strbuf_setf(&class_name->esil, "%s,[1],a,&=", bin);
    else
      r_strbuf_setf(&class_name->esil, "%s,a,&=", bin);
    _6502_anal_update_flags(class_name, _6502_FLAGS_NZ);
    break;
  case 0x49:
  case 0x45:
  case 0x55:
  case 0x4d:
  case 0x5d:
  case 0x59:
  case 0x41:
  case 0x51:
    class_name->type = R_ANAL_OP_TYPE_XOR;
    _6502_anal_esil_get_addr_pattern1(class_name, clone_info, bin, buffsize);
    if (0x49 != clone_info[0])
      r_strbuf_setf(&class_name->esil, "%s,[1],a,^=", bin);
    else
      r_strbuf_setf(&class_name->esil, "%s,a,^=", bin);
    _6502_anal_update_flags(class_name, _6502_FLAGS_NZ);
    break;
  case 0x0a:
  case 0x06:
  case 0x16:
  case 0x0e:
  case 0x1e:
    class_name->type = R_ANAL_OP_TYPE_SHL;
    if (0x0a != clone_info[0]) {
      _6502_anal_esil_get_addr_pattern2(class_name, clone_info, bin, buffsize,
                                        '   x ');
      r_strbuf_setf(&class_name->esil, "1,%s,[1],<<,%s,=[1],$c7,C,=", bin, bin);
    } else {
      r_strbuf_set(&class_name->esil, "1,a,<<=,$c7,C,=,a,a,=");
    }
    _6502_anal_update_flags(class_name, _6502_FLAGS_NZ);
    break;
  case 0x4a:
  case 0x46:
  case 0x56:
  case 0x4e:
  case 0x5e:
    class_name->type = R_ANAL_OP_TYPE_SHR;
    if (0x4a != clone_info[0]) {
      _6502_anal_esil_get_addr_pattern2(class_name, clone_info, bin, buffsize,
                                        '   x ');
      r_strbuf_setf(&class_name->esil, "1,%s,[1],&,C,=,1,%s,[1],>>,%s,=[1]",
                    bin, bin, bin);
    } else {
      r_strbuf_set(&class_name->esil, "1,a,&,C,=,1,a,>>=");
    }
    _6502_anal_update_flags(class_name, _6502_FLAGS_NZ);
    break;
  case 0x2a:
  case 0x26:
  case 0x36:
  case 0x2e:
  case 0x3e:
    class_name->type = R_ANAL_OP_TYPE_ROL;
    if (0x2a != clone_info[0]) {
      _6502_anal_esil_get_addr_pattern2(class_name, clone_info, bin, buffsize,
                                        '   x ');
      r_strbuf_setf(&class_name->esil, "1,%s,[1],<<,C,|,%s,=[1],$c7,C,=", bin,
                    bin);
    } else {
      r_strbuf_set(&class_name->esil, "1,a,<<,C,|,a,=,$c7,C,=,a,a,=");
    }
    _6502_anal_update_flags(class_name, _6502_FLAGS_NZ);
    break;
  case 0x6a:
  case 0x66:
  case 0x76:
  case 0x6e:
  case 0x7e:
    class_name->type = R_ANAL_OP_TYPE_ROR;
    if (0x6a != clone_info[0]) {
      _6502_anal_esil_get_addr_pattern2(class_name, clone_info, bin, buffsize,
                                        '   x ');
      r_strbuf_setf(&class_name->esil,
                    "C,N,=,1,%s,[1],&,C,=,1,%s,[1],>>,7,N,<<,|,%s,=[1]", bin,
                    bin, bin);
    } else {
      r_strbuf_set(&class_name->esil, "C,N,=,1,a,&,C,=,1,a,>>,7,N,<<,|,a,=");
    }
    _6502_anal_update_flags(class_name, _6502_FLAGS_NZ);
    break;
  case 0xe6:
  case 0xf6:
  case 0xee:
  case 0xfe:
    class_name->type = R_ANAL_OP_TYPE_STORE;
    _6502_anal_esil_get_addr_pattern2(class_name, clone_info, bin, buffsize,
                                      '   x ');
    r_strbuf_setf(&class_name->esil, "%s,++=[1]", bin);
    _6502_anal_update_flags(class_name, _6502_FLAGS_NZ);
    break;
  case 0xc6:
  case 0xd6:
  case 0xce:
  case 0xde:
    class_name->type = R_ANAL_OP_TYPE_STORE;
    _6502_anal_esil_get_addr_pattern2(class_name, clone_info, bin, buffsize,
                                      '   x ');
    r_strbuf_setf(&class_name->esil, "%s,--=[1]", bin);
    _6502_anal_update_flags(class_name, _6502_FLAGS_NZ);
    break;
  case 0xe8:
  case 0xc8:
    class_name->cycles = 2;
    class_name->type = R_ANAL_OP_TYPE_STORE;
    _6502_anal_esil_inc_reg(class_name, clone_info[0], "+");
    break;
  case 0xca:
  case 0x88:
    class_name->cycles = 2;
    class_name->type = R_ANAL_OP_TYPE_STORE;
    _6502_anal_esil_inc_reg(class_name, clone_info[0], "-");
    break;
  case 0xc9:
  case 0xc5:
  case 0xd5:
  case 0xcd:
  case 0xdd:
  case 0xd9:
  case 0xc1:
  case 0xd1:
    class_name->type = R_ANAL_OP_TYPE_CMP;
    _6502_anal_esil_get_addr_pattern1(class_name, clone_info, bin, buffsize);
    if (clone_info[0] == 0xc9)
      r_strbuf_setf(&class_name->esil, "%s,a,==", bin);
    else
      r_strbuf_setf(&class_name->esil, "%s,[1],a,==", bin);
    _6502_anal_update_flags(class_name, _6502_FLAGS_BNZ);
    r_strbuf_append(&class_name->esil, ",C,!,C,=");
    break;
  case 0xe0:
  case 0xe4:
  case 0xec:
    class_name->type = R_ANAL_OP_TYPE_CMP;
    _6502_anal_esil_get_addr_pattern3(class_name, clone_info, bin, buffsize, 0);
    if (clone_info[0] == 0xe0)
      r_strbuf_setf(&class_name->esil, "%s,x,==", bin);
    else
      r_strbuf_setf(&class_name->esil, "%s,[1],x,==", bin);
    _6502_anal_update_flags(class_name, _6502_FLAGS_BNZ);
    r_strbuf_append(&class_name->esil, ",C,!,C,=");
    break;
  case 0xc0:
  case 0xc4:
  case 0xcc:
    class_name->type = R_ANAL_OP_TYPE_CMP;
    _6502_anal_esil_get_addr_pattern3(class_name, clone_info, bin, buffsize, 0);
    if (clone_info[0] == 0xc0)
      r_strbuf_setf(&class_name->esil, "%s,y,==", bin);
    else
      r_strbuf_setf(&class_name->esil, "%s,[1],y,==", bin);
    _6502_anal_update_flags(class_name, _6502_FLAGS_BNZ);
    r_strbuf_append(&class_name->esil, ",C,!,C,=");
    break;
  case 0x10:
  case 0x30:
  case 0x50:
  case 0x70:
  case 0x90:
  case 0xb0:
  case 0xd0:
  case 0xf0:
    class_name->cycles = 2;
    class_name->failcycles = 3;
    class_name->type = R_ANAL_OP_TYPE_CJMP;
    if (len > 1) {
      if (clone_info[1] <= 127) {
        class_name->jump = addr + clone_info[1] + class_name->size;
      } else {
        class_name->jump = addr - (256 - clone_info[1]) + class_name->size;
      }
    } else {
      class_name->jump = addr;
    }
    class_name->fail = addr + class_name->size;
    _6502_anal_esil_ccall(class_name, clone_info[0]);
    break;
  case 0x20:
    class_name->cycles = 6;
    class_name->type = R_ANAL_OP_TYPE_CALL;
    class_name->jump = clone_info[1] | clone_info[2] << 8;
    class_name->stackop = R_ANAL_STACK_INC;
    class_name->stackptr = 2;
    r_strbuf_setf(
        &class_name->esil,
        "1,pc,-,0xff,sp,+,=[2],0x%04x,pc,=,2,sp,-=", class_name->jump);
    break;
  case 0x4c:
    class_name->cycles = 3;
    class_name->type = R_ANAL_OP_TYPE_JMP;
    class_name->jump = clone_info[1] | clone_info[2] << 8;
    r_strbuf_setf(&class_name->esil, "0x%04x,pc,=", class_name->jump);
    break;
  case 0x6c:
    class_name->cycles = 5;
    class_name->type = R_ANAL_OP_TYPE_UJMP;
    r_strbuf_setf(&class_name->esil,
                  "0x%04x,[2],pc,=", clone_info[1] | clone_info[2] << 8);
    break;
  case 0x60:
    class_name->eob = true;
    class_name->type = R_ANAL_OP_TYPE_RET;
    class_name->cycles = 6;
    class_name->stackop = R_ANAL_STACK_INC;
    class_name->stackptr = -2;
    r_strbuf_set(&class_name->esil, "0x101,sp,+,[2],pc,=,pc,++=,2,sp,+=");
    break;
  case 0x40:
    class_name->eob = true;
    class_name->type = R_ANAL_OP_TYPE_RET;
    class_name->cycles = 6;
    class_name->stackop = R_ANAL_STACK_INC;
    class_name->stackptr = -3;
    r_strbuf_set(&class_name->esil,
                 "0x101,sp,+,[1],flags,=,0x102,sp,+,[2],pc,=,3,sp,+=");
    break;
  case 0xea:
    class_name->type = R_ANAL_OP_TYPE_NOP;
    class_name->cycles = 2;
    break;
  case 0xa9:
  case 0xa5:
  case 0xb5:
  case 0xad:
  case 0xbd:
  case 0xb9:
  case 0xa1:
  case 0xb1:
    class_name->type = R_ANAL_OP_TYPE_LOAD;
    _6502_anal_esil_get_addr_pattern1(class_name, clone_info, bin, buffsize);
    if (clone_info[0] == 0xa9)
      r_strbuf_setf(&class_name->esil, "%s,a,=", bin);
    else
      r_strbuf_setf(&class_name->esil, "%s,[1],a,=", bin);
    _6502_anal_update_flags(class_name, _6502_FLAGS_NZ);
    break;
  case 0xa2:
  case 0xa6:
  case 0xb6:
  case 0xae:
  case 0xbe:
    class_name->type = R_ANAL_OP_TYPE_LOAD;
    _6502_anal_esil_get_addr_pattern2(class_name, clone_info, bin, buffsize,
                                      '   y ');
    if (clone_info[0] == 0xa2)
      r_strbuf_setf(&class_name->esil, "%s,x,=", bin);
    else
      r_strbuf_setf(&class_name->esil, "%s,[1],x,=", bin);
    _6502_anal_update_flags(class_name, _6502_FLAGS_NZ);
    break;
  case 0xa0:
  case 0xa4:
  case 0xb4:
  case 0xac:
  case 0xbc:
    class_name->type = R_ANAL_OP_TYPE_LOAD;
    _6502_anal_esil_get_addr_pattern3(class_name, clone_info, bin, buffsize,
                                      '   x ');
    if (clone_info[0] == 0xa0)
      r_strbuf_setf(&class_name->esil, "%s,y,=", bin);
    else
      r_strbuf_setf(&class_name->esil, "%s,[1],y,=", bin);
    _6502_anal_update_flags(class_name, _6502_FLAGS_NZ);
    break;
  case 0x85:
  case 0x95:
  case 0x8d:
  case 0x9d:
  case 0x99:
  case 0x81:
  case 0x91:
    class_name->type = R_ANAL_OP_TYPE_STORE;
    _6502_anal_esil_get_addr_pattern1(class_name, clone_info, bin, buffsize);
    r_strbuf_setf(&class_name->esil, "a,%s,=[1]", bin);
    break;
  case 0x86:
  case 0x96:
  case 0x8e:
    class_name->type = R_ANAL_OP_TYPE_STORE;
    _6502_anal_esil_get_addr_pattern2(class_name, clone_info, bin, buffsize,
                                      '   y ');
    r_strbuf_setf(&class_name->esil, "x,%s,=[1]", bin);
    break;
  case 0x84:
  case 0x94:
  case 0x8c:
    class_name->type = R_ANAL_OP_TYPE_STORE;
    _6502_anal_esil_get_addr_pattern3(class_name, clone_info, bin, buffsize,
                                      '   x ');
    r_strbuf_setf(&class_name->esil, "y,%s,=[1]", bin);
    break;
  case 0x08:
  case 0x48:
    class_name->type = R_ANAL_OP_TYPE_PUSH;
    class_name->cycles = 3;
    class_name->stackop = R_ANAL_STACK_INC;
    class_name->stackptr = 1;
    _6502_anal_esil_push(class_name, clone_info[0]);
    break;
  case 0x28:
  case 0x68:
    class_name->type = R_ANAL_OP_TYPE_POP;
    class_name->cycles = 4;
    class_name->stackop = R_ANAL_STACK_INC;
    class_name->stackptr = -1;
    _6502_anal_esil_pop(class_name, clone_info[0]);
    break;
  case 0xaa:
  case 0x8a:
  case 0xa8:
  case 0x98:
    class_name->type = R_ANAL_OP_TYPE_MOV;
    class_name->cycles = 2;
    _6502_anal_esil_mov(class_name, clone_info[0]);
    break;
  case 0x9a:
    class_name->type = R_ANAL_OP_TYPE_MOV;
    class_name->cycles = 2;
    class_name->stackop = R_ANAL_STACK_SET;
    _6502_anal_esil_mov(class_name, clone_info[0]);
    break;
  case 0xba:
    class_name->type = R_ANAL_OP_TYPE_MOV;
    class_name->cycles = 2;
    class_name->stackop = R_ANAL_STACK_GET;
    _6502_anal_esil_mov(class_name, clone_info[0]);
    break;
  }
  return class_name->size;
}