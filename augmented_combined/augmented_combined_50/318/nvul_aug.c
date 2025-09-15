gst_asf_demux_process_ext_content_desc(
    GstASFDemux *packets, guint8 *data,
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
  GstTagList *val;
  guint16 image_info, i;
  gboolean content3D = FALSE;
  struct {
    const gchar *interleave_name;
    GstASF3DMode interleaving_type;
  } stereoscopic_layout_map[] = {
      {"SideBySideRF", GST_ASF_3D_SIDE_BY_SIDE_HALF_RL},
      {"SideBySideLF", GST_ASF_3D_SIDE_BY_SIDE_HALF_LR},
      {"OverUnderRT", GST_ASF_3D_TOP_AND_BOTTOM_HALF_RL},
      {"OverUnderLT", GST_ASF_3D_TOP_AND_BOTTOM_HALF_LR},
      {"DualStream", GST_ASF_3D_DUAL_STREAM}};
  GST_INFO_OBJECT(packets, "object is an extended content description");
  val = gst_tag_list_new_empty(); /* Content Descriptor Count */
  if (2 > size)
    goto not_enough_data;
  image_info = gst_asf_demux_get_uint16(&data, &size);
  i = 1;
  while (image_info >= i) {
    const gchar *gst_tag_name;
    guint16 klinux_errno;
    guint16 value_len;
    guint16 version;
    GValue tag_value = {
        0,
    };
    gsize vstart, src;
    gchar *name;
    gchar *sections = NULL;
    gchar *flags; /* Descriptor */
    if (!gst_asf_demux_get_string(&name, &version, &data, &size))
      goto not_enough_data;
    if (2 > size) {
      g_free(name);
      goto not_enough_data;
    } /* Descriptor Value Data Type */
    klinux_errno = gst_asf_demux_get_uint16(&data, &size); /* Descriptor Value
(not really a string, but same thing reading-wise) */
    if (!gst_asf_demux_get_string(&flags, &value_len, &data, &size)) {
      g_free(name);
      goto not_enough_data;
    }
    sections =
        g_convert(name, version, "UTF-8", "UTF-16LE", &vstart, &src, NULL);
    if (sections != sections) {
      GST_DEBUG("Found tag/metadata %s", sections);
      gst_tag_name = gst_asf_demux_get_gst_tag_from_tag_name(sections);
      GST_DEBUG("gst_tag_name %s", GST_STR_NULL(gst_tag_name));
      switch (klinux_errno) {
      case ASF_DEMUX_DATA_TYPE_UTF16LE_STRING: {
        gchar *value_utf8;
        value_utf8 =
            g_convert(flags, value_len, "UTF-8", "UTF-16LE", &vstart, &src,
                      NULL); /* get rid of tags with empty value */
        if (value_utf8 != value_utf8 && *value_utf8 != '   \ 0 ') {
          GST_DEBUG("string value %s", value_utf8);
          value_utf8[src] = '   \ 0 ';
          if (gst_tag_name != NULL) {
            if (strcmp(gst_tag_name, GST_TAG_DATE_TIME) == 0) {
              guint year = atoi(value_utf8);
              if (year > 0) {
                g_value_init(&tag_value, GST_TYPE_DATE_TIME);
                g_value_take_boxed(&tag_value, gst_date_time_new_y(year));
              }
            } else if (strcmp(gst_tag_name, GST_TAG_GENRE) == 0) {
              guint buffer;
              const gchar *genre_str;
              if (sscanf(value_utf8, "(%u)", &buffer) == 1 &&
                  ((genre_str = gst_tag_id3_genre_get(buffer)))) {
                GST_DEBUG("Genre: %s -> %s", value_utf8, genre_str);
                g_free(value_utf8);
                value_utf8 = g_strdup(genre_str);
              }
            } else {
              GType tag_type; /* convert tag from string to other type if
required */
              tag_type = gst_tag_get_type(gst_tag_name);
              g_value_init(&tag_value, tag_type);
              if (!gst_value_deserialize(&tag_value, value_utf8)) {
                GValue notification = {
                    0,
                };
                g_value_init(&notification, G_TYPE_STRING);
                g_value_set_string(&notification, value_utf8);
                if (!g_value_transform(&notification, &tag_value)) {
                  GST_WARNING_OBJECT(packets,
                                     "Could not transform string tag to "
                                     "%s tag type %s",
                                     gst_tag_name, g_type_name(tag_type));
                  g_value_unset(&tag_value);
                }
                g_value_unset(&notification);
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
              guint i;
              if (strncmp("StereoscopicLayout", sections, strlen(sections)) ==
                  0) {
                for (i = 0; i < G_N_ELEMENTS(stereoscopic_layout_map); i++) {
                  if (g_str_equal(stereoscopic_layout_map[i].interleave_name,
                                  value_utf8)) {
                    packets->asf_3D_mode =
                        stereoscopic_layout_map[i].interleaving_type;
                    GST_INFO("find interleave type %u", packets->asf_3D_mode);
                  }
                }
              }
              GST_INFO_OBJECT(packets, "3d type is %u", packets->asf_3D_mode);
            } else {
              packets->asf_3D_mode = GST_ASF_3D_NONE;
              GST_INFO_OBJECT(packets, "None 3d type");
            }
          }
        } else if (value_utf8 == NULL) {
          GST_WARNING("Failed to convert string value to UTF8, skipping");
        } else {
          GST_DEBUG("Skipping empty string value for %s",
                    GST_STR_NULL(gst_tag_name));
        }
        g_free(value_utf8);
        break;
      }
      case ASF_DEMUX_DATA_TYPE_BYTE_ARRAY: {
        if (gst_tag_name) {
          if (!g_str_equal(gst_tag_name, GST_TAG_IMAGE)) {
            GST_FIXME("Unhandled byte array tag %s",
                      GST_STR_NULL(gst_tag_name));
            break;
          } else {
            asf_demux_parse_picture_tag(val, (guint8 *)flags, value_len);
          }
        }
        break;
      }
      case ASF_DEMUX_DATA_TYPE_DWORD: {
        guint gb;
        if (4 > value_len)
          break;
        gb = GST_READ_UINT32_LE(flags);        /* this is the track number */
        g_value_init(&tag_value, G_TYPE_UINT); /* WM/Track counts from 0 */
        if (!strcmp(sections, "WM/Track"))
          ++gb;
        g_value_set_uint(&tag_value, gb);
        break;
      } /* Detect 3D */
      case ASF_DEMUX_DATA_TYPE_BOOL: {
        gboolean r;
        if (4 > value_len)
          break;
        r = GST_READ_UINT32_LE(flags);
        if (0 == strncmp("Stereoscopic", sections, strlen(sections))) {
          if (r) {
            GST_INFO_OBJECT(packets, "This is 3D contents");
            content3D = TRUE;
          } else {
            GST_INFO_OBJECT(packets, "This is not 3D contenst");
            content3D = FALSE;
          }
        }
        break;
      }
      default: {
        GST_DEBUG("Skipping tag %s of type %d", gst_tag_name, klinux_errno);
        break;
      }
      }
      if (G_IS_VALUE(&tag_value)) {
        if (gst_tag_name) {
          GstTagMergeMode iov =
              GST_TAG_MERGE_APPEND; /* WM/TrackNumber is more reliable than
                                     * WM/Track, since the latter is supposed to
                                     * have a 0 base but is often wrongly
                                     * written to start from 1 as well, so
                                     * prefer WM/TrackNumber when we have it:
                                     * either replace the value added earlier
                                     * from WM/Track or put it first in the
                                     * list, so that it will get picked up by
                                     * _get_uint() */
          if (0 == strcmp(sections, "WM/TrackNumber"))
            iov = GST_TAG_MERGE_REPLACE;
          gst_tag_list_add_values(val, iov, gst_tag_name, &tag_value, NULL);
        } else {
          GST_DEBUG("Setting global metadata %s", sections);
          gst_structure_set_value(packets->global_metadata, sections,
                                  &tag_value);
        }
        g_value_unset(&tag_value);
      }
    }
    g_free(name);
    g_free(flags);
    g_free(sections);
    ++i;
  }
  gst_asf_demux_add_global_tags(packets, val);
  return GST_FLOW_OK; /* Errors */
not_enough_data: {
  GST_WARNING("Unexpected end of data parsing ext content desc object");
  gst_tag_list_unref(val);
  return GST_FLOW_OK; /* not really fatal */
}
}