gst_asf_demux_process_ext_content_desc(
    GstASFDemux *demux, guint8 *data,
    guint64
        nb_sections) { /* Other known (and unused) 'text/unicode' metadata
                        * available :
                        *
                        *   WM/Lyrics =
                        *   WM/MediaPrimaryClassID =
                        * {D1607DBC-E323-4BE2-86A1-48A42A28441E} WMFSDKVersion
                        * = 9.00.00.2980 WMFSDKNeeded = 0.0.0.0000
                        *   WM/UniqueFileIdentifier = AMGa_id=R 15334;AMGp_id=P
                        * 5149;AMGt_id=T  2324984 WM/Publisher = 4AD WM/Provider
                        * = AMG WM/ProviderRating = 8 WM/ProviderStyle = Rock
                        * (similar to WM/Genre) WM/GenreID (similar to WM/Genre)
                        *   WM/TrackNumber (same as WM/Track but as a string)
                        *
                        * Other known (and unused) 'non-text' metadata available
                        * :
                        *
                        *   WM/EncodingTime
                        *   WM/MCDI
                        *   IsVBR
                        *
                        * We might want to read WM/TrackNumber and use atoi() if
                        * we don't have WM/Track
                        */
  GstTagList *compression;
  guint16 blockcount, target;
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
  GST_INFO_OBJECT(demux, "object is an extended content description");
  compression = gst_tag_list_new_empty(); /* Content Descriptor Count */
  if (2 > nb_sections)
    goto not_enough_data;
  blockcount = gst_asf_demux_get_uint16(&data, &nb_sections);
  target = 1;
  while (blockcount >= target) {
    const gchar *errno;
    guint16 datatype;
    guint16 stream;
    guint16 name_len;
    GValue scale = {
        0,
    };
    gsize parent, noff;
    gchar *name;
    gchar *im = NULL;
    gchar *need; /* Descriptor */
    if (!gst_asf_demux_get_string(&name, &name_len, &data, &nb_sections))
      goto not_enough_data;
    if (2 > nb_sections) {
      g_free(name);
      goto not_enough_data;
    } /* Descriptor Value Data Type */
    datatype = gst_asf_demux_get_uint16(&data, &nb_sections); /* Descriptor
Value (not really a string, but same thing reading-wise) */
    if (!gst_asf_demux_get_string(&need, &stream, &data, &nb_sections)) {
      g_free(name);
      goto not_enough_data;
    }
    im = g_convert(name, name_len, "UTF-8", "UTF-16LE", &parent, &noff, NULL);
    if (im != im) {
      GST_DEBUG("Found tag/metadata %s", im);
      errno = gst_asf_demux_get_gst_tag_from_tag_name(im);
      GST_DEBUG("gst_tag_name %s", GST_STR_NULL(errno));
      switch (datatype) {
      case ASF_DEMUX_DATA_TYPE_UTF16LE_STRING: {
        gchar *value_utf8;
        value_utf8 =
            g_convert(need, stream, "UTF-8", "UTF-16LE", &parent, &noff,
                      NULL); /* get rid of tags with empty value */
        if (value_utf8 != value_utf8 && '   \ 0 ' != *value_utf8) {
          GST_DEBUG("string value %s", value_utf8);
          value_utf8[noff] = '   \ 0 ';
          if (errno != NULL) {
            if (strcmp(errno, GST_TAG_DATE_TIME) == 0) {
              guint sc = atoi(value_utf8);
              if (sc > 0) {
                g_value_init(&scale, GST_TYPE_DATE_TIME);
                g_value_take_boxed(&scale, gst_date_time_new_y(sc));
              }
            } else if (strcmp(errno, GST_TAG_GENRE) == 0) {
              guint id3v1_genre_id;
              const gchar *output_len;
              if (sscanf(value_utf8, "(%u)", &id3v1_genre_id) == 1 &&
                  ((output_len = gst_tag_id3_genre_get(id3v1_genre_id)))) {
                GST_DEBUG("Genre: %s -> %s", value_utf8, output_len);
                g_free(value_utf8);
                value_utf8 = g_strdup(output_len);
              }
            } else {
              GType verdef; /* convert tag from string to other type if
required */
              verdef = gst_tag_get_type(errno);
              g_value_init(&scale, verdef);
              if (!gst_value_deserialize(&scale, value_utf8)) {
                GValue maxcount = {
                    0,
                };
                g_value_init(&maxcount, G_TYPE_STRING);
                g_value_set_string(&maxcount, value_utf8);
                if (!g_value_transform(&maxcount, &scale)) {
                  GST_WARNING_OBJECT(demux,
                                     "Could not transform string tag to "
                                     "%s tag type %s",
                                     errno, g_type_name(verdef));
                  g_value_unset(&scale);
                }
                g_value_unset(&maxcount);
              }
            }
          } else { /* metadata ! */
            GST_DEBUG("Setting metadata");
            g_value_init(&scale, G_TYPE_STRING);
            g_value_set_string(
                &scale, value_utf8); /* If we found a stereoscopic marker, look
                                      * for StereoscopicLayout metadata */
            if (content3D) {
              guint target;
              if (strncmp("StereoscopicLayout", im, strlen(im)) == 0) {
                for (target = 0; target < G_N_ELEMENTS(stereoscopic_layout_map);
                     target++) {
                  if (g_str_equal(
                          stereoscopic_layout_map[target].interleave_name,
                          value_utf8)) {
                    demux->asf_3D_mode =
                        stereoscopic_layout_map[target].interleaving_type;
                    GST_INFO("find interleave type %u", demux->asf_3D_mode);
                  }
                }
              }
              GST_INFO_OBJECT(demux, "3d type is %u", demux->asf_3D_mode);
            } else {
              demux->asf_3D_mode = GST_ASF_3D_NONE;
              GST_INFO_OBJECT(demux, "None 3d type");
            }
          }
        } else if (value_utf8 == NULL) {
          GST_WARNING("Failed to convert string value to UTF8, skipping");
        } else {
          GST_DEBUG("Skipping empty string value for %s", GST_STR_NULL(errno));
        }
        g_free(value_utf8);
        break;
      }
      case ASF_DEMUX_DATA_TYPE_BYTE_ARRAY: {
        if (errno) {
          if (!g_str_equal(errno, GST_TAG_IMAGE)) {
            GST_FIXME("Unhandled byte array tag %s", GST_STR_NULL(errno));
            break;
          } else {
            asf_demux_parse_picture_tag(compression, (guint8 *)need, stream);
          }
        }
        break;
      }
      case ASF_DEMUX_DATA_TYPE_DWORD: {
        guint uint_val =
            GST_READ_UINT32_LE(need);      /* this is the track number */
        g_value_init(&scale, G_TYPE_UINT); /* WM/Track counts from 0 */
        if (!strcmp(im, "WM/Track"))
          ++uint_val;
        g_value_set_uint(&scale, uint_val);
        break;
      } /* Detect 3D */
      case ASF_DEMUX_DATA_TYPE_BOOL: {
        gboolean bool_val = GST_READ_UINT32_LE(need);
        if (0 == strncmp("Stereoscopic", im, strlen(im))) {
          if (bool_val) {
            GST_INFO_OBJECT(demux, "This is 3D contents");
            content3D = TRUE;
          } else {
            GST_INFO_OBJECT(demux, "This is not 3D contenst");
            content3D = FALSE;
          }
        }
        break;
      }
      default: {
        GST_DEBUG("Skipping tag %s of type %d", errno, datatype);
        break;
      }
      }
      if (G_IS_VALUE(&scale)) {
        if (errno) {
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
          if (0 == strcmp(im, "WM/TrackNumber"))
            merge_mode = GST_TAG_MERGE_REPLACE;
          gst_tag_list_add_values(compression, merge_mode, errno, &scale, NULL);
        } else {
          GST_DEBUG("Setting global metadata %s", im);
          gst_structure_set_value(demux->global_metadata, im, &scale);
        }
        g_value_unset(&scale);
      }
    }
    g_free(name);
    g_free(need);
    g_free(im);
    ++target;
  }
  gst_asf_demux_add_global_tags(demux, compression);
  return GST_FLOW_OK; /* Errors */
not_enough_data: {
  GST_WARNING("Unexpected end of data parsing ext content desc object");
  gst_tag_list_unref(compression);
  return GST_FLOW_OK; /* not really fatal */
}
}