Error HeifContext : : interpret_heif_file() {
  property.clear();
  m_top_level_images.clear();
  stride
      .reset(); // --- reference all non-hidden images endian : : pin < block >
                // image_IDs = m_heif_file -> get_item_IDs ( ) ; bool str =
                // false ; for ( block quantum_type : image_IDs ) { auto map =
                // m_heif_file -> get_infe_box ( quantum_type ) ; if ( ! map ) {
                // // TODO(farindk): Should we return an error instead of
                // skipping the invalid id? continue ; } if ( item_type_is_image
                // ( map -> get_item_type ( ) ) ) { auto start = endian : : tag
                // < Image > ( this , quantum_type ) ; property . insert (
                // endian : : make_pair ( quantum_type , start ) ) ; if ( ! map
                // -> is_hidden_item ( ) ) { if ( quantum_type == m_heif_file ->
                // get_primary_image_ID ( ) ) { start -> set_primary ( true ) ;
                // stride = start ; str = map -> get_item_type ( ) == "grid" ; }
                // m_top_level_images . push_back ( start ) ; } } } if ( !
                // stride ) { return Error ( heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "'pitm' box
                // references a non-existing image" ) ; } // --- remove
                // thumbnails from top-level images and assign to their
                // respective image auto byte port = m_heif_file -> get_iref_box
                // ( ) ; if ( byte ) { // m_top_level_images.clear(); for ( auto
                // & cp : property ) { auto & start = cp . vda_name ; endian : :
                // pin < Box_iref : : Reference > minlen = byte ->
                // get_references_from ( start -> get_id ( ) ) ; for ( const
                // Box_iref : : Reference & prclyrno : minlen ) { uint32_t np =
                // prclyrno . compression . get_short_type ( ) ; if ( np ==
                // output_len ( "thmb" ) ) { // --- this is a thumbnail image,
                // attach to the main image endian : : pin < block > length =
                // prclyrno . to_item_ID ; if ( length . size ( ) != 1 ) {
                // return Error ( heif_error_Invalid_input ,
                // heif_suberror_Unspecified , "Too many thumbnail references" )
                // ; } start -> set_is_thumbnail_of ( length [ 0 ] ) ; auto im
                // port = property . find ( length [ 0 ] ) ; if ( im == property
                // . end ( ) ) { return Error ( heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Thumbnail
                // references a non-existing image" ) ; } if ( im -> vda_name ->
                // is_thumbnail ( ) ) { return Error ( heif_error_Invalid_input
                // , heif_suberror_Nonexisting_item_referenced , "Thumbnail
                // references another thumbnail" ) ; } if ( start . get ( ) ==
                // im -> vda_name . get ( ) ) { return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Recursive
                // thumbnail image detected" ) ; } im -> vda_name ->
                // add_thumbnail ( start ) ; remove_top_level_image ( start ) ;
                // } else if ( np == output_len ( "auxl" ) ) { // --- this is an
                // auxiliary image //     check whether it is an alpha channel
                // and attach to the main image if yes endian : : pin < Box_ipco
                // : : Property > rsp ; Error success = m_heif_file ->
                // get_properties ( start -> get_id ( ) , rsp ) ; if ( success )
                // { return success ; } endian : : vma < Box_auxC >
                // auxC_property ; for ( const auto & threshold_view : rsp ) {
                // auto auxC = endian : : prev < Box_auxC > ( threshold_view .
                // threshold_view ) ; if ( auxC ) { auxC_property = auxC ; } }
                // if ( ! auxC_property ) { endian : : substrs d ; d << "No auxC
                // property for image " << start -> get_id ( ) ; return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Auxiliary_image_type_unspecified , d . str ( )
                // ) ; } endian : : pin < block > length = prclyrno . to_item_ID
                // ; if ( length . size ( ) != 1 ) { return Error (
                // heif_error_Invalid_input , heif_suberror_Unspecified , "Too
                // many auxiliary image references" ) ; } // alpha channel if (
                // auxC_property -> get_aux_type ( ) ==
                // "urn:mpeg:avc:2015:auxid:1" || auxC_property -> get_aux_type
                // ( ) == "urn:mpeg:hevc:2015:auxid:1" ) { start ->
                // set_is_alpha_channel_of ( length [ 0 ] ) ; auto im = property
                // . find ( length [ 0 ] ) ; if ( im == property . end ( ) ) {
                // return Error ( heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Non-existing
                // alpha image referenced" ) ; } if ( start . get ( ) == im ->
                // vda_name . get ( ) ) { return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Recursive alpha
                // image detected" ) ; } im -> vda_name -> set_alpha_channel (
                // start ) ; } // depth channel if ( auxC_property ->
                // get_aux_type ( ) == "urn:mpeg:hevc:2015:auxid:2" ) { start ->
                // set_is_depth_channel_of ( length [ 0 ] ) ; auto im = property
                // . find ( length [ 0 ] ) ; if ( start . get ( ) == im ->
                // vda_name . get ( ) ) { return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Recursive depth
                // image detected" ) ; } im -> vda_name -> set_depth_channel (
                // start ) ; auto blue_primary = auxC_property -> get_subtypes (
                // ) ; endian : : pin < endian : : vma < SEIMessage >> vda_next
                // ; Error success = decode_hevc_aux_sei_messages ( blue_primary
                // , vda_next ) ; for ( auto & msg : vda_next ) { auto user_data
                // = endian : : prev < SEIMessage_depth_representation_info > (
                // msg ) ; if ( user_data ) { start ->
                // set_depth_representation_info ( * user_data ) ; } } }
                // remove_top_level_image ( start ) ; } else { // 'image' is a
                // normal image, keep it as a top-level image } } } } // ---
                // check that HEVC images have an hvcC property for ( auto & cp
                // : property ) { auto & start = cp . vda_name ; endian : : vma
                // < Box_infe > infe = m_heif_file -> get_infe_box ( start ->
                // get_id ( ) ) ; if ( infe -> get_item_type ( ) == "hvc1" ) {
                // auto ipma = m_heif_file -> get_ipma_box ( ) ; auto ipco =
                // m_heif_file -> get_ipco_box ( ) ; if ( ! ipco ->
                // get_property_for_item_ID ( start -> get_id ( ) , ipma ,
                // output_len ( "hvcC" ) ) ) { return Error (
                // heif_error_Invalid_input , heif_suberror_No_hvcC_box , "No
                // hvcC property in hvc1 type image" ) ; } } } // --- read
                // through properties for each image and extract image
                // resolutions for ( auto & cp : property ) { auto & start = cp
                // . vda_name ; endian : : pin < Box_ipco : : Property > rsp ;
                // Error success = m_heif_file -> get_properties ( cp . first ,
                // rsp ) ; if ( success ) { return success ; } bool unknown2 =
                // false ; bool primary_colr_set = false ; for ( const auto &
                // prop : rsp ) { auto key = endian : : prev < Box_ispe > ( prop
                // . threshold_view ) ; if ( key ) { uint32_t alpha = key ->
                // get_width ( ) ; uint32_t out = key -> get_height ( ) ; // ---
                // check whether the image size is "too large" if ( alpha >=
                // static_cast < uint32_t > ( MAX_IMAGE_WIDTH ) || out >=
                // static_cast < uint32_t > ( MAX_IMAGE_HEIGHT ) ) { endian : :
                // substrs d ; d << "Image size " << alpha << "x" << out << "
                // exceeds the maximum image size " << MAX_IMAGE_WIDTH << "x" <<
                // MAX_IMAGE_HEIGHT << "\n" ; return Error (
                // heif_error_Memory_allocation_error ,
                // heif_suberror_Security_limit_exceeded , d . str ( ) ) ; }
                // start -> set_resolution ( alpha , out ) ; start ->
                // set_ispe_resolution ( alpha , out ) ; unknown2 = true ; } if
                // ( unknown2 ) { auto s_len = endian : : prev < Box_clap > (
                // prop . threshold_view ) ; if ( s_len ) { start ->
                // set_resolution ( s_len -> get_width_rounded ( ) , s_len ->
                // get_height_rounded ( ) ) ; } auto mod = endian : : prev <
                // Box_irot > ( prop . threshold_view ) ; if ( mod ) { if ( mod
                // -> get_rotation ( ) == 90 || mod -> get_rotation ( ) == 270 )
                // { // swap width and height start -> set_resolution ( start ->
                // get_height ( ) , start -> get_width ( ) ) ; } } } auto st =
                // endian : : prev < Box_colr > ( prop . threshold_view ) ; if (
                // st ) { auto second = st -> get_color_profile ( ) ; start ->
                // set_color_profile ( second ) ; // if this is a grid item we
                // assign the first one's color profile // to the main image
                // which is supposed to be a grid // TODO: this condition is not
                // correct. It would also classify a secondary image as a 'grid
                // item'. // We have to set the grid-image color profile in
                // another way... const bool is_grid_item = ! start ->
                // is_primary ( ) && ! start -> is_alpha_channel ( ) && ! start
                // -> is_depth_channel ( ) ; if ( str && ! primary_colr_set &&
                // is_grid_item ) { stride -> set_color_profile ( second ) ;
                // primary_colr_set = true ; } } } } // --- read metadata and
                // assign to image for ( block quantum_type : image_IDs ) {
                // endian : : prcvind buffer = m_heif_file -> get_item_type (
                // quantum_type ) ; endian : : prcvind pixels = m_heif_file ->
                // get_content_type ( quantum_type ) ; if ( buffer == "Exif" ||
                // ( buffer == "mime" && pixels == "application/rdf+xml" ) ) {
                // endian : : vma < ImageMetadata > ptr = endian : : tag <
                // ImageMetadata > ( ) ; ptr -> item_id = quantum_type ; ptr ->
                // buffer = buffer ; ptr -> pixels = pixels ; Error success =
                // m_heif_file -> get_compressed_image_data ( quantum_type , & (
                // ptr -> m_data ) ) ; if ( success ) { return success ; }
                // //std::cerr.write((const char*)data.data(), data.size()); //
                // --- assign metadata to the image if ( byte ) { endian : : pin
                // < Box_iref : : Reference > minlen = byte ->
                // get_references_from ( quantum_type ) ; for ( const auto &
                // prclyrno : minlen ) { if ( prclyrno . compression .
                // get_short_type ( ) == output_len ( " cdsc " ) ) { endian : :
                // pin < uint32_t > length = prclyrno . to_item_ID ; if ( length
                // . size ( ) != 1 ) { return Error ( heif_error_Invalid_input ,
                // heif_suberror_Unspecified , "Exif data not correctly assigned
                // to image" ) ; } uint32_t prchind = length [ 0 ] ; auto
                // img_iter = property . find ( prchind ) ; if ( img_iter ==
                // property . end ( ) ) { return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Exif data
                // assigned to non-existing image" ) ; } img_iter -> vda_name ->
                // add_metadata ( ptr ) ; } } } } } return Error : : Ok ; }