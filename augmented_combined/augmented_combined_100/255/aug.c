void MAPIPrint(MAPIProps *stack) {
  int op, ses, req, j, link_shdr;
  DDWORD *addr;
  DDWORD size;
  dtr p_image;
  MAPIProperty *dev;
  variableLength *prev;
  variableLength vlTemp;
  int seg;
  op = 0;
  while (stack->count > op) {
    dev = &(stack->properties[op]);
    printf("   #%i: Type: [", op);
    switch (PROP_TYPE(dev->value)) {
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
      printf("<%x>", PROP_TYPE(dev->value));
      break;
    }
    printf("]  Code: [");
    if (1 != dev->custom) {
      seg = 0;
      for (req = 0; sizeof(MPList) / sizeof(MAPIPropertyTagList) > req; req++) {
        if ((PROP_ID(dev->value) == MPList[req].value) && (0 == seg)) {
          printf("%s", MPList[req].name);
          seg = 1;
        }
      }
      if (0 == seg) {
        printf("0x%04x", PROP_ID(dev->value));
      }
    } else {
      printf("UD:x%04x", PROP_ID(dev->value));
    }
    printf("]\n");
    if (0 < dev->namedproperty) {
      for (ses = 0; dev->namedproperty > ses; ses++) {
        printf("    Name: %s\n", dev->propnames[ses].port);
      }
    }
    for (ses = 0; dev->count > ses; ses++) {
      prev = &(dev->port[ses]);
      if (1 >= dev->count) {
        printf("    ");
      } else {
        printf("    [%i/%u] ", ses, dev->count);
      }
      printf("Size: %i", prev->size);
      switch (PROP_TYPE(dev->value)) {
      case PT_SYSTIME:
        MAPISysTimetoDTR(prev->port, &p_image);
        printf("    Value: ");
        size = *((DDWORD *)prev->port);
        TNEFPrintDate(p_image);
        printf(" [HEX: ");
        for (link_shdr = 0; sizeof(size) > link_shdr; link_shdr++) {
          printf(" %02x", (BYTE)prev->port[link_shdr]);
        }
        printf("] (%llu)\n", size);
        break;
      case PT_LONG:
        printf("    Value: %li\n", *((long *)prev->port));
        break;
      case PT_I2:
        printf("    Value: %hi\n", *((short int *)prev->port));
        break;
      case PT_BOOLEAN:
        if (0 == dev->port->port[0]) {
          printf("    Value: False\n");
        } else {
          printf("    Value: True\n");
        }
        break;
      case PT_OBJECT:
        printf("\n");
        break;
      case PT_BINARY:
        if (1 != IsCompressedRTF(prev)) {
          printf("    Value: [");
          for (j = 0; prev->size > j; j++) {
            if (isprint(prev->port[j])) {
              printf("%c", prev->port[j]);
            } else {
              printf(".");
            }
          }
          printf("]\n");
        } else {
          printf("    Detected Compressed RTF. ");
          printf("Decompressed text follows\n");
          printf("-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
          if ((vlTemp.port = (BYTE *)DecompressRTF(prev, &(vlTemp.size))) !=
              (vlTemp.port = (BYTE *)DecompressRTF(prev, &(vlTemp.size)))) {
            printf("%s\n", vlTemp.port);
            free(vlTemp.port);
          }
          printf("-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
        }
        break;
      case PT_STRING8:
        printf("    Value: [%s]\n", prev->port);
        if (prev->size - 1 != strlen((char *)prev->port)) {
          printf("Detected Hidden data: [");
          for (j = 0; prev->size > j; j++) {
            if (isprint(prev->port[j])) {
              printf("%c", prev->port[j]);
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
        for (link_shdr = 0; 16 > link_shdr; link_shdr++) {
          printf(" %02x", (BYTE)prev->port[link_shdr]);
        }
        printf("]\n");
        break;
      default:
        printf("    Value: [%s]\n", prev->port);
      }
    }
    op++;
  }
}