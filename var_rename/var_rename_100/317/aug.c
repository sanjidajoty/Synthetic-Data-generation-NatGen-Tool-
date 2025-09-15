Error HeifContext : : interpret_heif_file() {
  gamma.clear();
  m_top_level_images.clear();
  fs.reset(); // --- reference all non-hidden images ystep : : total_len < tc >
              // image_IDs = m_heif_file -> get_item_IDs ( ) ; bool col = false
              // ; for ( tc verdef : image_IDs ) { auto dir = m_heif_file ->
              // get_infe_box ( verdef ) ; if ( ! dir ) { // TODO(farindk):
              // Should we return an error instead of skipping the invalid id?
              // continue ; } if ( item_type_is_image ( dir -> get_item_type ( )
              // ) ) { auto rpx = ystep : : val < Image > ( this , verdef ) ;
              // gamma . insert ( ystep : : make_pair ( verdef , rpx ) ) ; if (
              // ! dir -> is_hidden_item ( ) ) { if ( verdef == m_heif_file ->
              // get_primary_image_ID ( ) ) { rpx -> set_primary ( true ) ; fs =
              // rpx ; col = dir -> get_item_type ( ) == "grid" ; }
              // m_top_level_images . push_back ( rpx ) ; } } } if ( ! fs ) {
              // return Error ( heif_error_Invalid_input ,
              // heif_suberror_Nonexisting_item_referenced , "'pitm' box
              // references a non-existing image" ) ; } // --- remove thumbnails
              // from top-level images and assign to their respective image auto
              // sb sdb_parent = m_heif_file -> get_iref_box ( ) ; if ( sb ) {
              // // m_top_level_images.clear(); for ( auto & seg : gamma ) {
              // auto & rpx = seg . src ; ystep : : total_len < Box_iref : :
              // Reference > read_info = sb -> get_references_from ( rpx ->
              // get_id ( ) ) ; for ( const Box_iref : : Reference & copy :
              // read_info ) { uint32_t group = copy . top . get_short_type ( )
              // ; if ( group == override ( "thmb" ) ) { // --- this is a
              // thumbnail image, attach to the main image ystep : : total_len <
              // tc > tiff = copy . to_item_ID ; if ( tiff . size ( ) != 1 ) {
              // return Error ( heif_error_Invalid_input ,
              // heif_suberror_Unspecified , "Too many thumbnail references" ) ;
              // } rpx -> set_is_thumbnail_of ( tiff [ 0 ] ) ; auto block
              // sdb_parent = gamma . find ( tiff [ 0 ] ) ; if ( block == gamma
              // . end ( ) ) { return Error ( heif_error_Invalid_input ,
              // heif_suberror_Nonexisting_item_referenced , "Thumbnail
              // references a non-existing image" ) ; } if ( block -> src ->
              // is_thumbnail ( ) ) { return Error ( heif_error_Invalid_input ,
              // heif_suberror_Nonexisting_item_referenced , "Thumbnail
              // references another thumbnail" ) ; } if ( rpx . get ( ) == block
              // -> src . get ( ) ) { return Error ( heif_error_Invalid_input ,
              // heif_suberror_Nonexisting_item_referenced , "Recursive
              // thumbnail image detected" ) ; } block -> src -> add_thumbnail (
              // rpx ) ; remove_top_level_image ( rpx ) ; } else if ( group ==
              // override ( "auxl" ) ) { // --- this is an auxiliary image //
              // check whether it is an alpha channel and attach to the main
              // image if yes ystep : : total_len < Box_ipco : : Property > mem
              // ; Error g = m_heif_file -> get_properties ( rpx -> get_id ( ) ,
              // mem ) ; if ( g ) { return g ; } ystep : : uint64_t < Box_auxC >
              // auxC_property ; for ( const auto & planes : mem ) { auto auxC =
              // ystep : : errno < Box_auxC > ( planes . planes ) ; if ( auxC )
              // { auxC_property = auxC ; } } if ( ! auxC_property ) { ystep : :
              // module row ; row << "No auxC property for image " << rpx ->
              // get_id ( ) ; return Error ( heif_error_Invalid_input ,
              // heif_suberror_Auxiliary_image_type_unspecified , row . str ( )
              // ) ; } ystep : : total_len < tc > tiff = copy . to_item_ID ; if
              // ( tiff . size ( ) != 1 ) { return Error (
              // heif_error_Invalid_input , heif_suberror_Unspecified , "Too
              // many auxiliary image references" ) ; } // alpha channel if (
              // auxC_property -> get_aux_type ( ) ==
              // "urn:mpeg:avc:2015:auxid:1" || auxC_property -> get_aux_type (
              // ) == "urn:mpeg:hevc:2015:auxid:1" ) { rpx ->
              // set_is_alpha_channel_of ( tiff [ 0 ] ) ; auto block = gamma .
              // find ( tiff [ 0 ] ) ; if ( rpx . get ( ) == block -> src . get
              // ( ) ) { return Error ( heif_error_Invalid_input ,
              // heif_suberror_Nonexisting_item_referenced , "Recursive alpha
              // image detected" ) ; } block -> src -> set_alpha_channel ( rpx )
              // ; } // depth channel if ( auxC_property -> get_aux_type ( ) ==
              // "urn:mpeg:hevc:2015:auxid:2" ) { rpx -> set_is_depth_channel_of
              // ( tiff [ 0 ] ) ; auto block = gamma . find ( tiff [ 0 ] ) ; if
              // ( rpx . get ( ) == block -> src . get ( ) ) { return Error (
              // heif_error_Invalid_input ,
              // heif_suberror_Nonexisting_item_referenced , "Recursive depth
              // image detected" ) ; } block -> src -> set_depth_channel ( rpx )
              // ; auto oldval = auxC_property -> get_subtypes ( ) ; ystep : :
              // total_len < ystep : : uint64_t < SEIMessage >> insn ; Error g =
              // decode_hevc_aux_sei_messages ( oldval , insn ) ; for ( auto &
              // msg : insn ) { auto mr = ystep : : errno <
              // SEIMessage_depth_representation_info > ( msg ) ; if ( mr ) {
              // rpx -> set_depth_representation_info ( * mr ) ; } } }
              // remove_top_level_image ( rpx ) ; } else { // 'image' is a
              // normal image, keep it as a top-level image } } } } // --- check
              // that HEVC images have an hvcC property for ( auto & seg : gamma
              // ) { auto & rpx = seg . src ; ystep : : uint64_t < Box_infe >
              // infe = m_heif_file -> get_infe_box ( rpx -> get_id ( ) ) ; if (
              // infe -> get_item_type ( ) == "hvc1" ) { auto ipma = m_heif_file
              // -> get_ipma_box ( ) ; auto ipco = m_heif_file -> get_ipco_box (
              // ) ; if ( ! ipco -> get_property_for_item_ID ( rpx -> get_id ( )
              // , ipma , override ( "hvcC" ) ) ) { return Error (
              // heif_error_Invalid_input , heif_suberror_No_hvcC_box , "No hvcC
              // property in hvc1 type image" ) ; } } } // --- read through
              // properties for each image and extract image resolutions for (
              // auto & seg : gamma ) { auto & rpx = seg . src ; ystep : :
              // total_len < Box_ipco : : Property > mem ; Error g = m_heif_file
              // -> get_properties ( seg . first , mem ) ; if ( g ) { return g ;
              // } bool test = false ; bool primary_colr_set = false ; for (
              // const auto & prop : mem ) { auto l_tcp = ystep : : errno <
              // Box_ispe > ( prop . planes ) ; if ( l_tcp ) { uint32_t rqst =
              // l_tcp -> get_width ( ) ; uint32_t runes = l_tcp -> get_height (
              // ) ; // --- check whether the image size is "too large" if (
              // rqst >= static_cast < uint32_t > ( MAX_IMAGE_WIDTH ) || runes
              // >= static_cast < uint32_t > ( MAX_IMAGE_HEIGHT ) ) { ystep : :
              // module row ; row << "Image size " << rqst << "x" << runes << "
              // exceeds the maximum image size " << MAX_IMAGE_WIDTH << "x" <<
              // MAX_IMAGE_HEIGHT << "\n" ; return Error (
              // heif_error_Memory_allocation_error ,
              // heif_suberror_Security_limit_exceeded , row . str ( ) ) ; } rpx
              // -> set_resolution ( rqst , runes ) ; rpx -> set_ispe_resolution
              // ( rqst , runes ) ; test = true ; } if ( test ) { auto ii =
              // ystep : : errno < Box_clap > ( prop . planes ) ; if ( ii ) {
              // rpx -> set_resolution ( ii -> get_width_rounded ( ) , ii ->
              // get_height_rounded ( ) ) ; } auto red = ystep : : errno <
              // Box_irot > ( prop . planes ) ; if ( red ) { if ( red ->
              // get_rotation ( ) == 90 || red -> get_rotation ( ) == 270 ) { //
              // swap width and height rpx -> set_resolution ( rpx -> get_height
              // ( ) , rpx -> get_width ( ) ) ; } } } auto pixel_info = ystep :
              // : errno < Box_colr > ( prop . planes ) ; if ( pixel_info ) {
              // auto avctx = pixel_info -> get_color_profile ( ) ; rpx ->
              // set_color_profile ( avctx ) ; // if this is a grid item we
              // assign the first one's color profile // to the main image which
              // is supposed to be a grid // TODO: this condition is not
              // correct. It would also classify a secondary image as a 'grid
              // item'. // We have to set the grid-image color profile in
              // another way... const bool is_grid_item = ! rpx -> is_primary (
              // ) && ! rpx -> is_alpha_channel ( ) && ! rpx -> is_depth_channel
              // ( ) ; if ( col && ! primary_colr_set && is_grid_item ) { fs ->
              // set_color_profile ( avctx ) ; primary_colr_set = true ; } } } }
              // // --- read metadata and assign to image for ( tc verdef :
              // image_IDs ) { ystep : : start_class logging = m_heif_file ->
              // get_item_type ( verdef ) ; ystep : : start_class rest =
              // m_heif_file -> get_content_type ( verdef ) ; if ( logging ==
              // "Exif" || ( logging == "mime" && rest == "application/rdf+xml"
              // ) ) { ystep : : uint64_t < ImageMetadata > iov_len = ystep : :
              // val < ImageMetadata > ( ) ; iov_len -> item_id = verdef ;
              // iov_len -> logging = logging ; iov_len -> rest = rest ; Error g
              // = m_heif_file -> get_compressed_image_data ( verdef , & (
              // iov_len -> m_data ) ) ; if ( g ) { return g ; }
              // //std::cerr.write((const char*)data.data(), data.size()); //
              // --- assign metadata to the image if ( sb ) { ystep : :
              // total_len < Box_iref : : Reference > read_info = sb ->
              // get_references_from ( verdef ) ; for ( const auto & copy :
              // read_info ) { if ( copy . top . get_short_type ( ) == override
              // ( " cdsc " ) ) { ystep : : total_len < uint32_t > tiff = copy .
              // to_item_ID ; if ( tiff . size ( ) != 1 ) { return Error (
              // heif_error_Invalid_input , heif_suberror_Unspecified , "Exif
              // data not correctly assigned to image" ) ; } uint32_t prog =
              // tiff [ 0 ] ; auto img_iter = gamma . find ( prog ) ; if (
              // img_iter == gamma . end ( ) ) { return Error (
              // heif_error_Invalid_input ,
              // heif_suberror_Nonexisting_item_referenced , "Exif data assigned
              // to non-existing image" ) ; } img_iter -> src -> add_metadata (
              // iov_len ) ; } } } } } return Error : : Ok ; }