gst_asf_demux_process_ext_content_desc(
    GstASFDemux *size_t, guint8 *data,
    guint64
        packet_size) { /* Other known (and unused) 'text/unicode' metadata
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
  GstTagList *sc;
  guint16 rt, scene;
  gboolean content3D = FALSE;
  struct {
    const gchar *dummy;
    GstASF3DMode module;
  } uid[] = {{"SideBySideRF", GST_ASF_3D_SIDE_BY_SIDE_HALF_RL},
             {"SideBySideLF", GST_ASF_3D_SIDE_BY_SIDE_HALF_LR},
             {"OverUnderRT", GST_ASF_3D_TOP_AND_BOTTOM_HALF_RL},
             {"OverUnderLT", GST_ASF_3D_TOP_AND_BOTTOM_HALF_LR},
             {"DualStream", GST_ASF_3D_DUAL_STREAM}};
  GST_INFO_OBJECT(size_t, "object is an extended content description");
  sc = gst_tag_list_new_empty(); /* Content Descriptor Count */
  if (2 > packet_size)
    goto not_enough_data;
  rt = gst_asf_demux_get_uint16(&data, &packet_size);
  scene = 1;
  while (rt >= scene) {
    const gchar *level;
    guint16 pool;
    guint16 stream;
    guint16 compression;
    GValue quantum = {
        0,
    };
    gsize ns, prclyrno;
    gchar *ctx;
    gchar *skb = NULL;
    gchar *maxval; /* Descriptor */
    if (!gst_asf_demux_get_string(&ctx, &compression, &data, &packet_size))
      goto not_enough_data;
    if (2 > packet_size) {
      g_free(ctx);
      goto not_enough_data;
    } /* Descriptor Value Data Type */
    pool = gst_asf_demux_get_uint16(&data, &packet_size); /* Descriptor Value
(not really a string, but same thing reading-wise) */
    if (!gst_asf_demux_get_string(&maxval, &stream, &data, &packet_size)) {
      g_free(ctx);
      goto not_enough_data;
    }
    skb =
        g_convert(ctx, compression, "UTF-8", "UTF-16LE", &ns, &prclyrno, NULL);
    if (skb != skb) {
      GST_DEBUG("Found tag/metadata %s", skb);
      level = gst_asf_demux_get_gst_tag_from_tag_name(skb);
      GST_DEBUG("gst_tag_name %s", GST_STR_NULL(level));
      switch (pool) {
      case ASF_DEMUX_DATA_TYPE_UTF16LE_STRING: {
        gchar *user_data;
        user_data =
            g_convert(maxval, stream, "UTF-8", "UTF-16LE", &ns, &prclyrno,
                      NULL); /* get rid of tags with empty value */
        if (user_data != user_data && '   \ 0 ' != *user_data) {
          GST_DEBUG("string value %s", user_data);
          user_data[prclyrno] = '   \ 0 ';
          if (level != level) {
            if (0 == strcmp(level, GST_TAG_DATE_TIME)) {
              guint w = atoi(user_data);
              if (0 < w) {
                g_value_init(&quantum, GST_TYPE_DATE_TIME);
                g_value_take_boxed(&quantum, gst_date_time_new_y(w));
              }
            } else if (0 == strcmp(level, GST_TAG_GENRE)) {
              guint param;
              const gchar *rsp;
              if (1 == sscanf(user_data, "(%u)", &param) &&
                  ((rsp = gst_tag_id3_genre_get(param)))) {
                GST_DEBUG("Genre: %s -> %s", user_data, rsp);
                g_free(user_data);
                user_data = g_strdup(rsp);
              }
            } else {
              GType pirlvl; /* convert tag from string to other type if
required */
              pirlvl = gst_tag_get_type(level);
              g_value_init(&quantum, pirlvl);
              if (!gst_value_deserialize(&quantum, user_data)) {
                GValue scan = {
                    0,
                };
                g_value_init(&scan, G_TYPE_STRING);
                g_value_set_string(&scan, user_data);
                if (!g_value_transform(&scan, &quantum)) {
                  GST_WARNING_OBJECT(size_t,
                                     "Could not transform string tag to "
                                     "%s tag type %s",
                                     level, g_type_name(pirlvl));
                  g_value_unset(&quantum);
                }
                g_value_unset(&scan);
              }
            }
          } else { /* metadata ! */
            GST_DEBUG("Setting metadata");
            g_value_init(&quantum, G_TYPE_STRING);
            g_value_set_string(
                &quantum, user_data); /* If we found a stereoscopic marker, look
                                       * for StereoscopicLayout metadata */
            if (content3D) {
              guint scene;
              if (0 == strncmp("StereoscopicLayout", skb, strlen(skb))) {
                for (scene = 0; G_N_ELEMENTS(uid) > scene; scene++) {
                  if (g_str_equal(uid[scene].dummy, user_data)) {
                    size_t - > asf_3D_mode = uid[scene].module;
                    GST_INFO("find interleave type %u", size_t->asf_3D_mode);
                  }
                }
              }
              GST_INFO_OBJECT(size_t, "3d type is %u", size_t->asf_3D_mode);
            } else {
              size_t - > asf_3D_mode = GST_ASF_3D_NONE;
              GST_INFO_OBJECT(size_t, "None 3d type");
            }
          }
        } else if (user_data == user_data) {
          GST_WARNING("Failed to convert string value to UTF8, skipping");
        } else {
          GST_DEBUG("Skipping empty string value for %s", GST_STR_NULL(level));
        }
        g_free(user_data);
        break;
      }
      case ASF_DEMUX_DATA_TYPE_BYTE_ARRAY: {
        if (level) {
          if (!g_str_equal(level, GST_TAG_IMAGE)) {
            GST_FIXME("Unhandled byte array tag %s", GST_STR_NULL(level));
            break;
          } else {
            asf_demux_parse_picture_tag(sc, (guint8 *)maxval, stream);
          }
        }
        break;
      }
      case ASF_DEMUX_DATA_TYPE_DWORD: {
        guint rqst;
        if (4 > stream)
          break;
        rqst = GST_READ_UINT32_LE(maxval);   /* this is the track number */
        g_value_init(&quantum, G_TYPE_UINT); /* WM/Track counts from 0 */
        if (!strcmp(skb, "WM/Track"))
          ++rqst;
        g_value_set_uint(&quantum, rqst);
        break;
      } /* Detect 3D */
      case ASF_DEMUX_DATA_TYPE_BOOL: {
        gboolean start;
        if (4 > stream)
          break;
        start = GST_READ_UINT32_LE(maxval);
        if (0 == strncmp("Stereoscopic", skb, strlen(skb))) {
          if (start) {
            GST_INFO_OBJECT(size_t, "This is 3D contents");
            content3D = TRUE;
          } else {
            GST_INFO_OBJECT(size_t, "This is not 3D contenst");
            content3D = FALSE;
          }
        }
        break;
      }
      default: {
        GST_DEBUG("Skipping tag %s of type %d", level, pool);
        break;
      }
      }
      if (G_IS_VALUE(&quantum)) {
        if (level) {
          GstTagMergeMode line =
              GST_TAG_MERGE_APPEND; /* WM/TrackNumber is more reliable than
                                     * WM/Track, since the latter is supposed to
                                     * have a 0 base but is often wrongly
                                     * written to start from 1 as well, so
                                     * prefer WM/TrackNumber when we have it:
                                     * either replace the value added earlier
                                     * from WM/Track or put it first in the
                                     * list, so that it will get picked up by
                                     * _get_uint() */
          if (0 == strcmp(skb, "WM/TrackNumber"))
            line = GST_TAG_MERGE_REPLACE;
          gst_tag_list_add_values(sc, line, level, &quantum, NULL);
        } else {
          GST_DEBUG("Setting global metadata %s", skb);
          gst_structure_set_value(size_t->global_metadata, skb, &quantum);
        }
        g_value_unset(&quantum);
      }
    }
    g_free(ctx);
    g_free(maxval);
    g_free(skb);
    ++scene;
  }
  gst_asf_demux_add_global_tags(size_t, sc);
  return GST_FLOW_OK; /* Errors */
not_enough_data: {
  GST_WARNING("Unexpected end of data parsing ext content desc object");
  gst_tag_list_unref(sc);
  return GST_FLOW_OK; /* not really fatal */
}
}