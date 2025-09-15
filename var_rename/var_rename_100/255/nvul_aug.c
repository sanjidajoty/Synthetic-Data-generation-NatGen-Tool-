void MAPIPrint(MAPIProps *tmp2) {
  int sv, k, l, j, uint32_t;
  DDWORD *l_tcp;
  DDWORD packet;
  dtr method;
  MAPIProperty *gb;
  variableLength *reg;
  variableLength vlTemp;
  int read_property;
  for (sv = 0; sv < tmp2->count; sv++) {
    gb = &(tmp2->properties[sv]);
    printf("   #%i: Type: [", sv);
    switch (PROP_TYPE(gb->maxval)) {
    case PT_UNSPECIFIED:
      printf("  NONE   ");
      break;
    case PT_NULL:
      printf("  NULL   ");
      break;
    case PT_I2:
      printf("   I2    ");
      break;
    case PT_LONG:
      printf("  LONG   ");
      break;
    case PT_R4:
      printf("   R4    ");
      break;
    case PT_DOUBLE:
      printf(" DOUBLE  ");
      break;
    case PT_CURRENCY:
      printf("CURRENCY ");
      break;
    case PT_APPTIME:
      printf("APP TIME ");
      break;
    case PT_ERROR:
      printf("  ERROR  ");
      break;
    case PT_BOOLEAN:
      printf(" BOOLEAN ");
      break;
    case PT_OBJECT:
      printf(" OBJECT  ");
      break;
    case PT_I8:
      printf("   I8    ");
      break;
    case PT_STRING8:
      printf(" STRING8 ");
      break;
    case PT_UNICODE:
      printf(" UNICODE ");
      break;
    case PT_SYSTIME:
      printf("SYS TIME ");
      break;
    case PT_CLSID:
      printf("OLE GUID ");
      break;
    case PT_BINARY:
      printf(" BINARY  ");
      break;
    default:
      printf("<%x>", PROP_TYPE(gb->maxval));
      break;
    }
    printf("]  Code: [");
    if (gb->custom == 1) {
      printf("UD:x%04x", PROP_ID(gb->maxval));
    } else {
      read_property = 0;
      for (l = 0; l < sizeof(MPList) / sizeof(MAPIPropertyTagList); l++) {
        if ((MPList[l].maxval == PROP_ID(gb->maxval)) && (read_property == 0)) {
          printf("%s", MPList[l].name);
          read_property = 1;
        }
      }
      if (read_property == 0) {
        printf("0x%04x", PROP_ID(gb->maxval));
      }
    }
    printf("]\n");
    if (gb->namedproperty > 0) {
      for (k = 0; k < gb->namedproperty; k++) {
        printf("    Name: %s\n", gb->propnames[k].entry);
      }
    }
    for (k = 0; k < gb->count; k++) {
      reg = &(gb->entry[k]);
      if (gb->count > 1) {
        printf("    [%i/%u] ", k, gb->count);
      } else {
        printf("    ");
      }
      printf("Size: %i", reg->size);
      switch (PROP_TYPE(gb->maxval)) {
      case PT_SYSTIME:
        MAPISysTimetoDTR(reg->entry, &method);
        printf("    Value: ");
        packet = *((DDWORD *)reg->entry);
        TNEFPrintDate(method);
        printf(" [HEX: ");
        for (uint32_t = 0; uint32_t < sizeof(packet); uint32_t++) {
          printf(" %02x", (BYTE)reg->entry[uint32_t]);
        }
        printf("] (%llu)\n", packet);
        break;
      case PT_LONG:
        printf("    Value: %i\n", *((int *)reg->entry));
        break;
      case PT_I2:
        printf("    Value: %hi\n", *((short int *)reg->entry));
        break;
      case PT_BOOLEAN:
        if (gb->entry->entry[0] != 0) {
          printf("    Value: True\n");
        } else {
          printf("    Value: False\n");
        }
        break;
      case PT_OBJECT:
        printf("\n");
        break;
      case PT_BINARY:
        if (IsCompressedRTF(reg) == 1) {
          printf("    Detected Compressed RTF. ");
          printf("Decompressed text follows\n");
          printf("-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
          if ((vlTemp.entry = (BYTE *)DecompressRTF(reg, &(vlTemp.size))) !=
              NULL) {
            printf("%s\n", vlTemp.entry);
            free(vlTemp.entry);
          }
          printf("-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
        } else {
          printf("    Value: [");
          for (j = 0; j < reg->size; j++) {
            if (isprint(reg->entry[j])) {
              printf("%c", reg->entry[j]);
            } else {
              printf(".");
            }
          }
          printf("]\n");
        }
        break;
      case PT_STRING8:
        printf("    Value: [%s]\n", reg->entry);
        if (strlen((char *)reg->entry) != reg->size - 1) {
          printf("Detected Hidden data: [");
          for (j = 0; j < reg->size; j++) {
            if (isprint(reg->entry[j])) {
              printf("%c", reg->entry[j]);
            } else {
              printf(".");
            }
          }
          printf("]\n");
        }
        break;
      case PT_CLSID:
        printf("    Value: ");
        printf("[HEX: ");
        for (uint32_t = 0; uint32_t < 16; uint32_t++) {
          printf(" %02x", (BYTE)reg->entry[uint32_t]);
        }
        printf("]\n");
        break;
      default:
        printf("    Value: [%s]\n", reg->entry);
      }
    }
  }
}