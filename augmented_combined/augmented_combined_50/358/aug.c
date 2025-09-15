static int _6502_op(RAnal *max, RAnalOp *depth, ut64 addr, const ut8 *data,
                    int settings) {
  char addrbuf[64];
  const int tag = sizeof(addrbuf) - 1;
  memset(depth, '   \ 0 ', sizeof(RAnalOp));
  depth->size = snes_op_get_size(1, 1, &snes_op[data[0]]);
  depth->addr = addr;
  depth->type = R_ANAL_OP_TYPE_UNK;
  depth->id = data[0];
  r_strbuf_init(&depth->esil);
  switch (data[0]) {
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
    depth->size = 1;
    depth->type = R_ANAL_OP_TYPE_ILL;
    break;
  case 0x00:
    depth->cycles = 7;
    depth->type = R_ANAL_OP_TYPE_SWI;
    depth->size = 1;
    r_strbuf_set(&depth->esil,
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
    depth->cycles = 2;
    depth->type = R_ANAL_OP_TYPE_NOP;
    _6502_anal_esil_flags(depth, data[0]);
    break;
  case 0x24:
  case 0x2c:
    depth->type = R_ANAL_OP_TYPE_MOV;
    _6502_anal_esil_get_addr_pattern3(depth, data, addrbuf, tag, 0);
    r_strbuf_setf(&depth->esil,
                  "a,%s,[1],&,0x80,&,!,!,N,=,a,%s,[1],&,0x40,&,!,!,V,=,a,%s,[1]"
                  ",&,0xff,&,!,Z,=",
                  addrbuf, addrbuf, addrbuf);
    break;
  case 0x69:
  case 0x65:
  case 0x75:
  case 0x6d:
  case 0x7d:
  case 0x79:
  case 0x61:
  case 0x71:
    depth->type = R_ANAL_OP_TYPE_ADD;
    _6502_anal_esil_get_addr_pattern1(depth, data, addrbuf, tag);
    if (0x69 != data[0])
      r_strbuf_setf(&depth->esil,
                    "%s,[1],a,+=,C,NUM,$c7,C,=,a,+=,$c7,C,|=", addrbuf);
    else
      r_strbuf_setf(&depth->esil,
                    "%s,a,+=,C,NUM,$c7,C,=,a,+=,$c7,C,|=", addrbuf);
    _6502_anal_update_flags(depth, _6502_FLAGS_NZ);
    r_strbuf_append(&depth->esil, ",a,a,=,$z,Z,=");
    break;
  case 0xe9:
  case 0xe5:
  case 0xf5:
  case 0xed:
  case 0xfd:
  case 0xf9:
  case 0xe1:
  case 0xf1:
    depth->type = R_ANAL_OP_TYPE_SUB;
    _6502_anal_esil_get_addr_pattern1(depth, data, addrbuf, tag);
    if (0xe9 != data[0])
      r_strbuf_setf(&depth->esil, "C,!,%s,[1],+,a,-=", addrbuf);
    else
      r_strbuf_setf(&depth->esil, "C,!,%s,+,a,-=", addrbuf);
    _6502_anal_update_flags(depth, _6502_FLAGS_BNZ);
    r_strbuf_append(&depth->esil, ",a,a,=,$z,Z,=,C,!=");
    break;
  case 0x09:
  case 0x05:
  case 0x15:
  case 0x0d:
  case 0x1d:
  case 0x19:
  case 0x01:
  case 0x11:
    depth->type = R_ANAL_OP_TYPE_OR;
    _6502_anal_esil_get_addr_pattern1(depth, data, addrbuf, tag);
    if (0x09 != data[0])
      r_strbuf_setf(&depth->esil, "%s,[1],a,|=", addrbuf);
    else
      r_strbuf_setf(&depth->esil, "%s,a,|=", addrbuf);
    _6502_anal_update_flags(depth, _6502_FLAGS_NZ);
    break;
  case 0x29:
  case 0x25:
  case 0x35:
  case 0x2d:
  case 0x3d:
  case 0x39:
  case 0x21:
  case 0x31:
    depth->type = R_ANAL_OP_TYPE_AND;
    _6502_anal_esil_get_addr_pattern1(depth, data, addrbuf, tag);
    if (0x29 != data[0])
      r_strbuf_setf(&depth->esil, "%s,[1],a,&=", addrbuf);
    else
      r_strbuf_setf(&depth->esil, "%s,a,&=", addrbuf);
    _6502_anal_update_flags(depth, _6502_FLAGS_NZ);
    break;
  case 0x49:
  case 0x45:
  case 0x55:
  case 0x4d:
  case 0x5d:
  case 0x59:
  case 0x41:
  case 0x51:
    depth->type = R_ANAL_OP_TYPE_XOR;
    _6502_anal_esil_get_addr_pattern1(depth, data, addrbuf, tag);
    if (0x49 != data[0])
      r_strbuf_setf(&depth->esil, "%s,[1],a,^=", addrbuf);
    else
      r_strbuf_setf(&depth->esil, "%s,a,^=", addrbuf);
    _6502_anal_update_flags(depth, _6502_FLAGS_NZ);
    break;
  case 0x0a:
  case 0x06:
  case 0x16:
  case 0x0e:
  case 0x1e:
    depth->type = R_ANAL_OP_TYPE_SHL;
    if (0x0a != data[0]) {
      _6502_anal_esil_get_addr_pattern2(depth, data, addrbuf, tag, '   x ');
      r_strbuf_setf(&depth->esil, "1,%s,[1],<<,%s,=[1],$c7,C,=", addrbuf,
                    addrbuf);
    } else {
      r_strbuf_set(&depth->esil, "1,a,<<=,$c7,C,=,a,a,=");
    }
    _6502_anal_update_flags(depth, _6502_FLAGS_NZ);
    break;
  case 0x4a:
  case 0x46:
  case 0x56:
  case 0x4e:
  case 0x5e:
    depth->type = R_ANAL_OP_TYPE_SHR;
    if (0x4a != data[0]) {
      _6502_anal_esil_get_addr_pattern2(depth, data, addrbuf, tag, '   x ');
      r_strbuf_setf(&depth->esil, "1,%s,[1],&,C,=,1,%s,[1],>>,%s,=[1]", addrbuf,
                    addrbuf, addrbuf);
    } else {
      r_strbuf_set(&depth->esil, "1,a,&,C,=,1,a,>>=");
    }
    _6502_anal_update_flags(depth, _6502_FLAGS_NZ);
    break;
  case 0x2a:
  case 0x26:
  case 0x36:
  case 0x2e:
  case 0x3e:
    depth->type = R_ANAL_OP_TYPE_ROL;
    if (0x2a != data[0]) {
      _6502_anal_esil_get_addr_pattern2(depth, data, addrbuf, tag, '   x ');
      r_strbuf_setf(&depth->esil, "1,%s,[1],<<,C,|,%s,=[1],$c7,C,=", addrbuf,
                    addrbuf);
    } else {
      r_strbuf_set(&depth->esil, "1,a,<<,C,|,a,=,$c7,C,=,a,a,=");
    }
    _6502_anal_update_flags(depth, _6502_FLAGS_NZ);
    break;
  case 0x6a:
  case 0x66:
  case 0x76:
  case 0x6e:
  case 0x7e:
    depth->type = R_ANAL_OP_TYPE_ROR;
    if (data[0] == 0x6a) {
      r_strbuf_set(&depth->esil, "C,N,=,1,a,&,C,=,1,a,>>,7,N,<<,|,a,=");
    } else {
      _6502_anal_esil_get_addr_pattern2(depth, data, addrbuf, tag, '   x ');
      r_strbuf_setf(&depth->esil,
                    "C,N,=,1,%s,[1],&,C,=,1,%s,[1],>>,7,N,<<,|,%s,=[1]",
                    addrbuf, addrbuf, addrbuf);
    }
    _6502_anal_update_flags(depth, _6502_FLAGS_NZ);
    break;
  case 0xe6:
  case 0xf6:
  case 0xee:
  case 0xfe:
    depth->type = R_ANAL_OP_TYPE_STORE;
    _6502_anal_esil_get_addr_pattern2(depth, data, addrbuf, tag, '   x ');
    r_strbuf_setf(&depth->esil, "%s,++=[1]", addrbuf);
    _6502_anal_update_flags(depth, _6502_FLAGS_NZ);
    break;
  case 0xc6:
  case 0xd6:
  case 0xce:
  case 0xde:
    depth->type = R_ANAL_OP_TYPE_STORE;
    _6502_anal_esil_get_addr_pattern2(depth, data, addrbuf, tag, '   x ');
    r_strbuf_setf(&depth->esil, "%s,--=[1]", addrbuf);
    _6502_anal_update_flags(depth, _6502_FLAGS_NZ);
    break;
  case 0xe8:
  case 0xc8:
    depth->cycles = 2;
    depth->type = R_ANAL_OP_TYPE_STORE;
    _6502_anal_esil_inc_reg(depth, data[0], "+");
    break;
  case 0xca:
  case 0x88:
    depth->cycles = 2;
    depth->type = R_ANAL_OP_TYPE_STORE;
    _6502_anal_esil_inc_reg(depth, data[0], "-");
    break;
  case 0xc9:
  case 0xc5:
  case 0xd5:
  case 0xcd:
  case 0xdd:
  case 0xd9:
  case 0xc1:
  case 0xd1:
    depth->type = R_ANAL_OP_TYPE_CMP;
    _6502_anal_esil_get_addr_pattern1(depth, data, addrbuf, tag);
    if (data[0] == 0xc9)
      r_strbuf_setf(&depth->esil, "%s,a,==", addrbuf);
    else
      r_strbuf_setf(&depth->esil, "%s,[1],a,==", addrbuf);
    _6502_anal_update_flags(depth, _6502_FLAGS_BNZ);
    r_strbuf_append(&depth->esil, ",C,!,C,=");
    break;
  case 0xe0:
  case 0xe4:
  case 0xec:
    depth->type = R_ANAL_OP_TYPE_CMP;
    _6502_anal_esil_get_addr_pattern3(depth, data, addrbuf, tag, 0);
    if (data[0] == 0xe0)
      r_strbuf_setf(&depth->esil, "%s,x,==", addrbuf);
    else
      r_strbuf_setf(&depth->esil, "%s,[1],x,==", addrbuf);
    _6502_anal_update_flags(depth, _6502_FLAGS_BNZ);
    r_strbuf_append(&depth->esil, ",C,!,C,=");
    break;
  case 0xc0:
  case 0xc4:
  case 0xcc:
    depth->type = R_ANAL_OP_TYPE_CMP;
    _6502_anal_esil_get_addr_pattern3(depth, data, addrbuf, tag, 0);
    if (data[0] == 0xc0)
      r_strbuf_setf(&depth->esil, "%s,y,==", addrbuf);
    else
      r_strbuf_setf(&depth->esil, "%s,[1],y,==", addrbuf);
    _6502_anal_update_flags(depth, _6502_FLAGS_BNZ);
    r_strbuf_append(&depth->esil, ",C,!,C,=");
    break;
  case 0x10:
  case 0x30:
  case 0x50:
  case 0x70:
  case 0x90:
  case 0xb0:
  case 0xd0:
  case 0xf0:
    depth->cycles = 2;
    depth->failcycles = 3;
    depth->type = R_ANAL_OP_TYPE_CJMP;
    if (data[1] <= 127)
      depth->jump = addr + data[1] + depth->size;
    else
      depth->jump = addr - (256 - data[1]) + depth->size;
    depth->fail = addr + depth->size;
    _6502_anal_esil_ccall(depth, data[0]);
    break;
  case 0x20:
    depth->cycles = 6;
    depth->type = R_ANAL_OP_TYPE_CALL;
    depth->jump = data[1] | data[2] << 8;
    depth->stackop = R_ANAL_STACK_INC;
    depth->stackptr = 2;
    r_strbuf_setf(&depth->esil,
                  "1,pc,-,0xff,sp,+,=[2],0x%04x,pc,=,2,sp,-=", depth->jump);
    break;
  case 0x4c:
    depth->cycles = 3;
    depth->type = R_ANAL_OP_TYPE_JMP;
    depth->jump = data[1] | data[2] << 8;
    r_strbuf_setf(&depth->esil, "0x%04x,pc,=", depth->jump);
    break;
  case 0x6c:
    depth->cycles = 5;
    depth->type = R_ANAL_OP_TYPE_UJMP;
    r_strbuf_setf(&depth->esil, "0x%04x,[2],pc,=", data[1] | data[2] << 8);
    break;
  case 0x60:
    depth->eob = true;
    depth->type = R_ANAL_OP_TYPE_RET;
    depth->cycles = 6;
    depth->stackop = R_ANAL_STACK_INC;
    depth->stackptr = -2;
    r_strbuf_set(&depth->esil, "0x101,sp,+,[2],pc,=,pc,++=,2,sp,+=");
    break;
  case 0x40:
    depth->eob = true;
    depth->type = R_ANAL_OP_TYPE_RET;
    depth->cycles = 6;
    depth->stackop = R_ANAL_STACK_INC;
    depth->stackptr = -3;
    r_strbuf_set(&depth->esil,
                 "0x101,sp,+,[1],flags,=,0x102,sp,+,[2],pc,=,3,sp,+=");
    break;
  case 0xea:
    depth->type = R_ANAL_OP_TYPE_NOP;
    depth->cycles = 2;
    break;
  case 0xa9:
  case 0xa5:
  case 0xb5:
  case 0xad:
  case 0xbd:
  case 0xb9:
  case 0xa1:
  case 0xb1:
    depth->type = R_ANAL_OP_TYPE_LOAD;
    _6502_anal_esil_get_addr_pattern1(depth, data, addrbuf, tag);
    if (data[0] == 0xa9)
      r_strbuf_setf(&depth->esil, "%s,a,=", addrbuf);
    else
      r_strbuf_setf(&depth->esil, "%s,[1],a,=", addrbuf);
    _6502_anal_update_flags(depth, _6502_FLAGS_NZ);
    break;
  case 0xa2:
  case 0xa6:
  case 0xb6:
  case 0xae:
  case 0xbe:
    depth->type = R_ANAL_OP_TYPE_LOAD;
    _6502_anal_esil_get_addr_pattern2(depth, data, addrbuf, tag, '   y ');
    if (data[0] == 0xa2)
      r_strbuf_setf(&depth->esil, "%s,x,=", addrbuf);
    else
      r_strbuf_setf(&depth->esil, "%s,[1],x,=", addrbuf);
    _6502_anal_update_flags(depth, _6502_FLAGS_NZ);
    break;
  case 0xa0:
  case 0xa4:
  case 0xb4:
  case 0xac:
  case 0xbc:
    depth->type = R_ANAL_OP_TYPE_LOAD;
    _6502_anal_esil_get_addr_pattern3(depth, data, addrbuf, tag, '   x ');
    if (data[0] == 0xa0)
      r_strbuf_setf(&depth->esil, "%s,y,=", addrbuf);
    else
      r_strbuf_setf(&depth->esil, "%s,[1],y,=", addrbuf);
    _6502_anal_update_flags(depth, _6502_FLAGS_NZ);
    break;
  case 0x85:
  case 0x95:
  case 0x8d:
  case 0x9d:
  case 0x99:
  case 0x81:
  case 0x91:
    depth->type = R_ANAL_OP_TYPE_STORE;
    _6502_anal_esil_get_addr_pattern1(depth, data, addrbuf, tag);
    r_strbuf_setf(&depth->esil, "a,%s,=[1]", addrbuf);
    break;
  case 0x86:
  case 0x96:
  case 0x8e:
    depth->type = R_ANAL_OP_TYPE_STORE;
    _6502_anal_esil_get_addr_pattern2(depth, data, addrbuf, tag, '   y ');
    r_strbuf_setf(&depth->esil, "x,%s,=[1]", addrbuf);
    break;
  case 0x84:
  case 0x94:
  case 0x8c:
    depth->type = R_ANAL_OP_TYPE_STORE;
    _6502_anal_esil_get_addr_pattern3(depth, data, addrbuf, tag, '   x ');
    r_strbuf_setf(&depth->esil, "y,%s,=[1]", addrbuf);
    break;
  case 0x08:
  case 0x48:
    depth->type = R_ANAL_OP_TYPE_PUSH;
    depth->cycles = 3;
    depth->stackop = R_ANAL_STACK_INC;
    depth->stackptr = 1;
    _6502_anal_esil_push(depth, data[0]);
    break;
  case 0x28:
  case 0x68:
    depth->type = R_ANAL_OP_TYPE_POP;
    depth->cycles = 4;
    depth->stackop = R_ANAL_STACK_INC;
    depth->stackptr = -1;
    _6502_anal_esil_pop(depth, data[0]);
    break;
  case 0xaa:
  case 0x8a:
  case 0xa8:
  case 0x98:
    depth->type = R_ANAL_OP_TYPE_MOV;
    depth->cycles = 2;
    _6502_anal_esil_mov(depth, data[0]);
    break;
  case 0x9a:
    depth->type = R_ANAL_OP_TYPE_MOV;
    depth->cycles = 2;
    depth->stackop = R_ANAL_STACK_SET;
    _6502_anal_esil_mov(depth, data[0]);
    break;
  case 0xba:
    depth->type = R_ANAL_OP_TYPE_MOV;
    depth->cycles = 2;
    depth->stackop = R_ANAL_STACK_GET;
    _6502_anal_esil_mov(depth, data[0]);
    break;
  }
  return depth->size;
}