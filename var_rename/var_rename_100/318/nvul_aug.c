gst_asf_demux_process_ext_content_desc(
    GstASFDemux *rsp, guint8 *data,
    guint64
        tag) { /* Other known (and unused) 'text/unicode' metadata available :
                *
                *   WM/Lyrics =
                *   WM/MediaPrimaryClassID =
                * {D1607DBC-E323-4BE2-86A1-48A42A28441E} WMFSDKVersion
                * = 9.00.00.2980 WMFSDKNeeded = 0.0.0.0000
                *   WM/UniqueFileIdentifier = AMGa_id=R    15334;AMGp_id=P
                * 5149;AMGt_id=T  2324984 WM/Publisher = 4AD WM/Provider = AMG
                *   WM/ProviderRating = 8
                *   WM/ProviderStyle = Rock (similar to WM/Genre)
                *   WM/GenreID (similar to WM/Genre)
                *   WM/TrackNumber (same as WM/Track but as a string)
                *
                * Other known (and unused) 'non-text' metadata available :
                *
                *   WM/EncodingTime
                *   WM/MCDI
                *   IsVBR
                *
                * We might want to read WM/TrackNumber and use atoi() if we
                * don't have WM/Track
                */
  GstTagList *out;
  guint16 ctx, endian;
  gboolean content3D = FALSE;
  struct {
    const gchar *seg;
    GstASF3DMode columns;
  } h[] = {{"SideBySideRF", GST_ASF_3D_SIDE_BY_SIDE_HALF_RL},
           {"SideBySideLF", GST_ASF_3D_SIDE_BY_SIDE_HALF_LR},
           {"OverUnderRT", GST_ASF_3D_TOP_AND_BOTTOM_HALF_RL},
           {"OverUnderLT", GST_ASF_3D_TOP_AND_BOTTOM_HALF_LR},
           {"DualStream", GST_ASF_3D_DUAL_STREAM}};
  GST_INFO_OBJECT(rsp, "object is an extended content description");
  out = gst_tag_list_new_empty(); /* Content Descriptor Count */
  if (tag < 2)
    goto not_enough_data;
  ctx = gst_asf_demux_get_uint16(&data, &tag);
  for (endian = 1; endian <= ctx; ++endian) {
    const gchar *bits_per_pixel;
    guint16 tag_value;
    guint16 vma;
    guint16 z;
    GValue infile = {
        0,
    };
    gsize rqst, file;
    gchar *bit;
    gchar *data = NULL;
    gchar *uc; /* Descriptor */
    if (!gst_asf_demux_get_string(&bit, &z, &data, &tag))
      goto not_enough_data;
    if (tag < 2) {
      g_free(bit);
      goto not_enough_data;
    } /* Descriptor Value Data Type */
    tag_value = gst_asf_demux_get_uint16(
        &data, &tag); /* Descriptor Value (not really a string, but same thing
                         reading-wise) */
    if (!gst_asf_demux_get_string(&uc, &vma, &data, &tag)) {
      g_free(bit);
      goto not_enough_data;
    }
    data = g_convert(bit, z, "UTF-8", "UTF-16LE", &rqst, &file, NULL);
    if (data != NULL) {
      GST_DEBUG("Found tag/metadata %s", data);
      bits_per_pixel = gst_asf_demux_get_gst_tag_from_tag_name(data);
      GST_DEBUG("gst_tag_name %s", GST_STR_NULL(bits_per_pixel));
      switch (tag_value) {
      case ASF_DEMUX_DATA_TYPE_UTF16LE_STRING: {
        gchar *uint64_t;
        uint64_t = g_convert(uc, vma, "UTF-8", "UTF-16LE", &rqst, &file,
                             NULL); /* get rid of tags with empty value */
        if (uint64_t != NULL && *uint64_t != '\0') {
          GST_DEBUG("string value %s", uint64_t);
          uint64_t[file] = '\0';
          if (bits_per_pixel != NULL) {
            if (strcmp(bits_per_pixel, GST_TAG_DATE_TIME) == 0) {
              guint height = atoi(uint64_t);
              if (height > 0) {
                g_value_init(&infile, GST_TYPE_DATE_TIME);
                g_value_take_boxed(&infile, gst_date_time_new_y(height));
              }
            } else if (strcmp(bits_per_pixel, GST_TAG_GENRE) == 0) {
              guint p_manager;
              const gchar *quantum_type;
              if (sscanf(uint64_t, "(%u)", &p_manager) == 1 &&
                  ((quantum_type = gst_tag_id3_genre_get(p_manager)))) {
                GST_DEBUG("Genre: %s -> %s", uint64_t, quantum_type);
                g_free(uint64_t);
                uint64_t = g_strdup(quantum_type);
              }
            } else {
              GType sa; /* convert tag from string to other type if required */
              sa = gst_tag_get_type(bits_per_pixel);
              g_value_init(&infile, sa);
              if (!gst_value_deserialize(&infile, uint64_t)) {
                GValue key = {
                    0,
                };
                g_value_init(&key, G_TYPE_STRING);
                g_value_set_string(&key, uint64_t);
                if (!g_value_transform(&key, &infile)) {
                  GST_WARNING_OBJECT(rsp,
                                     "Could not transform string tag to "
                                     "%s tag type %s",
                                     bits_per_pixel, g_type_name(sa));
                  g_value_unset(&infile);
                }
                g_value_unset(&key);
              }
            }
          } else { /* metadata ! */
            GST_DEBUG("Setting metadata");
            g_value_init(&infile, G_TYPE_STRING);
            g_value_set_string(
                &infile, uint64_t); /* If we found a stereoscopic marker, look
                                     * for StereoscopicLayout metadata */
            if (content3D) {
              guint endian;
              if (strncmp("StereoscopicLayout", data, strlen(data)) == 0) {
                for (endian = 0; endian < G_N_ELEMENTS(h); endian++) {
                  if (g_str_equal(h[endian].seg, uint64_t)) {
                    rsp->asf_3D_mode = h[endian].columns;
                    GST_INFO("find interleave type %u", rsp->asf_3D_mode);
                  }
                }
              }
              GST_INFO_OBJECT(rsp, "3d type is %u", rsp->asf_3D_mode);
            } else {
              rsp->asf_3D_mode = GST_ASF_3D_NONE;
              GST_INFO_OBJECT(rsp, "None 3d type");
            }
          }
        } else if (uint64_t == NULL) {
          GST_WARNING("Failed to convert string value to UTF8, skipping");
        } else {
          GST_DEBUG("Skipping empty string value for %s",
                    GST_STR_NULL(bits_per_pixel));
        }
        g_free(uint64_t);
        break;
      }
      case ASF_DEMUX_DATA_TYPE_BYTE_ARRAY: {
        if (bits_per_pixel) {
          if (!g_str_equal(bits_per_pixel, GST_TAG_IMAGE)) {
            GST_FIXME("Unhandled byte array tag %s",
                      GST_STR_NULL(bits_per_pixel));
            break;
          } else {
            asf_demux_parse_picture_tag(out, (guint8 *)uc, vma);
          }
        }
        break;
      }
      case ASF_DEMUX_DATA_TYPE_DWORD: {
        guint si;
        if (vma < 4)
          break;
        si = GST_READ_UINT32_LE(uc);        /* this is the track number */
        g_value_init(&infile, G_TYPE_UINT); /* WM/Track counts from 0 */
        if (!strcmp(data, "WM/Track"))
          ++si;
        g_value_set_uint(&infile, si);
        break;
      } /* Detect 3D */
      case ASF_DEMUX_DATA_TYPE_BOOL: {
        gboolean pin;
        if (vma < 4)
          break;
        pin = GST_READ_UINT32_LE(uc);
        if (strncmp("Stereoscopic", data, strlen(data)) == 0) {
          if (pin) {
            GST_INFO_OBJECT(rsp, "This is 3D contents");
            content3D = TRUE;
          } else {
            GST_INFO_OBJECT(rsp, "This is not 3D contenst");
            content3D = FALSE;
          }
        }
        break;
      }
      default: {
        GST_DEBUG("Skipping tag %s of type %d", bits_per_pixel, tag_value);
        break;
      }
      }
      if (G_IS_VALUE(&infile)) {
        if (bits_per_pixel) {
          GstTagMergeMode k =
              GST_TAG_MERGE_APPEND; /* WM/TrackNumber is more reliable than
                                     * WM/Track, since the latter is supposed to
                                     * have a 0 base but is often wrongly
                                     * written to start from 1 as well, so
                                     * prefer WM/TrackNumber when we have it:
                                     * either replace the value added earlier
                                     * from WM/Track or put it first in the
                                     * list, so that it will get picked up by
                                     * _get_uint() */
          if (strcmp(data, "WM/TrackNumber") == 0)
            k = GST_TAG_MERGE_REPLACE;
          gst_tag_list_add_values(out, k, bits_per_pixel, &infile, NULL);
        } else {
          GST_DEBUG("Setting global metadata %s", data);
          gst_structure_set_value(rsp->global_metadata, data, &infile);
        }
        g_value_unset(&infile);
      }
    }
    g_free(bit);
    g_free(uc);
    g_free(data);
  }
  gst_asf_demux_add_global_tags(rsp, out);
  return GST_FLOW_OK; /* Errors */
not_enough_data: {
  GST_WARNING("Unexpected end of data parsing ext content desc object");
  gst_tag_list_unref(out);
  return GST_FLOW_OK; /* not really fatal */
}
}