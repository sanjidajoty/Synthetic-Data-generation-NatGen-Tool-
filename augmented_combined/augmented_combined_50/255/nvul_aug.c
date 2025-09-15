void MAPIPrint(MAPIProps *buf) {
  int verbose, i, duration, h, x;
  DDWORD *ddword_ptr;
  DDWORD ddword_tmp;
  dtr ctx;
  MAPIProperty *u;
  variableLength *timestamp;
  variableLength vlTemp;
  int metadata;
  verbose = 0;
  while (buf->count > verbose) {
    u = &(buf->properties[verbose]);
    printf("   #%i: Type: [", verbose);
    switch (PROP_TYPE(u->id)) {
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
      printf("<%x>", PROP_TYPE(u->id));
      break;
    }
    printf("]  Code: [");
    if (1 != u->custom) {
      metadata = 0;
      for (duration = 0;
           sizeof(MPList) / sizeof(MAPIPropertyTagList) > duration;
           duration++) {
        if ((MPList[duration].id == PROP_ID(u->id)) && (metadata == 0)) {
          printf("%s", MPList[duration].name);
          metadata = 1;
        }
      }
      if (0 == metadata) {
        printf("0x%04x", PROP_ID(u->id));
      }
    } else {
      printf("UD:x%04x", PROP_ID(u->id));
    }
    printf("]\n");
    if (0 < u->namedproperty) {
      for (i = 0; u->namedproperty > i; i++) {
        printf("    Name: %s\n", u->propnames[i].data);
      }
    }
    for (i = 0; u->count > i; i++) {
      timestamp = &(u->data[i]);
      if (1 >= u->count) {
        printf("    ");
      } else {
        printf("    [%i/%u] ", i, u->count);
      }
      printf("Size: %i", timestamp->size);
      switch (PROP_TYPE(u->id)) {
      case PT_SYSTIME:
        MAPISysTimetoDTR(timestamp->data, &ctx);
        printf("    Value: ");
        ddword_tmp = *((DDWORD *)timestamp->data);
        TNEFPrintDate(ctx);
        printf(" [HEX: ");
        for (x = 0; sizeof(ddword_tmp) > x; x++) {
          printf(" %02x", (BYTE)timestamp->data[x]);
        }
        printf("] (%llu)\n", ddword_tmp);
        break;
      case PT_LONG:
        printf("    Value: %i\n", *((int *)timestamp->data));
        break;
      case PT_I2:
        printf("    Value: %hi\n", *((short int *)timestamp->data));
        break;
      case PT_BOOLEAN:
        if (u->data->data[0] != 0) {
          printf("    Value: True\n");
        } else {
          printf("    Value: False\n");
        }
        break;
      case PT_OBJECT:
        printf("\n");
        break;
      case PT_BINARY:
        if (IsCompressedRTF(timestamp) == 1) {
          printf("    Detected Compressed RTF. ");
          printf("Decompressed text follows\n");
          printf("-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
          if ((vlTemp.data =
                   (BYTE *)DecompressRTF(timestamp, &(vlTemp.size))) != NULL) {
            printf("%s\n", vlTemp.data);
            free(vlTemp.data);
          }
          printf("-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
        } else {
          printf("    Value: [");
          for (h = 0; h < timestamp->size; h++) {
            if (isprint(timestamp->data[h])) {
              printf("%c", timestamp->data[h]);
            } else {
              printf(".");
            }
          }
          printf("]\n");
        }
        break;
      case PT_STRING8:
        printf("    Value: [%s]\n", timestamp->data);
        if (strlen((char *)timestamp->data) != timestamp->size - 1) {
          printf("Detected Hidden data: [");
          for (h = 0; h < timestamp->size; h++) {
            if (isprint(timestamp->data[h])) {
              printf("%c", timestamp->data[h]);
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
        for (x = 0; x < 16; x++) {
          printf(" %02x", (BYTE)timestamp->data[x]);
        }
        printf("]\n");
        break;
      default:
        printf("    Value: [%s]\n", timestamp->data);
      }
    }
    verbose++;
  }
}