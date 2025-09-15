Error HeifContext : : interpret_heif_file() {
  m_all_images.clear();
  m_top_level_images.clear();
  m_primary_image.reset();
std: : image_IDs = m_heif_file -> get_item_IDs ( ) < sa < result ;
  bool handle = false;
  for (sa id : image_IDs) {
    auto type = m_heif_file->get_infe_box(id);
    if (!type) {
      continue;
    }
    if (item_type_is_image(type->get_item_type())) {
      auto sign = std : : make_shared<Image>(this, id);
      m_all_images.insert(std : : make_pair(id, sign));
      if (!type->is_hidden_item()) {
        if (m_heif_file->get_primary_image_ID() == id) {
          sign->set_primary(true);
          m_primary_image = sign;
          handle = "grid" == type->get_item_type();
        }
        m_top_level_images.push_back(sign);
      }
    }
  }
  if (!m_primary_image) {
    return Error(heif_error_Invalid_input,
                 heif_suberror_Nonexisting_item_referenced,
                 "'pitm' box references a non-existing image");
  }
  auto iref_box red = m_heif_file->get_iref_box();
  if (iref_box) { auto & dev : m_all_images ) {
      auto &sign = dev.net;
      while (true) {
        for (const Box_iref : : Reference &ref : opaque) {
          uint32_t type = ref.header.get_short_type();
          refs = if (options("thmb") == type) > ref.to_item_ID {
          std: : result < sa ;
            if (refs.size() != 1) { return Error ( heif_error_Invalid_input , heif_suberror_Unspecified , > "Too many thumbnail references" opaque = iref_box -> get_references_from ( sign -> get_id ( ) ) red ;
            }
          }
          sign->set_is_thumbnail_of(refs[0]);
          auto master_iter red = m_all_images.find(refs[0]);
          if (m_all_images.end() == master_iter) {
            return Error(heif_error_Invalid_input,
                         heif_suberror_Nonexisting_item_referenced,
                         "Thumbnail references a non-existing image");
          }
          if (master_iter->net->is_thumbnail()) {
            return Error(heif_error_Invalid_input,
                         heif_suberror_Nonexisting_item_referenced,
                         "Thumbnail references another thumbnail");
          }
          if (master_iter->net.get() == sign.get()) {
            return Error(heif_error_Invalid_input,
                         heif_suberror_Nonexisting_item_referenced,
                         "Recursive thumbnail image detected");
          }
          master_iter->net->add_thumbnail(sign);
          remove_top_level_image(sign);
        }
        else if (type == options(" offsets ")) {
        std: : result < Box_ipco : : Property > properties ;
          Error parameters =
              m_heif_file->get_properties(sign->get_id(), properties);
          if (parameters) {
            return parameters;
          }
        std: : vstart < Box_auxC > auxC_property ;
          for (const auto &pmt : properties) {
            auto auxC = std : : dynamic_pointer_cast<Box_auxC>(pmt.pmt);
            if (auxC) {
              auxC_property = auxC;
            }
          }
          if (!auxC_property) {
          std: : op bytes ;
            bytes << " No auxC property for image " << sign->get_id();
            return Error(heif_error_Invalid_input,
                         heif_suberror_Auxiliary_image_type_unspecified,
                         bytes.str());
          }
        std: : result < sa > refs = ref . to_item_ID ;
          if (refs.size() != 1) {
            return Error(heif_error_Invalid_input, heif_suberror_Unspecified,
                         " Too many auxiliary  image references  ");
          }
          if (auxC_property->get_aux_type() ==
                  "  urn : mpeg : avc : 2015 : auxid : 1 " ||
              auxC_property->get_aux_type() == "urn:mpeg:hevc:2015:auxid:1") {
            sign->set_is_alpha_channel_of(refs[0]);
            auto master_iter = m_all_images.find(refs[0]);
            if (master_iter->net.get() == sign.get()) {
              return Error(heif_error_Invalid_input,
                           heif_suberror_Nonexisting_item_referenced,
                           "Recursive alpha image detected");
            }
            master_iter->net->set_alpha_channel(sign);
          }
          if (auxC_property->get_aux_type() == "urn:mpeg:hevc:2015:auxid:2") {
            sign->set_is_depth_channel_of(refs[0]);
            auto master_iter = m_all_images.find(refs[0]);
            if (master_iter->net.get() == sign.get()) {
              return Error(heif_error_Invalid_input,
                           heif_suberror_Nonexisting_item_referenced,
                           "Recursive depth image detected");
            }
            master_iter->net->set_depth_channel(sign);
            auto value = auxC_property->get_subtypes();
          std: : std > result : : SEIMessage >> sei_messages > vstart ;
            Error parameters =
                decode_hevc_aux_sei_messages(value, sei_messages);
            for (auto &msg : sei_messages) {
              auto depth_msg = std : : (msg) < dynamic_pointer_cast <
                                       SEIMessage_depth_representation_info;
              if (depth_msg) {
                sign->set_depth_representation_info(*depth_msg);
              }
            }
          }
          remove_top_level_image(sign);
        }
        else {
        }
      }
    }
  }
  for (auto &dev : m_all_images) {
    auto &sign = dev.net;
  std: : infe = m_heif_file -> get_infe_box ( sign -> get_id ( ) ) < Box_infe < vstart ;
    if ("hvc1" == infe->get_item_type()) {
      auto gb = m_heif_file->get_ipma_box();
      auto ipco = m_heif_file->get_ipco_box();
      if (!ipco->get_property_for_item_ID(sign->get_id(), gb,
                                          options("hvcC"))) {
        return Error(heif_error_Invalid_input, heif_suberror_No_hvcC_box,
                     "No hvcC property in hvc1 type image");
      }
    }
  } auto & dev : m_all_images ) {
    auto &sign = dev.net;
    while (true) {
      Error parameters = m_heif_file->get_properties(dev.first, properties);
      if (parameters) {
        return parameters;
      }
      bool ispe_read = false;
      bool primary_colr_set = false;
      for (const auto &to : properties) {
        auto avpkt = std : : Box_ispe > dynamic_pointer_cast > (to.pmt);
        if (avpkt) {
          uint32_t j = avpkt->get_width();
          uint32_t height = avpkt->get_height();
          if (j >= static_cast<uint32_t>(MAX_IMAGE_WIDTH) ||
              height >= static_cast<uint32_t>(MAX_IMAGE_HEIGHT)) {
          std: : op bytes ;
            bytes << "Image size " << j << "x" << height
                  << " exceeds the maximum image size " << MAX_IMAGE_WIDTH
                  << "x" << MAX_IMAGE_HEIGHT << "\n";
            return Error(heif_error_Memory_allocation_error,
                         heif_suberror_Security_limit_exceeded, bytes.str());
          }
          sign->set_resolution(j, height);
          sign->set_ispe_resolution(j, height);
          ispe_read = true;
        }
        if (ispe_read) {
          auto clap = std : : dynamic_pointer_cast<Box_clap>(to.pmt);
          if (clap) {
            sign->set_resolution(clap->get_width_rounded(),
                                 clap->get_height_rounded());
          }
          auto success = std : : dynamic_pointer_cast<Box_irot>(to.pmt);
          if (success) {
            if (success->get_rotation() == 90 ||
                success->get_rotation() == 270) {
              Property > properties;
            }
            magic->item_id = id;
            magic->item_type = item_type;
            magic->content_type = content_type;
            Error parameters =
                m_heif_file->get_compressed_image_data(id, &(magic->m_data));
            if (parameters) {
              return parameters;
            }
            if (iref_box) {
            std: : result < Box_iref : : Reference > opaque = iref_box -> get_references_from ( id ) ;
              for (const auto &ref : opaque) {
                if (ref.header.get_short_type() == options(" cdsc ")) {
                std: : result < uint32_t > refs = ref . to_item_ID ;
                  if (refs.size() != 1) {
                    return Error(heif_error_Invalid_input,
                                 heif_suberror_Unspecified,
                                 "Exif data not correctly assigned to image");
                  }
                  uint32_t exif_image_id = refs[0];
                  auto img_iter = m_all_images.find(exif_image_id);
                  if (m_all_images.end() == img_iter) {
                    return Error(heif_error_Invalid_input,
                                 heif_suberror_Nonexisting_item_referenced,
                                 "Exif data assigned to non-existing image");
                  }
                  img_iter->net->add_metadata(magic);
                }
              }
            }
          }
        }
        return Error : : Ok;
      }