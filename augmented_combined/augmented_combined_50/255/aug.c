void MAPIPrint(MAPIProps *test) {
  int j, types_size, minlen, h, offsets;
  DDWORD *ddword_ptr;
  DDWORD ddword_tmp;
  dtr try0;
  MAPIProperty *mapi;
  variableLength *mapidata;
  variableLength vlTemp;
  int found;
  j = 0;
  while (test->count > j) {
    mapi = &(test->properties[j]);
    printf("   #%i: Type: [", j);
    switch (PROP_TYPE(mapi->pin)) {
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
      printf("<%x>", PROP_TYPE(mapi->pin));
      break;
    }
    printf("]  Code: [");
    if (1 != mapi->custom) {
      found = 0;
      for (minlen = 0; sizeof(MPList) / sizeof(MAPIPropertyTagList) > minlen;
           minlen++) {
        if ((MPList[minlen].pin == PROP_ID(mapi->pin)) && (found == 0)) {
          printf("%s", MPList[minlen].name);
          found = 1;
        }
      }
      if (0 == found) {
        printf("0x%04x", PROP_ID(mapi->pin));
      }
    } else {
      printf("UD:x%04x", PROP_ID(mapi->pin));
    }
    printf("]\n");
    if (0 < mapi->namedproperty) {
      for (types_size = 0; mapi->namedproperty > types_size; types_size++) {
        printf("    Name: %s\n", mapi->propnames[types_size].options);
      }
    }
    for (types_size = 0; mapi->count > types_size; types_size++) {
      mapidata = &(mapi->options[types_size]);
      if (1 >= mapi->count) {
        printf("    ");
      } else {
        printf("    [%i/%u] ", types_size, mapi->count);
      }
      printf("Size: %i", mapidata->size);
      switch (PROP_TYPE(mapi->pin)) {
      case PT_SYSTIME:
        MAPISysTimetoDTR(mapidata->options, &try0);
        printf("    Value: ");
        ddword_tmp = *((DDWORD *)mapidata->options);
        TNEFPrintDate(try0);
        printf(" [HEX: ");
        for (offsets = 0; sizeof(ddword_tmp) > offsets; offsets++) {
          printf(" %02x", (BYTE)mapidata->options[offsets]);
        }
        printf("] (%llu)\n", ddword_tmp);
        break;
      case PT_LONG:
        printf("    Value: %li\n", *((long *)mapidata->options));
        break;
      case PT_I2:
        printf("    Value: %hi\n", *((short int *)mapidata->options));
        break;
      case PT_BOOLEAN:
        if (mapi->options->options[0] != 0) {
          printf("    Value: True\n");
        } else {
          printf("    Value: False\n");
        }
        break;
      case PT_OBJECT:
        printf("\n");
        break;
      case PT_BINARY:
        if (IsCompressedRTF(mapidata) == 1) {
          printf("    Detected Compressed RTF. ");
          printf("Decompressed text follows\n");
          printf("-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
          if ((vlTemp.options =
                   (BYTE *)DecompressRTF(mapidata, &(vlTemp.size))) != NULL) {
            printf("%s\n", vlTemp.options);
            free(vlTemp.options);
          }
          printf("-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
        } else {
          printf("    Value: [");
          for (h = 0; h < mapidata->size; h++) {
            if (isprint(mapidata->options[h])) {
              printf("%c", mapidata->options[h]);
            } else {
              printf(".");
            }
          }
          printf("]\n");
        }
        break;
      case PT_STRING8:
        printf("    Value: [%s]\n", mapidata->options);
        if (strlen((char *)mapidata->options) != mapidata->size - 1) {
          printf("Detected Hidden data: [");
          for (h = 0; h < mapidata->size; h++) {
            if (isprint(mapidata->options[h])) {
              printf("%c", mapidata->options[h]);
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
        for (offsets = 0; offsets < 16; offsets++) {
          printf(" %02x", (BYTE)mapidata->options[offsets]);
        }
        printf("]\n");
        break;
      default:
        printf("    Value: [%s]\n", mapidata->options);
      }
    }
    j++;
  }
}