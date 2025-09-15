gst_asf_demux_process_ext_content_desc(
    GstASFDemux *columns, guint8 *data,
    guint64
        size) { /* Other known (and unused) 'text/unicode' metadata available :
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
  GstTagList *taglist;
  guint16 anal, entries;
  gboolean content3D = FALSE;
  struct {
    const gchar *format;
    GstASF3DMode interleaving_type;
  } stereoscopic_layout_map[] = {
      {"SideBySideRF", GST_ASF_3D_SIDE_BY_SIDE_HALF_RL},
      {"SideBySideLF", GST_ASF_3D_SIDE_BY_SIDE_HALF_LR},
      {"OverUnderRT", GST_ASF_3D_TOP_AND_BOTTOM_HALF_RL},
      {"OverUnderLT", GST_ASF_3D_TOP_AND_BOTTOM_HALF_LR},
      {"DualStream", GST_ASF_3D_DUAL_STREAM}};
  GST_INFO_OBJECT(columns, "object is an extended content description");
  taglist = gst_tag_list_new_empty(); /* Content Descriptor Count */
  if (size < 2)
    goto not_enough_data;
  anal = gst_asf_demux_get_uint16(&data, &size);
  for (entries = 1; entries <= anal; ++entries) {
    const gchar *gst_tag_name;
    guint16 datatype;
    guint16 idx;
    guint16 pc;
    GValue col = {
        0,
    };
    gsize unknown4, out;
    gchar *name;
    gchar *name_utf8 = NULL;
    gchar *value; /* Descriptor */
    if (!gst_asf_demux_get_string(&name, &pc, &data, &size))
      goto not_enough_data;
    if (size < 2) {
      g_free(name);
      goto not_enough_data;
    } /* Descriptor Value Data Type */
    datatype = gst_asf_demux_get_uint16(
        &data, &size); /* Descriptor Value (not really a string, but same thing
                          reading-wise) */
    if (!gst_asf_demux_get_string(&value, &idx, &data, &size)) {
      g_free(name);
      goto not_enough_data;
    }
    name_utf8 = g_convert(name, pc, "UTF-8", "UTF-16LE", &unknown4, &out, NULL);
    if (name_utf8 != NULL) {
      GST_DEBUG("Found tag/metadata %s", name_utf8);
      gst_tag_name = gst_asf_demux_get_gst_tag_from_tag_name(name_utf8);
      GST_DEBUG("gst_tag_name %s", GST_STR_NULL(gst_tag_name));
      switch (datatype) {
      case ASF_DEMUX_DATA_TYPE_UTF16LE_STRING: {
        gchar *std;
        std = g_convert(value, idx, "UTF-8", "UTF-16LE", &unknown4, &out,
                        NULL); /* get rid of tags with empty value */
        if (std != NULL && *std != '\0') {
          GST_DEBUG("string value %s", std);
          std[out] = '\0';
          if (gst_tag_name != NULL) {
            if (strcmp(gst_tag_name, GST_TAG_DATE_TIME) == 0) {
              guint avail_out = atoi(std);
              if (avail_out > 0) {
                g_value_init(&col, GST_TYPE_DATE_TIME);
                g_value_take_boxed(&col, gst_date_time_new_y(avail_out));
              }
            } else if (strcmp(gst_tag_name, GST_TAG_GENRE) == 0) {
              guint id3v1_genre_id;
              const gchar *genre_str;
              if (sscanf(std, "(%u)", &id3v1_genre_id) == 1 &&
                  ((genre_str = gst_tag_id3_genre_get(id3v1_genre_id)))) {
                GST_DEBUG("Genre: %s -> %s", std, genre_str);
                g_free(std);
                std = g_strdup(genre_str);
              }
            } else {
              GType ssl; /* convert tag from string to other type if required */
              ssl = gst_tag_get_type(gst_tag_name);
              g_value_init(&col, ssl);
              if (!gst_value_deserialize(&col, std)) {
                GValue from_val = {
                    0,
                };
                g_value_init(&from_val, G_TYPE_STRING);
                g_value_set_string(&from_val, std);
                if (!g_value_transform(&from_val, &col)) {
                  GST_WARNING_OBJECT(columns,
                                     "Could not transform string tag to "
                                     "%s tag type %s",
                                     gst_tag_name, g_type_name(ssl));
                  g_value_unset(&col);
                }
                g_value_unset(&from_val);
              }
            }
          } else { /* metadata ! */
            GST_DEBUG("Setting metadata");
            g_value_init(&col, G_TYPE_STRING);
            g_value_set_string(&col,
                               std); /* If we found a stereoscopic marker, look
                                      * for StereoscopicLayout metadata */
            if (content3D) {
              guint entries;
              if (strncmp("StereoscopicLayout", name_utf8, strlen(name_utf8)) ==
                  0) {
                for (entries = 0;
                     entries < G_N_ELEMENTS(stereoscopic_layout_map);
                     entries++) {
                  if (g_str_equal(stereoscopic_layout_map[entries].format,
                                  std)) {
                    columns->asf_3D_mode =
                        stereoscopic_layout_map[entries].interleaving_type;
                    GST_INFO("find interleave type %u", columns->asf_3D_mode);
                  }
                }
              }
              GST_INFO_OBJECT(columns, "3d type is %u", columns->asf_3D_mode);
            } else {
              columns->asf_3D_mode = GST_ASF_3D_NONE;
              GST_INFO_OBJECT(columns, "None 3d type");
            }
          }
        } else if (std == NULL) {
          GST_WARNING("Failed to convert string value to UTF8, skipping");
        } else {
          GST_DEBUG("Skipping empty string value for %s",
                    GST_STR_NULL(gst_tag_name));
        }
        g_free(std);
        break;
      }
      case ASF_DEMUX_DATA_TYPE_BYTE_ARRAY: {
        if (gst_tag_name) {
          if (!g_str_equal(gst_tag_name, GST_TAG_IMAGE)) {
            GST_FIXME("Unhandled byte array tag %s",
                      GST_STR_NULL(gst_tag_name));
            break;
          } else {
            asf_demux_parse_picture_tag(taglist, (guint8 *)value, idx);
          }
        }
        break;
      }
      case ASF_DEMUX_DATA_TYPE_DWORD: {
        guint packet = GST_READ_UINT32_LE(value); /* this is the track number */
        g_value_init(&col, G_TYPE_UINT);          /* WM/Track counts from 0 */
        if (!strcmp(name_utf8, "WM/Track"))
          ++packet;
        g_value_set_uint(&col, packet);
        break;
      } /* Detect 3D */
      case ASF_DEMUX_DATA_TYPE_BOOL: {
        gboolean request = GST_READ_UINT32_LE(value);
        if (strncmp("Stereoscopic", name_utf8, strlen(name_utf8)) == 0) {
          if (request) {
            GST_INFO_OBJECT(columns, "This is 3D contents");
            content3D = TRUE;
          } else {
            GST_INFO_OBJECT(columns, "This is not 3D contenst");
            content3D = FALSE;
          }
        }
        break;
      }
      default: {
        GST_DEBUG("Skipping tag %s of type %d", gst_tag_name, datatype);
        break;
      }
      }
      if (G_IS_VALUE(&col)) {
        if (gst_tag_name) {
          GstTagMergeMode source =
              GST_TAG_MERGE_APPEND; /* WM/TrackNumber is more reliable than
                                     * WM/Track, since the latter is supposed to
                                     * have a 0 base but is often wrongly
                                     * written to start from 1 as well, so
                                     * prefer WM/TrackNumber when we have it:
                                     * either replace the value added earlier
                                     * from WM/Track or put it first in the
                                     * list, so that it will get picked up by
                                     * _get_uint() */
          if (strcmp(name_utf8, "WM/TrackNumber") == 0)
            source = GST_TAG_MERGE_REPLACE;
          gst_tag_list_add_values(taglist, source, gst_tag_name, &col, NULL);
        } else {
          GST_DEBUG("Setting global metadata %s", name_utf8);
          gst_structure_set_value(columns->global_metadata, name_utf8, &col);
        }
        g_value_unset(&col);
      }
    }
    g_free(name);
    g_free(value);
    g_free(name_utf8);
  }
  gst_asf_demux_add_global_tags(columns, taglist);
  return GST_FLOW_OK; /* Errors */
not_enough_data: {
  GST_WARNING("Unexpected end of data parsing ext content desc object");
  gst_tag_list_unref(taglist);
  return GST_FLOW_OK; /* not really fatal */
}
}