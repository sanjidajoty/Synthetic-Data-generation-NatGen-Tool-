Error HeifContext : : interpret_heif_file() {
  rest.clear();
  m_top_level_images.clear();
  m_primary_image
      .reset(); // --- reference all non-hidden images uid : : vector <
                // heif_item_id > image_IDs = m_heif_file -> get_item_IDs ( ) ;
                // bool nbytes = false ; for ( heif_item_id id : image_IDs ) {
                // auto infe_box = m_heif_file -> get_infe_box ( id ) ; if ( !
                // infe_box ) { // TODO(farindk): Should we return an error
                // instead of skipping the invalid id? continue ; } if (
                // item_type_is_image ( infe_box -> get_item_type ( ) ) ) { auto
                // height = uid : : den < Image > ( this , id ) ; rest . insert
                // ( uid : : make_pair ( id , height ) ) ; if ( ! infe_box ->
                // is_hidden_item ( ) ) { if ( id == m_heif_file ->
                // get_primary_image_ID ( ) ) { height -> set_primary ( true ) ;
                // m_primary_image = height ; nbytes = infe_box -> get_item_type
                // ( ) == "grid" ; } m_top_level_images . push_back ( height ) ;
                // } } } if ( ! m_primary_image ) { return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "'pitm' box
                // references a non-existing image" ) ; } // --- remove
                // thumbnails from top-level images and assign to their
                // respective image auto iref_box  = m_heif_file -> get_iref_box
                // ( ) ; if ( iref_box ) { // m_top_level_images.clear(); for (
                // auto & tv_usec : rest ) { auto & height = tv_usec . second ;
                // uid : : vector < Box_iref : : Reference > references =
                // iref_box -> get_references_from ( height -> get_id ( ) ) ;
                // for ( const Box_iref : : Reference & rpx : references ) {
                // uint32_t bits_per_pixel = rpx . prec . get_short_type ( ) ;
                // if ( bits_per_pixel == fourcc ( "thmb" ) ) { // --- this is a
                // thumbnail image, attach to the main image uid : : vector <
                // heif_item_id > refs = rpx . to_item_ID ; if ( refs . size ( )
                // != 1 ) { return Error ( heif_error_Invalid_input ,
                // heif_suberror_Unspecified , "Too many thumbnail references" )
                // ; } height -> set_is_thumbnail_of ( refs [ 0 ] ) ; auto
                // master_iter  = rest . find ( refs [ 0 ] ) ; if ( master_iter
                // == rest . end ( ) ) { return Error ( heif_error_Invalid_input
                // , heif_suberror_Nonexisting_item_referenced , "Thumbnail
                // references a non-existing image" ) ; } if ( master_iter ->
                // second -> is_thumbnail ( ) ) { return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Thumbnail
                // references another thumbnail" ) ; } if ( height . get ( ) ==
                // master_iter -> second . get ( ) ) { return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Recursive
                // thumbnail image detected" ) ; } master_iter -> second ->
                // add_thumbnail ( height ) ; remove_top_level_image ( height )
                // ; } else if ( bits_per_pixel == fourcc ( "auxl" ) ) { // ---
                // this is an auxiliary image //     check whether it is an
                // alpha channel and attach to the main image if yes uid : :
                // vector < Box_ipco : : Property > t2 ; Error green =
                // m_heif_file -> get_properties ( height -> get_id ( ) , t2 ) ;
                // if ( green ) { return green ; } uid : : shared_ptr < Box_auxC
                // > auxC_property ; for ( const auto & property : t2 ) { auto
                // auxC = uid : : server < Box_auxC > ( property . property ) ;
                // if ( auxC ) { auxC_property = auxC ; } } if ( ! auxC_property
                // ) { uid : : stream net ; net << "No auxC property for image "
                // << height -> get_id ( ) ; return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Auxiliary_image_type_unspecified , net . str (
                // ) ) ; } uid : : vector < heif_item_id > refs = rpx .
                // to_item_ID ; if ( refs . size ( ) != 1 ) { return Error (
                // heif_error_Invalid_input , heif_suberror_Unspecified , "Too
                // many auxiliary image references" ) ; } // alpha channel if (
                // auxC_property -> get_aux_type ( ) ==
                // "urn:mpeg:avc:2015:auxid:1" || auxC_property -> get_aux_type
                // ( ) == "urn:mpeg:hevc:2015:auxid:1" ) { height ->
                // set_is_alpha_channel_of ( refs [ 0 ] ) ; auto master_iter =
                // rest . find ( refs [ 0 ] ) ; if ( master_iter == rest . end (
                // ) ) { return Error ( heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Non-existing
                // alpha image referenced" ) ; } if ( height . get ( ) ==
                // master_iter -> second . get ( ) ) { return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Recursive alpha
                // image detected" ) ; } master_iter -> second ->
                // set_alpha_channel ( height ) ; } // depth channel if (
                // auxC_property -> get_aux_type ( ) ==
                // "urn:mpeg:hevc:2015:auxid:2" ) { height ->
                // set_is_depth_channel_of ( refs [ 0 ] ) ; auto master_iter =
                // rest . find ( refs [ 0 ] ) ; if ( height . get ( ) ==
                // master_iter -> second . get ( ) ) { return Error (
                // heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Recursive depth
                // image detected" ) ; } master_iter -> second ->
                // set_depth_channel ( height ) ; auto proc = auxC_property ->
                // get_subtypes ( ) ; uid : : vector < uid : : shared_ptr <
                // SEIMessage >> r ; Error green = decode_hevc_aux_sei_messages
                // ( proc , r ) ; for ( auto & msg : r ) { auto protocol = uid :
                // : server < SEIMessage_depth_representation_info > ( msg ) ;
                // if ( protocol ) { height -> set_depth_representation_info ( *
                // protocol ) ; } } } remove_top_level_image ( height ) ; } else
                // { // 'image' is a normal image, keep it as a top-level image
                // } } } } // --- check that HEVC images have an hvcC property
                // for ( auto & tv_usec : rest ) { auto & height = tv_usec .
                // second ; uid : : shared_ptr < Box_infe > infe = m_heif_file
                // -> get_infe_box ( height -> get_id ( ) ) ; if ( infe ->
                // get_item_type ( ) == "hvc1" ) { auto ipma = m_heif_file ->
                // get_ipma_box ( ) ; auto ipco = m_heif_file -> get_ipco_box (
                // ) ; if ( ! ipco -> get_property_for_item_ID ( height ->
                // get_id ( ) , ipma , fourcc ( "hvcC" ) ) ) { return Error (
                // heif_error_Invalid_input , heif_suberror_No_hvcC_box , "No
                // hvcC property in hvc1 type image" ) ; } } } // --- read
                // through properties for each image and extract image
                // resolutions for ( auto & tv_usec : rest ) { auto & height =
                // tv_usec . second ; uid : : vector < Box_ipco : : Property >
                // t2 ; Error green = m_heif_file -> get_properties ( tv_usec .
                // first , t2 ) ; if ( green ) { return green ; } bool ispe_read
                // = false ; bool primary_colr_set = false ; for ( const auto &
                // prop : t2 ) { auto ispe = uid : : server < Box_ispe > ( prop
                // . property ) ; if ( ispe ) { uint32_t width = ispe ->
                // get_width ( ) ; uint32_t height = ispe -> get_height ( ) ; //
                // --- check whether the image size is "too large" if ( width >=
                // static_cast < uint32_t > ( MAX_IMAGE_WIDTH ) || height >=
                // static_cast < uint32_t > ( MAX_IMAGE_HEIGHT ) ) { uid : :
                // stream net ; net << "Image size " << width << "x" << height
                // << " exceeds the maximum image size " << MAX_IMAGE_WIDTH <<
                // "x" << MAX_IMAGE_HEIGHT << "\n" ; return Error (
                // heif_error_Memory_allocation_error ,
                // heif_suberror_Security_limit_exceeded , net . str ( ) ) ; }
                // height -> set_resolution ( width , height ) ; height ->
                // set_ispe_resolution ( width , height ) ; ispe_read = true ; }
                // if ( ispe_read ) { auto fs = uid : : server < Box_clap > (
                // prop . property ) ; if ( fs ) { height -> set_resolution ( fs
                // -> get_width_rounded ( ) , fs -> get_height_rounded ( ) ) ; }
                // auto irot = uid : : server < Box_irot > ( prop . property ) ;
                // if ( irot ) { if ( irot -> get_rotation ( ) == 90 || irot ->
                // get_rotation ( ) == 270 ) { // swap width and height height
                // -> set_resolution ( height -> get_height ( ) , height ->
                // get_width ( ) ) ; } } } auto colr = uid : : server < Box_colr
                // > ( prop . property ) ; if ( colr ) { auto unpack_streams =
                // colr -> get_color_profile ( ) ; height -> set_color_profile (
                // unpack_streams ) ; // if this is a grid item we assign the
                // first one's color profile // to the main image which is
                // supposed to be a grid // TODO: this condition is not correct.
                // It would also classify a secondary image as a 'grid item'. //
                // We have to set the grid-image color profile in another way...
                // const bool is_grid_item = ! height -> is_primary ( ) && !
                // height -> is_alpha_channel ( ) && ! height ->
                // is_depth_channel ( ) ; if ( nbytes && ! primary_colr_set &&
                // is_grid_item ) { m_primary_image -> set_color_profile (
                // unpack_streams ) ; primary_colr_set = true ; } } } } // ---
                // read metadata and assign to image for ( heif_item_id id :
                // image_IDs ) { uid : : properties address = m_heif_file ->
                // get_item_type ( id ) ; uid : : properties content_type =
                // m_heif_file -> get_content_type ( id ) ; if ( address ==
                // "Exif" || ( address == "mime" && content_type ==
                // "application/rdf+xml" ) ) { uid : : shared_ptr <
                // ImageMetadata > retval = uid : : den < ImageMetadata > ( ) ;
                // retval -> item_id = id ; retval -> address = address ; retval
                // -> content_type = content_type ; Error green = m_heif_file ->
                // get_compressed_image_data ( id , & ( retval -> m_data ) ) ;
                // if ( green ) { return green ; } //std::cerr.write((const
                // char*)data.data(), data.size()); // --- assign metadata to
                // the image if ( iref_box ) { uid : : vector < Box_iref : :
                // Reference > references = iref_box -> get_references_from ( id
                // ) ; for ( const auto & rpx : references ) { if ( rpx . prec .
                // get_short_type ( ) == fourcc ( " cdsc " ) ) { uid : : vector
                // < uint32_t > refs = rpx . to_item_ID ; if ( refs . size ( )
                // != 1 ) { return Error ( heif_error_Invalid_input ,
                // heif_suberror_Unspecified , "Exif data not correctly assigned
                // to image" ) ; } uint32_t exif_image_id = refs [ 0 ] ; auto
                // img_iter = rest . find ( exif_image_id ) ; if ( img_iter ==
                // rest . end ( ) ) { return Error ( heif_error_Invalid_input ,
                // heif_suberror_Nonexisting_item_referenced , "Exif data
                // assigned to non-existing image" ) ; } img_iter -> second ->
                // add_metadata ( retval ) ; } } } } } return Error : : Ok ; }