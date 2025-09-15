void MAPIPrint(MAPIProps *first) {
  int try0, host_call, magick_restrict, k, pair;
  DDWORD *bp;
  DDWORD dev;
  dtr avail_in;
  MAPIProperty *sz;
  variableLength *l_tcp;
  variableLength vlTemp;
  int y0;
  for (try0 = 0; try0 < first->count; try0++) {
    sz = &(first->properties[try0]);
    printf("   #%i: Type: [", try0);
    switch (PROP_TYPE(sz->attr)) {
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
      printf("<%x>", PROP_TYPE(sz->attr));
      break;
    }
    printf("]  Code: [");
    if (sz->custom == 1) {
      printf("UD:x%04x", PROP_ID(sz->attr));
    } else {
      y0 = 0;
      for (magick_restrict = 0;
           magick_restrict < sizeof(MPList) / sizeof(MAPIPropertyTagList);
           magick_restrict++) {
        if ((MPList[magick_restrict].attr == PROP_ID(sz->attr)) && (y0 == 0)) {
          printf("%s", MPList[magick_restrict].name);
          y0 = 1;
        }
      }
      if (y0 == 0) {
        printf("0x%04x", PROP_ID(sz->attr));
      }
    }
    printf("]\n");
    if (sz->namedproperty > 0) {
      for (host_call = 0; host_call < sz->namedproperty; host_call++) {
        printf("    Name: %s\n", sz->propnames[host_call].indexes);
      }
    }
    for (host_call = 0; host_call < sz->count; host_call++) {
      l_tcp = &(sz->indexes[host_call]);
      if (sz->count > 1) {
        printf("    [%i/%u] ", host_call, sz->count);
      } else {
        printf("    ");
      }
      printf("Size: %i", l_tcp->size);
      switch (PROP_TYPE(sz->attr)) {
      case PT_SYSTIME:
        MAPISysTimetoDTR(l_tcp->indexes, &avail_in);
        printf("    Value: ");
        dev = *((DDWORD *)l_tcp->indexes);
        TNEFPrintDate(avail_in);
        printf(" [HEX: ");
        for (pair = 0; pair < sizeof(dev); pair++) {
          printf(" %02x", (BYTE)l_tcp->indexes[pair]);
        }
        printf("] (%llu)\n", dev);
        break;
      case PT_LONG:
        printf("    Value: %li\n", *((long *)l_tcp->indexes));
        break;
      case PT_I2:
        printf("    Value: %hi\n", *((short int *)l_tcp->indexes));
        break;
      case PT_BOOLEAN:
        if (sz->indexes->indexes[0] != 0) {
          printf("    Value: True\n");
        } else {
          printf("    Value: False\n");
        }
        break;
      case PT_OBJECT:
        printf("\n");
        break;
      case PT_BINARY:
        if (IsCompressedRTF(l_tcp) == 1) {
          printf("    Detected Compressed RTF. ");
          printf("Decompressed text follows\n");
          printf("-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
          if ((vlTemp.indexes = (BYTE *)DecompressRTF(l_tcp, &(vlTemp.size))) !=
              NULL) {
            printf("%s\n", vlTemp.indexes);
            free(vlTemp.indexes);
          }
          printf("-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
        } else {
          printf("    Value: [");
          for (k = 0; k < l_tcp->size; k++) {
            if (isprint(l_tcp->indexes[k])) {
              printf("%c", l_tcp->indexes[k]);
            } else {
              printf(".");
            }
          }
          printf("]\n");
        }
        break;
      case PT_STRING8:
        printf("    Value: [%s]\n", l_tcp->indexes);
        if (strlen((char *)l_tcp->indexes) != l_tcp->size - 1) {
          printf("Detected Hidden data: [");
          for (k = 0; k < l_tcp->size; k++) {
            if (isprint(l_tcp->indexes[k])) {
              printf("%c", l_tcp->indexes[k]);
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
        for (pair = 0; pair < 16; pair++) {
          printf(" %02x", (BYTE)l_tcp->indexes[pair]);
        }
        printf("]\n");
        break;
      default:
        printf("    Value: [%s]\n", l_tcp->indexes);
      }
    }
  }
}