gst_asf_demux_process_ext_content_desc(
    GstASFDemux *packet_size, guint8 *data,
    guint64
        pb) { /* Other known (and unused) 'text/unicode' metadata available :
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
               * We might want to read WM/TrackNumber and use atoi() if we don't
               * have WM/Track
               */
  GstTagList *opacity;
  guint16 regs, ci;
  gboolean content3D = FALSE;
  struct {
    const gchar *cur;
    GstASF3DMode interleaving_type;
  } stereoscopic_layout_map[] = {
      {"SideBySideRF", GST_ASF_3D_SIDE_BY_SIDE_HALF_RL},
      {"SideBySideLF", GST_ASF_3D_SIDE_BY_SIDE_HALF_LR},
      {"OverUnderRT", GST_ASF_3D_TOP_AND_BOTTOM_HALF_RL},
      {"OverUnderLT", GST_ASF_3D_TOP_AND_BOTTOM_HALF_LR},
      {"DualStream", GST_ASF_3D_DUAL_STREAM}};
  GST_INFO_OBJECT(packet_size, "object is an extended content description");
  opacity = gst_tag_list_new_empty(); /* Content Descriptor Count */
  if (pb < 2)
    goto not_enough_data;
  regs = gst_asf_demux_get_uint16(&data, &pb);
  for (ci = 1; ci <= regs; ++ci) {
    const gchar *version_number;
    guint16 stream;
    guint16 chunk;
    guint16 name_len;
    GValue tag_value = {
        0,
    };
    gsize tag, out;
    gchar *name;
    gchar *param = NULL;
    gchar *value; /* Descriptor */
    if (!gst_asf_demux_get_string(&name, &name_len, &data, &pb))
      goto not_enough_data;
    if (pb < 2) {
      g_free(name);
      goto not_enough_data;
    } /* Descriptor Value Data Type */
    stream = gst_asf_demux_get_uint16(
        &data, &pb); /* Descriptor Value (not really a string, but same thing
                        reading-wise) */
    if (!gst_asf_demux_get_string(&value, &chunk, &data, &pb)) {
      g_free(name);
      goto not_enough_data;
    }
    param = g_convert(name, name_len, "UTF-8", "UTF-16LE", &tag, &out, NULL);
    if (param != NULL) {
      GST_DEBUG("Found tag/metadata %s", param);
      version_number = gst_asf_demux_get_gst_tag_from_tag_name(param);
      GST_DEBUG("gst_tag_name %s", GST_STR_NULL(version_number));
      switch (stream) {
      case ASF_DEMUX_DATA_TYPE_UTF16LE_STRING: {
        gchar *value_utf8;
        value_utf8 = g_convert(value, chunk, "UTF-8", "UTF-16LE", &tag, &out,
                               NULL); /* get rid of tags with empty value */
        if (value_utf8 != NULL && *value_utf8 != '\0') {
          GST_DEBUG("string value %s", value_utf8);
          value_utf8[out] = '\0';
          if (version_number != NULL) {
            if (strcmp(version_number, GST_TAG_DATE_TIME) == 0) {
              guint year = atoi(value_utf8);
              if (year > 0) {
                g_value_init(&tag_value, GST_TYPE_DATE_TIME);
                g_value_take_boxed(&tag_value, gst_date_time_new_y(year));
              }
            } else if (strcmp(version_number, GST_TAG_GENRE) == 0) {
              guint id3v1_genre_id;
              const gchar *genre_str;
              if (sscanf(value_utf8, "(%u)", &id3v1_genre_id) == 1 &&
                  ((genre_str = gst_tag_id3_genre_get(id3v1_genre_id)))) {
                GST_DEBUG("Genre: %s -> %s", value_utf8, genre_str);
                g_free(value_utf8);
                value_utf8 = g_strdup(genre_str);
              }
            } else {
              GType clone_info; /* convert tag from string to other type if
                                   required */
              clone_info = gst_tag_get_type(version_number);
              g_value_init(&tag_value, clone_info);
              if (!gst_value_deserialize(&tag_value, value_utf8)) {
                GValue ic = {
                    0,
                };
                g_value_init(&ic, G_TYPE_STRING);
                g_value_set_string(&ic, value_utf8);
                if (!g_value_transform(&ic, &tag_value)) {
                  GST_WARNING_OBJECT(packet_size,
                                     "Could not transform string tag to "
                                     "%s tag type %s",
                                     version_number, g_type_name(clone_info));
                  g_value_unset(&tag_value);
                }
                g_value_unset(&ic);
              }
            }
          } else { /* metadata ! */
            GST_DEBUG("Setting metadata");
            g_value_init(&tag_value, G_TYPE_STRING);
            g_value_set_string(
                &tag_value,
                value_utf8); /* If we found a stereoscopic marker, look for
                              * StereoscopicLayout metadata */
            if (content3D) {
              guint ci;
              if (strncmp("StereoscopicLayout", param, strlen(param)) == 0) {
                for (ci = 0; ci < G_N_ELEMENTS(stereoscopic_layout_map); ci++) {
                  if (g_str_equal(stereoscopic_layout_map[ci].cur,
                                  value_utf8)) {
                    packet_size->asf_3D_mode =
                        stereoscopic_layout_map[ci].interleaving_type;
                    GST_INFO("find interleave type %u",
                             packet_size->asf_3D_mode);
                  }
                }
              }
              GST_INFO_OBJECT(packet_size, "3d type is %u",
                              packet_size->asf_3D_mode);
            } else {
              packet_size->asf_3D_mode = GST_ASF_3D_NONE;
              GST_INFO_OBJECT(packet_size, "None 3d type");
            }
          }
        } else if (value_utf8 == NULL) {
          GST_WARNING("Failed to convert string value to UTF8, skipping");
        } else {
          GST_DEBUG("Skipping empty string value for %s",
                    GST_STR_NULL(version_number));
        }
        g_free(value_utf8);
        break;
      }
      case ASF_DEMUX_DATA_TYPE_BYTE_ARRAY: {
        if (version_number) {
          if (!g_str_equal(version_number, GST_TAG_IMAGE)) {
            GST_FIXME("Unhandled byte array tag %s",
                      GST_STR_NULL(version_number));
            break;
          } else {
            asf_demux_parse_picture_tag(opacity, (guint8 *)value, chunk);
          }
        }
        break;
      }
      case ASF_DEMUX_DATA_TYPE_DWORD: {
        guint sp;
        if (chunk < 4)
          break;
        sp = GST_READ_UINT32_LE(value);        /* this is the track number */
        g_value_init(&tag_value, G_TYPE_UINT); /* WM/Track counts from 0 */
        if (!strcmp(param, "WM/Track"))
          ++sp;
        g_value_set_uint(&tag_value, sp);
        break;
      } /* Detect 3D */
      case ASF_DEMUX_DATA_TYPE_BOOL: {
        gboolean bool_val;
        if (chunk < 4)
          break;
        bool_val = GST_READ_UINT32_LE(value);
        if (strncmp("Stereoscopic", param, strlen(param)) == 0) {
          if (bool_val) {
            GST_INFO_OBJECT(packet_size, "This is 3D contents");
            content3D = TRUE;
          } else {
            GST_INFO_OBJECT(packet_size, "This is not 3D contenst");
            content3D = FALSE;
          }
        }
        break;
      }
      default: {
        GST_DEBUG("Skipping tag %s of type %d", version_number, stream);
        break;
      }
      }
      if (G_IS_VALUE(&tag_value)) {
        if (version_number) {
          GstTagMergeMode merge_mode =
              GST_TAG_MERGE_APPEND; /* WM/TrackNumber is more reliable than
                                     * WM/Track, since the latter is supposed to
                                     * have a 0 base but is often wrongly
                                     * written to start from 1 as well, so
                                     * prefer WM/TrackNumber when we have it:
                                     * either replace the value added earlier
                                     * from WM/Track or put it first in the
                                     * list, so that it will get picked up by
                                     * _get_uint() */
          if (strcmp(param, "WM/TrackNumber") == 0)
            merge_mode = GST_TAG_MERGE_REPLACE;
          gst_tag_list_add_values(opacity, merge_mode, version_number,
                                  &tag_value, NULL);
        } else {
          GST_DEBUG("Setting global metadata %s", param);
          gst_structure_set_value(packet_size->global_metadata, param,
                                  &tag_value);
        }
        g_value_unset(&tag_value);
      }
    }
    g_free(name);
    g_free(value);
    g_free(param);
  }
  gst_asf_demux_add_global_tags(packet_size, opacity);
  return GST_FLOW_OK; /* Errors */
not_enough_data: {
  GST_WARNING("Unexpected end of data parsing ext content desc object");
  gst_tag_list_unref(opacity);
  return GST_FLOW_OK; /* not really fatal */
}
}