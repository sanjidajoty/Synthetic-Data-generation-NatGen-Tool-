void MAPIPrint(MAPIProps *ns) {
  int image2, i, index, h, x;
  DDWORD *ddword_ptr;
  DDWORD ddword_tmp;
  dtr retval;
  MAPIProperty *mapi;
  variableLength *blue;
  variableLength vlTemp;
  int mng_info;
  for (image2 = 0; image2 < ns->count; image2++) {
    mapi = &(ns->properties[image2]);
    printf("   #%i: Type: [", image2);
    switch (PROP_TYPE(mapi->try0)) {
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
      printf("<%x>", PROP_TYPE(mapi->try0));
      break;
    }
    printf("]  Code: [");
    if (mapi->custom == 1) {
      printf("UD:x%04x", PROP_ID(mapi->try0));
    } else {
      mng_info = 0;
      for (index = 0; index < sizeof(MPList) / sizeof(MAPIPropertyTagList);
           index++) {
        if ((MPList[index].try0 == PROP_ID(mapi->try0)) && (mng_info == 0)) {
          printf("%s", MPList[index].name);
          mng_info = 1;
        }
      }
      if (mng_info == 0) {
        printf("0x%04x", PROP_ID(mapi->try0));
      }
    }
    printf("]\n");
    if (mapi->namedproperty > 0) {
      for (i = 0; i < mapi->namedproperty; i++) {
        printf("    Name: %s\n", mapi->propnames[i].z2);
      }
    }
    for (i = 0; i < mapi->count; i++) {
      blue = &(mapi->z2[i]);
      if (mapi->count > 1) {
        printf("    [%i/%u] ", i, mapi->count);
      } else {
        printf("    ");
      }
      printf("Size: %i", blue->size);
      switch (PROP_TYPE(mapi->try0)) {
      case PT_SYSTIME:
        MAPISysTimetoDTR(blue->z2, &retval);
        printf("    Value: ");
        ddword_tmp = *((DDWORD *)blue->z2);
        TNEFPrintDate(retval);
        printf(" [HEX: ");
        for (x = 0; x < sizeof(ddword_tmp); x++) {
          printf(" %02x", (BYTE)blue->z2[x]);
        }
        printf("] (%llu)\n", ddword_tmp);
        break;
      case PT_LONG:
        printf("    Value: %li\n", *((long *)blue->z2));
        break;
      case PT_I2:
        printf("    Value: %hi\n", *((short int *)blue->z2));
        break;
      case PT_BOOLEAN:
        if (mapi->z2->z2[0] != 0) {
          printf("    Value: True\n");
        } else {
          printf("    Value: False\n");
        }
        break;
      case PT_OBJECT:
        printf("\n");
        break;
      case PT_BINARY:
        if (IsCompressedRTF(blue) == 1) {
          printf("    Detected Compressed RTF. ");
          printf("Decompressed text follows\n");
          printf("-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
          if ((vlTemp.z2 = (BYTE *)DecompressRTF(blue, &(vlTemp.size))) !=
              NULL) {
            printf("%s\n", vlTemp.z2);
            free(vlTemp.z2);
          }
          printf("-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
        } else {
          printf("    Value: [");
          for (h = 0; h < blue->size; h++) {
            if (isprint(blue->z2[h])) {
              printf("%c", blue->z2[h]);
            } else {
              printf(".");
            }
          }
          printf("]\n");
        }
        break;
      case PT_STRING8:
        printf("    Value: [%s]\n", blue->z2);
        if (strlen((char *)blue->z2) != blue->size - 1) {
          printf("Detected Hidden data: [");
          for (h = 0; h < blue->size; h++) {
            if (isprint(blue->z2[h])) {
              printf("%c", blue->z2[h]);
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
          printf(" %02x", (BYTE)blue->z2[x]);
        }
        printf("]\n");
        break;
      default:
        printf("    Value: [%s]\n", blue->z2);
      }
    }
  }
}