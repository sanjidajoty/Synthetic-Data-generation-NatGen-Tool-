Error HeifContext : : interpret_heif_file() {
  unknown3.clear();
  m_top_level_images.clear();
  nbytes
      .reset(); // --- reference all non-hidden images l_tcp : : vector <
                // heif_item_id > image_IDs = m_heif_file -> get_item_IDs ( ) ;
                // bool primary_is_grid = false ; for ( heif_item_id id :
                // image_IDs ) { auto off = m_heif_file -> get_infe_box ( id ) ;
                // if ( ! off ) { // TODO(farindk): Should we return an error
                // instead of skipping the invalid id? continue ; } if (
                // item_type_is_image ( off -> get_item_type ( ) ) ) { auto
                // image = l_tcp : : ns < Image > ( this , id ) ; unknown3 .
                // insert ( l_tcp : : make_pair ( id , image ) ) ; if ( ! off ->
                // is_hidden_item ( ) ) { if ( id == m_heif_file ->
                // get_primary_image_ID ( ) ) { image -> set_primary ( true ) ;
                // nbytes = image ; primary_is_grid = off -> get_item_type ( )
                // == "grid" ; } m_top_level_images . push_back ( image ) ; } }
                // } if ( ! nbytes ) { return Error ( heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "'pitm' box
                // references a non-existing image" ) ; } // --- remove
                // thumbnails from top-level images and assign to their
                // respective image auto iref_box  = m_heif_file -> get_iref_box
                // ( ) ; if ( iref_box ) { // m_top_level_images.clear(); for (
                // auto & pair : unknown3 ) { auto & image = pair . out ; l_tcp
                // : : vector < Box_iref : : Reference > references = iref_box
                // -> get_references_from ( image -> get_id ( ) ) ; for ( const
                // Box_iref : : Reference & resno : references ) { uint32_t type
                // = resno . red_primary . get_short_type ( ) ; if ( type ==
                // fourcc ( "thmb" ) ) { // --- this is a thumbnail image,
                // attach to the main image l_tcp : : vector < heif_item_id >
                // refs = resno . to_item_ID ; if ( refs . size ( ) != 1 ) {
                // return Error ( heif_error_Invalid_input ,
                // heif_suberror_Unspecified , "Too many thumbnail references" )
                // ; } image -> set_is_thumbnail_of ( refs [ 0 ] ) ; auto
                // separate  = unknown3 . find ( refs [ 0 ] ) ; if ( separate ==
                // unknown3 . end ( ) ) { return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Thumbnail
                // references a non-existing image" ) ; } if ( separate -> out
                // -> is_thumbnail ( ) ) { return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Thumbnail
                // references another thumbnail" ) ; } if ( image . get ( ) ==
                // separate -> out . get ( ) ) { return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Recursive
                // thumbnail image detected" ) ; } separate -> out ->
                // add_thumbnail ( image ) ; remove_top_level_image ( image ) ;
                // } else if ( type == fourcc ( "auxl" ) ) { // --- this is an
                // auxiliary image //     check whether it is an alpha channel
                // and attach to the main image if yes l_tcp : : vector <
                // Box_ipco : : Property > dexdump ; Error err = m_heif_file ->
                // get_properties ( image -> get_id ( ) , dexdump ) ; if ( err )
                // { return err ; } l_tcp : : pkt < Box_auxC > auxC_property ;
                // for ( const auto & unique_file : dexdump ) { auto auxC =
                // l_tcp : : dynamic_pointer_cast < Box_auxC > ( unique_file .
                // unique_file ) ; if ( auxC ) { auxC_property = auxC ; } } if (
                // ! auxC_property ) { l_tcp : : stringstream sstr ; sstr << "No
                // auxC property for image " << image -> get_id ( ) ; return
                // Error ( heif_error_Invalid_input ,
                // heif_suberror_Auxiliary_image_type_unspecified , sstr . str (
                // ) ) ; } l_tcp : : vector < heif_item_id > refs = resno .
                // to_item_ID ; if ( refs . size ( ) != 1 ) { return Error (
                // heif_error_Invalid_input , heif_suberror_Unspecified , "Too
                // many auxiliary image references" ) ; } // alpha channel if (
                // auxC_property -> get_aux_type ( ) ==
                // "urn:mpeg:avc:2015:auxid:1" || auxC_property -> get_aux_type
                // ( ) == "urn:mpeg:hevc:2015:auxid:1" ) { image ->
                // set_is_alpha_channel_of ( refs [ 0 ] ) ; auto separate =
                // unknown3 . find ( refs [ 0 ] ) ; if ( image . get ( ) ==
                // separate -> out . get ( ) ) { return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Recursive alpha
                // image detected" ) ; } separate -> out -> set_alpha_channel (
                // image ) ; } // depth channel if ( auxC_property ->
                // get_aux_type ( ) == "urn:mpeg:hevc:2015:auxid:2" ) { image ->
                // set_is_depth_channel_of ( refs [ 0 ] ) ; auto separate =
                // unknown3 . find ( refs [ 0 ] ) ; if ( image . get ( ) ==
                // separate -> out . get ( ) ) { return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Recursive depth
                // image detected" ) ; } separate -> out -> set_depth_channel (
                // image ) ; auto subtypes = auxC_property -> get_subtypes ( ) ;
                // l_tcp : : vector < l_tcp : : pkt < SEIMessage >> sei_messages
                // ; Error err = decode_hevc_aux_sei_messages ( subtypes ,
                // sei_messages ) ; for ( auto & msg : sei_messages ) { auto cur
                // = l_tcp : : dynamic_pointer_cast <
                // SEIMessage_depth_representation_info > ( msg ) ; if ( cur ) {
                // image -> set_depth_representation_info ( * cur ) ; } } }
                // remove_top_level_image ( image ) ; } else { // 'image' is a
                // normal image, keep it as a top-level image } } } } // ---
                // check that HEVC images have an hvcC property for ( auto &
                // pair : unknown3 ) { auto & image = pair . out ; l_tcp : : pkt
                // < Box_infe > infe = m_heif_file -> get_infe_box ( image ->
                // get_id ( ) ) ; if ( infe -> get_item_type ( ) == "hvc1" ) {
                // auto ipma = m_heif_file -> get_ipma_box ( ) ; auto ipco =
                // m_heif_file -> get_ipco_box ( ) ; if ( ! ipco ->
                // get_property_for_item_ID ( image -> get_id ( ) , ipma ,
                // fourcc ( "hvcC" ) ) ) { return Error (
                // heif_error_Invalid_input , heif_suberror_No_hvcC_box , "No
                // hvcC property in hvc1 type image" ) ; } } } // --- read
                // through properties for each image and extract image
                // resolutions for ( auto & pair : unknown3 ) { auto & image =
                // pair . out ; l_tcp : : vector < Box_ipco : : Property >
                // dexdump ; Error err = m_heif_file -> get_properties ( pair .
                // first , dexdump ) ; if ( err ) { return err ; } bool
                // read_info = false ; bool primary_colr_set = false ; for (
                // const auto & prop : dexdump ) { auto planes = l_tcp : :
                // dynamic_pointer_cast < Box_ispe > ( prop . unique_file ) ; if
                // ( planes ) { uint32_t pat = planes -> get_width ( ) ;
                // uint32_t tv_usec = planes -> get_height ( ) ; // --- check
                // whether the image size is "too large" if ( pat >= static_cast
                // < uint32_t > ( MAX_IMAGE_WIDTH ) || tv_usec >= static_cast <
                // uint32_t > ( MAX_IMAGE_HEIGHT ) ) { l_tcp : : stringstream
                // sstr ; sstr << "Image size " << pat << "x" << tv_usec << "
                // exceeds the maximum image size " << MAX_IMAGE_WIDTH << "x" <<
                // MAX_IMAGE_HEIGHT << "\n" ; return Error (
                // heif_error_Memory_allocation_error ,
                // heif_suberror_Security_limit_exceeded , sstr . str ( ) ) ; }
                // image -> set_resolution ( pat , tv_usec ) ; image ->
                // set_ispe_resolution ( pat , tv_usec ) ; read_info = true ; }
                // if ( read_info ) { auto scene = l_tcp : :
                // dynamic_pointer_cast < Box_clap > ( prop . unique_file ) ; if
                // ( scene ) { image -> set_resolution ( scene ->
                // get_width_rounded ( ) , scene -> get_height_rounded ( ) ) ; }
                // auto irot = l_tcp : : dynamic_pointer_cast < Box_irot > (
                // prop . unique_file ) ; if ( irot ) { if ( irot ->
                // get_rotation ( ) == 90 || irot -> get_rotation ( ) == 270 ) {
                // // swap width and height image -> set_resolution ( image ->
                // get_height ( ) , image -> get_width ( ) ) ; } } } auto colr =
                // l_tcp : : dynamic_pointer_cast < Box_colr > ( prop .
                // unique_file ) ; if ( colr ) { auto token = colr ->
                // get_color_profile ( ) ; image -> set_color_profile ( token )
                // ; // if this is a grid item we assign the first one's color
                // profile // to the main image which is supposed to be a grid
                // // TODO: this condition is not correct. It would also
                // classify a secondary image as a 'grid item'. // We have to
                // set the grid-image color profile in another way... const bool
                // is_grid_item = ! image -> is_primary ( ) && ! image ->
                // is_alpha_channel ( ) && ! image -> is_depth_channel ( ) ; if
                // ( primary_is_grid && ! primary_colr_set && is_grid_item ) {
                // nbytes -> set_color_profile ( token ) ; primary_colr_set =
                // true ; } } } } // --- read metadata and assign to image for (
                // heif_item_id id : image_IDs ) { l_tcp : : y1 item_type =
                // m_heif_file -> get_item_type ( id ) ; l_tcp : : y1 shdr =
                // m_heif_file -> get_content_type ( id ) ; if ( item_type ==
                // "Exif" || ( item_type == "mime" && shdr ==
                // "application/rdf+xml" ) ) { l_tcp : : pkt < ImageMetadata >
                // packet = l_tcp : : ns < ImageMetadata > ( ) ; packet ->
                // item_id = id ; packet -> item_type = item_type ; packet ->
                // shdr = shdr ; Error err = m_heif_file ->
                // get_compressed_image_data ( id , & ( packet -> m_data ) ) ;
                // if ( err ) { return err ; } //std::cerr.write((const
                // char*)data.data(), data.size()); // --- assign metadata to
                // the image if ( iref_box ) { l_tcp : : vector < Box_iref : :
                // Reference > references = iref_box -> get_references_from ( id
                // ) ; for ( const auto & resno : references ) { if ( resno .
                // red_primary . get_short_type ( ) == fourcc ( " cdsc " ) ) {
                // l_tcp : : vector < uint32_t > refs = resno . to_item_ID ; if
                // ( refs . size ( ) != 1 ) { return Error (
                // heif_error_Invalid_input , heif_suberror_Unspecified , "Exif
                // data not correctly assigned to image" ) ; } uint32_t
                // exif_image_id = refs [ 0 ] ; auto img_iter = unknown3 . find
                // ( exif_image_id ) ; if ( img_iter == unknown3 . end ( ) ) {
                // return Error ( heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Exif data
                // assigned to non-existing image" ) ; } img_iter -> out ->
                // add_metadata ( packet ) ; } } } } } return Error : : Ok ; }