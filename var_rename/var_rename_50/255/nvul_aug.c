void MAPIPrint(MAPIProps *e_shnum) {
  int rpy, i, s, context, x;
  DDWORD *ddword_ptr;
  DDWORD ddword_tmp;
  dtr rqst;
  MAPIProperty *mapi;
  variableLength *debug;
  variableLength vlTemp;
  int found;
  for (rpy = 0; rpy < e_shnum->count; rpy++) {
    mapi = &(e_shnum->properties[rpy]);
    printf("   #%i: Type: [", rpy);
    switch (PROP_TYPE(mapi->id)) {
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
      printf("<%x>", PROP_TYPE(mapi->id));
      break;
    }
    printf("]  Code: [");
    if (mapi->custom == 1) {
      printf("UD:x%04x", PROP_ID(mapi->id));
    } else {
      found = 0;
      for (s = 0; s < sizeof(MPList) / sizeof(MAPIPropertyTagList); s++) {
        if ((MPList[s].id == PROP_ID(mapi->id)) && (found == 0)) {
          printf("%s", MPList[s].name);
          found = 1;
        }
      }
      if (found == 0) {
        printf("0x%04x", PROP_ID(mapi->id));
      }
    }
    printf("]\n");
    if (mapi->namedproperty > 0) {
      for (i = 0; i < mapi->namedproperty; i++) {
        printf("    Name: %s\n", mapi->propnames[i].m);
      }
    }
    for (i = 0; i < mapi->count; i++) {
      debug = &(mapi->m[i]);
      if (mapi->count > 1) {
        printf("    [%i/%u] ", i, mapi->count);
      } else {
        printf("    ");
      }
      printf("Size: %i", debug->size);
      switch (PROP_TYPE(mapi->id)) {
      case PT_SYSTIME:
        MAPISysTimetoDTR(debug->m, &rqst);
        printf("    Value: ");
        ddword_tmp = *((DDWORD *)debug->m);
        TNEFPrintDate(rqst);
        printf(" [HEX: ");
        for (x = 0; x < sizeof(ddword_tmp); x++) {
          printf(" %02x", (BYTE)debug->m[x]);
        }
        printf("] (%llu)\n", ddword_tmp);
        break;
      case PT_LONG:
        printf("    Value: %i\n", *((int *)debug->m));
        break;
      case PT_I2:
        printf("    Value: %hi\n", *((short int *)debug->m));
        break;
      case PT_BOOLEAN:
        if (mapi->m->m[0] != 0) {
          printf("    Value: True\n");
        } else {
          printf("    Value: False\n");
        }
        break;
      case PT_OBJECT:
        printf("\n");
        break;
      case PT_BINARY:
        if (IsCompressedRTF(debug) == 1) {
          printf("    Detected Compressed RTF. ");
          printf("Decompressed text follows\n");
          printf("-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
          if ((vlTemp.m = (BYTE *)DecompressRTF(debug, &(vlTemp.size))) !=
              NULL) {
            printf("%s\n", vlTemp.m);
            free(vlTemp.m);
          }
          printf("-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
        } else {
          printf("    Value: [");
          for (context = 0; context < debug->size; context++) {
            if (isprint(debug->m[context])) {
              printf("%c", debug->m[context]);
            } else {
              printf(".");
            }
          }
          printf("]\n");
        }
        break;
      case PT_STRING8:
        printf("    Value: [%s]\n", debug->m);
        if (strlen((char *)debug->m) != debug->size - 1) {
          printf("Detected Hidden data: [");
          for (context = 0; context < debug->size; context++) {
            if (isprint(debug->m[context])) {
              printf("%c", debug->m[context]);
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
          printf(" %02x", (BYTE)debug->m[x]);
        }
        printf("]\n");
        break;
      default:
        printf("    Value: [%s]\n", debug->m);
      }
    }
  }
}