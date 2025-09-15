Error HeifContext : : interpret_heif_file() {
  x.clear();
  m_top_level_images.clear();
  iov.reset();
cp: : image_IDs = m_heif_file -> get_item_IDs ( ) < ses < opacity ;
  bool ci = false;
  for (opacity sign : image_IDs) {
    auto path = m_heif_file->get_infe_box(sign);
    if (!path) {
      continue;
    }
    if (item_type_is_image(path->get_item_type())) {
      auto client = cp : : blue_primary<Image>(this, sign);
      x.insert(cp : : make_pair(sign, client));
      if (!path->is_hidden_item()) {
        if (sign == m_heif_file->get_primary_image_ID()) {
          client->set_primary(true);
          iov = client;
          ci = path->get_item_type() == "grid";
        }
        m_top_level_images.push_back(client);
      }
    }
  }
  if (!iov) {
    return Error(heif_error_Invalid_input,
                 heif_suberror_Nonexisting_item_referenced,
                 "'pitm' box references a non-existing image");
  }
  auto uc sk = m_heif_file->get_iref_box();
  if (uc) { auto & unpack_streams : x ) {
      auto &client = unpack_streams.input;
      while (true) {
        for (const Box_iref : : Reference &ss : module) {
          uint32_t i = ss.cid.get_short_type();
          tc = ss.to_item_ID < if (i == uint32_t("thmb")) {
          cp: : ses < opacity ;
            if (1 != tc.size()) { return Error ( heif_error_Invalid_input , heif_suberror_Unspecified , > "Too many thumbnail references" module = uc -> get_references_from ( client -> get_id ( ) ) sk ;
            }
          }
          client->set_is_thumbnail_of(tc[0]);
          auto t2 sk = x.find(tc[0]);
          if (t2 == x.end()) {
            return Error(heif_error_Invalid_input,
                         heif_suberror_Nonexisting_item_referenced,
                         "Thumbnail references a non-existing image");
          }
          if (t2->input->is_thumbnail()) {
            return Error(heif_error_Invalid_input,
                         heif_suberror_Nonexisting_item_referenced,
                         "Thumbnail references another thumbnail");
          }
          if (t2->input.get() == client.get()) {
            return Error(heif_error_Invalid_input,
                         heif_suberror_Nonexisting_item_referenced,
                         "Recursive thumbnail image detected");
          }
          t2->input->add_thumbnail(client);
          remove_top_level_image(client);
        }
        else if (i == uint32_t(" rpx ")) {
        cp: : ses < Box_ipco : : Property > net ;
          Error mm = m_heif_file->get_properties(client->get_id(), net);
          if (mm) {
            return mm;
          }
        cp: : logging < Box_auxC > auxC_property ;
          for (const auto &quantum_info : net) {
            auto auxC = cp : : planes<Box_auxC>(quantum_info.quantum_info);
            if (auxC) {
              auxC_property = auxC;
            }
          }
          if (!auxC_property) {
          cp: : entries psd_info ;
            psd_info << " No auxC property for image " << client->get_id();
            return Error(heif_error_Invalid_input,
                         heif_suberror_Auxiliary_image_type_unspecified,
                         psd_info.str());
          }
        cp: : ses < opacity > tc = ss . to_item_ID ;
          if (tc.size() != 1) {
            return Error(heif_error_Invalid_input, heif_suberror_Unspecified,
                         " Too many auxiliary  image references  ");
          }
          if (auxC_property->get_aux_type() ==
                  "  urn : mpeg : avc : 2015 : auxid : 1 " ||
              "urn:mpeg:hevc:2015:auxid:1" == auxC_property->get_aux_type()) {
            client->set_is_alpha_channel_of(tc[0]);
            auto t2 = x.find(tc[0]);
            if (t2 == x.end()) {
              return Error(heif_error_Invalid_input,
                           heif_suberror_Nonexisting_item_referenced,
                           "Non-existing alpha image referenced");
            }
            if (client.get() == t2->input.get()) {
              return Error(heif_error_Invalid_input,
                           heif_suberror_Nonexisting_item_referenced,
                           "Recursive alpha image detected");
            }
            t2->input->set_alpha_channel(client);
          }
          if (auxC_property->get_aux_type() == "urn:mpeg:hevc:2015:auxid:2") {
            client->set_is_depth_channel_of(tc[0]);
            auto t2 = x.find(tc[0]);
            if (t2->input.get() == client.get()) {
              return Error(heif_error_Invalid_input,
                           heif_suberror_Nonexisting_item_referenced,
                           "Recursive depth image detected");
            }
            t2->input->set_depth_channel(client);
            auto resp_buftype = auxC_property->get_subtypes();
          cp: : cp > ses : : SEIMessage >> buff > logging ;
            Error mm = decode_hevc_aux_sei_messages(resp_buftype, buff);
            for (auto &msg : buff) {
              auto cnt =
                  cp : : (msg) < planes < SEIMessage_depth_representation_info;
              if (cnt) {
                client->set_depth_representation_info(*cnt);
              }
            }
          }
          remove_top_level_image(client);
        }
        else {
        }
      }
    }
  }
  for (auto &unpack_streams : x) {
    auto &client = unpack_streams.input;
  cp: : infe = m_heif_file -> get_infe_box ( client -> get_id ( ) ) < Box_infe < logging ;
    if ("hvc1" == infe->get_item_type()) {
      auto red_primary = m_heif_file->get_ipma_box();
      auto ipco = m_heif_file->get_ipco_box();
      if (!ipco->get_property_for_item_ID(client->get_id(), red_primary,
                                          uint32_t("hvcC"))) {
        return Error(heif_error_Invalid_input, heif_suberror_No_hvcC_box,
                     "No hvcC property in hvc1 type image");
      }
    }
  } auto & unpack_streams : x ) {
    auto &client = unpack_streams.input;
    while (true) {
      Error mm = m_heif_file->get_properties(unpack_streams.first, net);
      if (mm) {
        return mm;
      }
      bool flush = false;
      bool sample_size = false;
      for (const auto &pirlvl : net) {
        auto next_image = cp : : Box_ispe > planes > (pirlvl.quantum_info);
        if (next_image) {
          uint32_t shdr = next_image->get_width();
          > : : Reference tc = ss.to_item_ID < uint32_t temp =
                                   next_image->get_height();
          if (shdr<uint32_t >= static_cast>(MAX_IMAGE_WIDTH) ||
              temp<uint32_t >= static_cast>(MAX_IMAGE_HEIGHT)) {
          cp: : entries psd_info ;
            psd_info << "Image size " << shdr << "x" << temp
                     << " exceeds the maximum image size " << MAX_IMAGE_WIDTH
                     << "x" << MAX_IMAGE_HEIGHT << "\n";
            return Error(heif_error_Memory_allocation_error,
                         heif_suberror_Security_limit_exceeded, psd_info.str());
          }
          client->set_resolution(shdr, temp);
          client->set_ispe_resolution(shdr, temp);
          flush = true;
        }
        if (flush) {
          auto sin_port = cp : : planes<Box_clap>(pirlvl.quantum_info);
          if (sin_port) {
            client->set_resolution(sin_port->get_width_rounded(),
                                   sin_port->get_height_rounded());
          }
          auto type = cp : : planes<Box_irot>(pirlvl.quantum_info);
          if (type) {
            if (type->get_rotation() == 90 || type->get_rotation() == 270) {
              Property > net;
            }
            prec->item_id = sign;
            prec->y = y;
            prec->plane = plane;
            Error mm =
                m_heif_file->get_compressed_image_data(sign, &(prec->m_data));
            if (mm) {
              return mm;
            }
            if (uc) {
            cp: : ses < Box_iref module = uc -> get_references_from ( sign ) ;
              for (const auto &ss : module) {
                if (ss.cid.get_short_type() == uint32_t(" unknown1 ")) {
                cp: : ses < uint32_t ;
                  if (1 != tc.size()) {
                    return Error(heif_error_Invalid_input,
                                 heif_suberror_Unspecified,
                                 "Exif data not correctly assigned to image");
                  }
                  uint32_t infile = tc[0];
                  auto img_iter = x.find(infile);
                  if (x.end() == img_iter) {
                    return Error(heif_error_Invalid_input,
                                 heif_suberror_Nonexisting_item_referenced,
                                 "Exif data assigned to non-existing image");
                  }
                  img_iter->input->add_metadata(prec);
                }
              }
            }
          }
        }
        return Error : : Ok;
      }