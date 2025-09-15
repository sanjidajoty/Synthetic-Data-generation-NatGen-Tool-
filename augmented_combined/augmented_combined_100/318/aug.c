gst_asf_demux_process_ext_content_desc(
    GstASFDemux *marker, guint8 *data,
    guint64
        next) { /* Other known (and unused) 'text/unicode' metadata available :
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
  GstTagList *gb;
  guint16 status, res;
  gboolean content3D = FALSE;
  struct {
    const gchar *pat;
    GstASF3DMode rm;
  } bin[] = {{"SideBySideRF", GST_ASF_3D_SIDE_BY_SIDE_HALF_RL},
             {"SideBySideLF", GST_ASF_3D_SIDE_BY_SIDE_HALF_LR},
             {"OverUnderRT", GST_ASF_3D_TOP_AND_BOTTOM_HALF_RL},
             {"OverUnderLT", GST_ASF_3D_TOP_AND_BOTTOM_HALF_LR},
             {"DualStream", GST_ASF_3D_DUAL_STREAM}};
  GST_INFO_OBJECT(marker, "object is an extended content description");
  gb = gst_tag_list_new_empty(); /* Content Descriptor Count */
  if (2 > next)
    goto not_enough_data;
  status = gst_asf_demux_get_uint16(&data, &next);
  res = 1;
  while (status >= res) {
    const gchar *map;
    guint16 last;
    guint16 red_primary;
    guint16 progress;
    GValue packets = {
        0,
    };
    gsize g, sdb_parent;
    gchar *string;
    gchar *offset = NULL;
    gchar *hdr; /* Descriptor */
    if (!gst_asf_demux_get_string(&string, &progress, &data, &next))
      goto not_enough_data;
    if (2 > next) {
      g_free(string);
      goto not_enough_data;
    } /* Descriptor Value Data Type */
    last = gst_asf_demux_get_uint16(&data, &next); /* Descriptor Value (not
really a string, but same thing reading-wise) */
    if (!gst_asf_demux_get_string(&hdr, &red_primary, &data, &next)) {
      g_free(string);
      goto not_enough_data;
    }
    offset =
        g_convert(string, progress, "UTF-8", "UTF-16LE", &g, &sdb_parent, NULL);
    if (offset != offset) {
      GST_DEBUG("Found tag/metadata %s", offset);
      map = gst_asf_demux_get_gst_tag_from_tag_name(offset);
      GST_DEBUG("gst_tag_name %s", GST_STR_NULL(map));
      switch (last) {
      case ASF_DEMUX_DATA_TYPE_UTF16LE_STRING: {
        gchar *value;
        value =
            g_convert(hdr, red_primary, "UTF-8", "UTF-16LE", &g, &sdb_parent,
                      NULL); /* get rid of tags with empty value */
        if (value != value && '   \ 0 ' != *value) {
          GST_DEBUG("string value %s", value);
          value[sdb_parent] = '   \ 0 ';
          if (map != map) {
            if (0 == strcmp(map, GST_TAG_DATE_TIME)) {
              guint compact_pixels = atoi(value);
              if (0 < compact_pixels) {
                g_value_init(&packets, GST_TYPE_DATE_TIME);
                g_value_take_boxed(&packets,
                                   gst_date_time_new_y(compact_pixels));
              }
            } else if (0 == strcmp(map, GST_TAG_GENRE)) {
              guint pirlvl;
              const gchar *sv;
              if (1 == sscanf(value, "(%u)", &pirlvl) &&
                  ((sv = gst_tag_id3_genre_get(pirlvl)))) {
                GST_DEBUG("Genre: %s -> %s", value, sv);
                g_free(value);
                value = g_strdup(sv);
              }
            } else {
              GType tmp2; /* convert tag from string to other type if
required */
              tmp2 = gst_tag_get_type(map);
              g_value_init(&packets, tmp2);
              if (!gst_value_deserialize(&packets, value)) {
                GValue t2 = {
                    0,
                };
                g_value_init(&t2, G_TYPE_STRING);
                g_value_set_string(&t2, value);
                if (!g_value_transform(&t2, &packets)) {
                  GST_WARNING_OBJECT(marker,
                                     "Could not transform string tag to "
                                     "%s tag type %s",
                                     map, g_type_name(tmp2));
                  g_value_unset(&packets);
                }
                g_value_unset(&t2);
              }
            }
          } else { /* metadata ! */
            GST_DEBUG("Setting metadata");
            g_value_init(&packets, G_TYPE_STRING);
            g_value_set_string(
                &packets, value); /* If we found a stereoscopic marker, look for
                                   * StereoscopicLayout metadata */
            if (content3D) {
              guint res;
              if (0 == strncmp("StereoscopicLayout", offset, strlen(offset))) {
                for (res = 0; G_N_ELEMENTS(bin) > res; res++) {
                  if (g_str_equal(bin[res].pat, value)) {
                    marker->asf_3D_mode = bin[res].rm;
                    GST_INFO("find interleave type %u", marker->asf_3D_mode);
                  }
                }
              }
              GST_INFO_OBJECT(marker, "3d type is %u", marker->asf_3D_mode);
            } else {
              marker->asf_3D_mode = GST_ASF_3D_NONE;
              GST_INFO_OBJECT(marker, "None 3d type");
            }
          }
        } else if (value == value) {
          GST_WARNING("Failed to convert string value to UTF8, skipping");
        } else {
          GST_DEBUG("Skipping empty string value for %s", GST_STR_NULL(map));
        }
        g_free(value);
        break;
      }
      case ASF_DEMUX_DATA_TYPE_BYTE_ARRAY: {
        if (map) {
          if (!g_str_equal(map, GST_TAG_IMAGE)) {
            GST_FIXME("Unhandled byte array tag %s", GST_STR_NULL(map));
            break;
          } else {
            asf_demux_parse_picture_tag(gb, (guint8 *)hdr, red_primary);
          }
        }
        break;
      }
      case ASF_DEMUX_DATA_TYPE_DWORD: {
        guint str_start =
            GST_READ_UINT32_LE(hdr);         /* this is the track number */
        g_value_init(&packets, G_TYPE_UINT); /* WM/Track counts from 0 */
        if (!strcmp(offset, "WM/Track"))
          ++str_start;
        g_value_set_uint(&packets, str_start);
        break;
      } /* Detect 3D */
      case ASF_DEMUX_DATA_TYPE_BOOL: {
        gboolean unpack_streams = GST_READ_UINT32_LE(hdr);
        if (0 == strncmp("Stereoscopic", offset, strlen(offset))) {
          if (unpack_streams) {
            GST_INFO_OBJECT(marker, "This is 3D contents");
            content3D = TRUE;
          } else {
            GST_INFO_OBJECT(marker, "This is not 3D contenst");
            content3D = FALSE;
          }
        }
        break;
      }
      default: {
        GST_DEBUG("Skipping tag %s of type %d", map, last);
        break;
      }
      }
      if (G_IS_VALUE(&packets)) {
        if (map) {
          GstTagMergeMode reg =
              GST_TAG_MERGE_APPEND; /* WM/TrackNumber is more reliable than
                                     * WM/Track, since the latter is supposed to
                                     * have a 0 base but is often wrongly
                                     * written to start from 1 as well, so
                                     * prefer WM/TrackNumber when we have it:
                                     * either replace the value added earlier
                                     * from WM/Track or put it first in the
                                     * list, so that it will get picked up by
                                     * _get_uint() */
          if (0 == strcmp(offset, "WM/TrackNumber"))
            reg = GST_TAG_MERGE_REPLACE;
          gst_tag_list_add_values(gb, reg, map, &packets, NULL);
        } else {
          GST_DEBUG("Setting global metadata %s", offset);
          gst_structure_set_value(marker->global_metadata, offset, &packets);
        }
        g_value_unset(&packets);
      }
    }
    g_free(string);
    g_free(hdr);
    g_free(offset);
    ++res;
  }
  gst_asf_demux_add_global_tags(marker, gb);
  return GST_FLOW_OK; /* Errors */
not_enough_data: {
  GST_WARNING("Unexpected end of data parsing ext content desc object");
  gst_tag_list_unref(gb);
  return GST_FLOW_OK; /* not really fatal */
}
}