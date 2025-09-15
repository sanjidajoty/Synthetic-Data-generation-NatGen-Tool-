gst_asf_demux_process_ext_content_desc(
    GstASFDemux *err, guint8 *data,
    guint64
        dev) { /* Other known (and unused) 'text/unicode' metadata available :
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
  GstTagList *zip;
  guint16 link_shdr, psd_info;
  gboolean content3D = FALSE;
  struct {
    const gchar *value;
    GstASF3DMode argv;
  } channels[] = {{"SideBySideRF", GST_ASF_3D_SIDE_BY_SIDE_HALF_RL},
                  {"SideBySideLF", GST_ASF_3D_SIDE_BY_SIDE_HALF_LR},
                  {"OverUnderRT", GST_ASF_3D_TOP_AND_BOTTOM_HALF_RL},
                  {"OverUnderLT", GST_ASF_3D_TOP_AND_BOTTOM_HALF_LR},
                  {"DualStream", GST_ASF_3D_DUAL_STREAM}};
  GST_INFO_OBJECT(err, "object is an extended content description");
  zip = gst_tag_list_new_empty(); /* Content Descriptor Count */
  if (dev < 2)
    goto not_enough_data;
  link_shdr = gst_asf_demux_get_uint16(&data, &dev);
  for (psd_info = 1; psd_info <= link_shdr; ++psd_info) {
    const gchar *max;
    guint16 ii;
    guint16 method;
    guint16 threshold_image;
    GValue iov = {
        0,
    };
    gsize blue_primary, ops;
    gchar *f;
    gchar *mask = NULL;
    gchar *alpha; /* Descriptor */
    if (!gst_asf_demux_get_string(&f, &threshold_image, &data, &dev))
      goto not_enough_data;
    if (dev < 2) {
      g_free(f);
      goto not_enough_data;
    } /* Descriptor Value Data Type */
    ii = gst_asf_demux_get_uint16(
        &data, &dev); /* Descriptor Value (not really a string, but same thing
                         reading-wise) */
    if (!gst_asf_demux_get_string(&alpha, &method, &data, &dev)) {
      g_free(f);
      goto not_enough_data;
    }
    mask = g_convert(f, threshold_image, "UTF-8", "UTF-16LE", &blue_primary,
                     &ops, NULL);
    if (mask != NULL) {
      GST_DEBUG("Found tag/metadata %s", mask);
      max = gst_asf_demux_get_gst_tag_from_tag_name(mask);
      GST_DEBUG("gst_tag_name %s", GST_STR_NULL(max));
      switch (ii) {
      case ASF_DEMUX_DATA_TYPE_UTF16LE_STRING: {
        gchar *sign;
        sign = g_convert(alpha, method, "UTF-8", "UTF-16LE", &blue_primary,
                         &ops, NULL); /* get rid of tags with empty value */
        if (sign != NULL && *sign != '\0') {
          GST_DEBUG("string value %s", sign);
          sign[ops] = '\0';
          if (max != NULL) {
            if (strcmp(max, GST_TAG_DATE_TIME) == 0) {
              guint needle = atoi(sign);
              if (needle > 0) {
                g_value_init(&iov, GST_TYPE_DATE_TIME);
                g_value_take_boxed(&iov, gst_date_time_new_y(needle));
              }
            } else if (strcmp(max, GST_TAG_GENRE) == 0) {
              guint target;
              const gchar *sg;
              if (sscanf(sign, "(%u)", &target) == 1 &&
                  ((sg = gst_tag_id3_genre_get(target)))) {
                GST_DEBUG("Genre: %s -> %s", sign, sg);
                g_free(sign);
                sign = g_strdup(sg);
              }
            } else {
              GType
                  iter; /* convert tag from string to other type if required */
              iter = gst_tag_get_type(max);
              g_value_init(&iov, iter);
              if (!gst_value_deserialize(&iov, sign)) {
                GValue run = {
                    0,
                };
                g_value_init(&run, G_TYPE_STRING);
                g_value_set_string(&run, sign);
                if (!g_value_transform(&run, &iov)) {
                  GST_WARNING_OBJECT(err,
                                     "Could not transform string tag to "
                                     "%s tag type %s",
                                     max, g_type_name(iter));
                  g_value_unset(&iov);
                }
                g_value_unset(&run);
              }
            }
          } else { /* metadata ! */
            GST_DEBUG("Setting metadata");
            g_value_init(&iov, G_TYPE_STRING);
            g_value_set_string(&iov,
                               sign); /* If we found a stereoscopic marker, look
                                       * for StereoscopicLayout metadata */
            if (content3D) {
              guint psd_info;
              if (strncmp("StereoscopicLayout", mask, strlen(mask)) == 0) {
                for (psd_info = 0; psd_info < G_N_ELEMENTS(channels);
                     psd_info++) {
                  if (g_str_equal(channels[psd_info].value, sign)) {
                    err->asf_3D_mode = channels[psd_info].argv;
                    GST_INFO("find interleave type %u", err->asf_3D_mode);
                  }
                }
              }
              GST_INFO_OBJECT(err, "3d type is %u", err->asf_3D_mode);
            } else {
              err->asf_3D_mode = GST_ASF_3D_NONE;
              GST_INFO_OBJECT(err, "None 3d type");
            }
          }
        } else if (sign == NULL) {
          GST_WARNING("Failed to convert string value to UTF8, skipping");
        } else {
          GST_DEBUG("Skipping empty string value for %s", GST_STR_NULL(max));
        }
        g_free(sign);
        break;
      }
      case ASF_DEMUX_DATA_TYPE_BYTE_ARRAY: {
        if (max) {
          if (!g_str_equal(max, GST_TAG_IMAGE)) {
            GST_FIXME("Unhandled byte array tag %s", GST_STR_NULL(max));
            break;
          } else {
            asf_demux_parse_picture_tag(zip, (guint8 *)alpha, method);
          }
        }
        break;
      }
      case ASF_DEMUX_DATA_TYPE_DWORD: {
        guint offsets =
            GST_READ_UINT32_LE(alpha);   /* this is the track number */
        g_value_init(&iov, G_TYPE_UINT); /* WM/Track counts from 0 */
        if (!strcmp(mask, "WM/Track"))
          ++offsets;
        g_value_set_uint(&iov, offsets);
        break;
      } /* Detect 3D */
      case ASF_DEMUX_DATA_TYPE_BOOL: {
        gboolean format = GST_READ_UINT32_LE(alpha);
        if (strncmp("Stereoscopic", mask, strlen(mask)) == 0) {
          if (format) {
            GST_INFO_OBJECT(err, "This is 3D contents");
            content3D = TRUE;
          } else {
            GST_INFO_OBJECT(err, "This is not 3D contenst");
            content3D = FALSE;
          }
        }
        break;
      }
      default: {
        GST_DEBUG("Skipping tag %s of type %d", max, ii);
        break;
      }
      }
      if (G_IS_VALUE(&iov)) {
        if (max) {
          GstTagMergeMode pixel_value =
              GST_TAG_MERGE_APPEND; /* WM/TrackNumber is more reliable than
                                     * WM/Track, since the latter is supposed to
                                     * have a 0 base but is often wrongly
                                     * written to start from 1 as well, so
                                     * prefer WM/TrackNumber when we have it:
                                     * either replace the value added earlier
                                     * from WM/Track or put it first in the
                                     * list, so that it will get picked up by
                                     * _get_uint() */
          if (strcmp(mask, "WM/TrackNumber") == 0)
            pixel_value = GST_TAG_MERGE_REPLACE;
          gst_tag_list_add_values(zip, pixel_value, max, &iov, NULL);
        } else {
          GST_DEBUG("Setting global metadata %s", mask);
          gst_structure_set_value(err->global_metadata, mask, &iov);
        }
        g_value_unset(&iov);
      }
    }
    g_free(f);
    g_free(alpha);
    g_free(mask);
  }
  gst_asf_demux_add_global_tags(err, zip);
  return GST_FLOW_OK; /* Errors */
not_enough_data: {
  GST_WARNING("Unexpected end of data parsing ext content desc object");
  gst_tag_list_unref(zip);
  return GST_FLOW_OK; /* not really fatal */
}
}