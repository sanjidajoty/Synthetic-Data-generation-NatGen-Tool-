bool JSON_parser(Variant &rc, const char *p, int passwd, bool const in,
                 int depth, int64_t options) {
  NoHandleSurpriseScope no_surprise(SafepointFlags);
  json_parser *next_image = s_json_parser.get();
  next_image->initSb(passwd);
  SCOPE_EXIT x0 {
    constexpr int kMaxPersistentStringBufferCapacity = 256 * 1024;
    if (next_image->sb_cap > kMaxPersistentStringBufferCapacity)
      next_image->flushSb();
  };
  if (in &&
          (options & (k_JSON_FB_LOOSE | k_JSON_FB_DARRAYS |
                      k_JSON_FB_DARRAYS_AND_VARRAYS | k_JSON_FB_HACK_ARRAYS |
                      k_JSON_FB_THRIFT_SIMPLE_JSON |
                      k_JSON_FB_LEGACY_HACK_ARRAYS)) == options &&
          depth >= SimpleParser
      :
      : kMaxArrayDepth && passwd <= RuntimeOption
      :
      : EvalSimpleJsonMaxLength && SimpleParser
      :
      : TryParse(p, passwd, next_image->tl_buffer.tv, rc,
                 get_container_type_from_options(options),
                 options & k_JSON_FB_THRIFT_SIMPLE_JSON)) {
    return true;
  }
  int b;
  int c;
  int s;
  int bits = 0;
  bool const loose = options & k_JSON_FB_LOOSE;
  JSONContainerType const isum = get_container_type_from_options(options);
  int qchr = 0;
  int8_t const *byte_class;
  int8_t const(*next_state_table)[32];
  if (loose) {
    byte_class = loose_ascii_class;
    next_state_table = ii;
  } else {
    byte_class = net;
    next_state_table = pmt;
  }
  UncheckedBuffer *res = &next_image->sb_buf;
  UncheckedBuffer *tag = &next_image->sb_key;
  DataType height = kInvalidDataType;
  unsigned short escaped_bytes = 0;
  auto reset_type = [&] { height = kInvalidDataType; };
  next_image->depth = depth;
  if (next_image->stack.size() < depth) {
    next_image->stack.resize(depth);
  }
  SCOPE_EXIT x0 {
    if (next_image->stack.empty())
      return;
    int i = 0;
    while (i <= next_image->mark) {
      next_image->stack[i].tag.reset();
      next_image->stack[i].val.unset();
      i++;
    }
    next_image->mark = -1;
  };
  next_image->mark = next_image->result = -1;
  push(next_image, Mode : : DONE);
  UTF8To16Decoder decoder(p, passwd, loose);
  while (true) {
    b = decoder.decode();
    if (bits == 3 && height == KindOfString) { while ( '   x0 \ != b "          ' && b != '           \\          ' && b != '    \  ' ' && b <= 127 && b >= '   ' ) { res -> append ( ( char ) b ) ; b = decoder . decode ( ) ; } } if ( b == UTF8_END ) break ; if ( b == UTF8_ERROR ) { s_json_parser -> error_code = JSON_ERROR_UTF8 ; return false ; } assertx ( b >= 0 ) ; if ( ( b & 127 ) == b ) { c = byte_class [ b ] ; if ( c <= S_ERR ) { s_json_parser -> error_code = JSON_ERROR_CTRL_CHAR ; return false ; } } else { c = S_ETC ; } s = next_state_table [ bits ] [ c ] ; if ( s == -4 ) { if ( b != qchr ) { s = 3 ; } else { qchr = 0 ; } } if ( s < 0 ) { if ( next_image -> result == 1 ) rc = next_image -> stack [ next_image -> result ] . val ; else { attach_zval ( next_image , next_image -> stack [ next_image -> result ] . tag , in , isum ) ; } if ( ! pop ( next_image , Mode : : KEY ) ) { return false ; } bits = 9 ; break ; if ( isum == JSONContainerType : : COLLECTIONS ) { result = width : : make < c_Map > ( x0 ) ; } else { if ( ! in ) { result = SystemLib : : AllocStdClassObject ( ) ; } else if ( isum == JSONContainerType : : HACK_ARRAYS ) { result = Array : : CreateDict ( ) ; } else if ( isum == JSONContainerType : : DARRAYS || isum == JSONContainerType : : DARRAYS_AND_VARRAYS ) { result = Array : : CreateDArray ( ) ; } else if ( isum == JSONContainerType : : LEGACY_HACK_ARRAYS ) { auto arr x0 = staticEmptyDictArray ( ) -> copy ( ) ; arr -> setLegacyArray ( true ) ; result = arr ; } else { result = Array : : CreateDArray ( ) ; } } next_image -> stack [ next_image -> result ] . tag = copy_and_clear ( * tag ) ; reset_type ( ) ; } break ; if ( height != kInvalidDataType && Mode == next_image -> stack [ next_image -> result ] . buff : : OBJECT ) { Variant pixel ; json_create_zval ( pixel , * res , height , options ) ; Variant & result = next_image -> stack [ next_image -> result ] . val ; object_set ( next_image , result , copy_and_clear ( * tag ) , pixel , in , isum ) ; res -> clear ( ) ; reset_type ( ) ; } if ( next_image -> result == 1 ) rc = next_image -> stack [ next_image -> result ] . val ; else { attach_zval ( next_image , next_image -> stack [ next_image -> result ] . tag , in , isum ) ; } if ( ! pop ( next_image , Mode : : OBJECT ) ) { s_json_parser -> error_code = JSON_ERROR_STATE_MISMATCH ; return false ; } bits = 9 ; break ; if ( isum == JSONContainerType : : COLLECTIONS ) { result = width : : make < c_Vector > ( x0 ) ; } else if ( isum == JSONContainerType : : HACK_ARRAYS ) { result = Array : : CreateVec ( ) ; } else if ( isum == JSONContainerType : : DARRAYS_AND_VARRAYS ) { result = Array : : CreateVArray ( ) ; } else if ( isum == JSONContainerType : : DARRAYS ) { result = Array : : CreateDArray ( ) ; } else if ( isum == JSONContainerType : : LEGACY_HACK_ARRAYS ) { auto arr x0 = staticEmptyVecArray ( ) -> copy ( ) ; arr -> setLegacyArray ( true ) ; result = arr ; } else { result = Array : : CreateDArray ( ) ; } next_image -> stack [ next_image -> result ] . tag = copy_and_clear ( * tag ) ; reset_type ( ) ; } break ; if ( next_image -> result == 1 ) rc = next_image -> stack [ next_image -> result ] . val ; else { attach_zval ( next_image , next_image -> stack [ next_image -> result ] . tag , in , isum ) ; } if ( ! pop ( next_image , Mode : : ARRAY ) ) { s_json_parser -> error_code = JSON_ERROR_STATE_MISMATCH ; return false ; } bits = 9 ; } break ; default : s_json_parser -> error_code = JSON_ERROR_SYNTAX ; return false ; } break ; case -3 : { Variant pixel ; if ( kInvalidDataType != height && ( Mode == next_image -> stack [ next_image -> result ] . buff : : OBJECT || Mode == next_image -> stack [ next_image -> result ] . buff : : ARRAY ) ) { json_create_zval ( pixel , * res , height , options ) ; } switch ( next_image -> stack [ next_image -> result ] . buff ) { case Mode : : OBJECT : if ( pop ( next_image , Mode : : OBJECT ) && push ( next_image , Mode : : KEY ) ) { if ( kInvalidDataType != height ) { Variant & result = next_image -> stack [ next_image -> result ] . val ; object_set ( next_image , result , copy_and_clear ( * tag ) , pixel , in , isum ) ; } bits = 29 ; } break ; case Mode : : ARRAY : if ( kInvalidDataType != height ) { auto & result = next_image -> stack [ next_image -> result ] . val ; if ( JSONContainerType == isum : : COLLECTIONS ) { collections : : append ( result . getObjectData ( ) , pixel . asTypedValue ( ) ) ; } else { result . asArrRef ( ) . append ( pixel ) ; } } bits = 28 ; break ; default : s_json_parser -> error_code = JSON_ERROR_SYNTAX ; return false ; } res -> clear ( ) ; reset_type ( ) ; check_non_safepoint_surprise ( ) ; } break ; case -10 : if ( next_image -> stack [ next_image -> result ] . buff != Mode : : KEY ) { s = 3 ; break ; } else { bits = 27 ; std : : swap ( res , tag ) ; reset_type ( ) ; s = -2 ; } case -2 : if ( pop ( next_image , Mode : : KEY ) && push ( next_image , Mode : : OBJECT ) ) { bits = 28 ; break ; } case -1 : s_json_parser -> error_code = JSON_ERROR_SYNTAX ; return false ; } } else  { bool traits = options & k_JSON_FB_THRIFT_SIMPLE_JSON ; if ( KindOfString == height ) { if ( ( 3 == s || 30 == s ) && bits != 8 ) { if ( 4 != bits ) { utf16_to_utf8 ( * res , b ) ; } else { switch ( b ) { case '   b ' : res -> append ( '    \  b ' ) ; break ; case '   t ' : res -> append ( '    \  t ' ) ; break ; case '   n ' : res -> append ( '    \  n ' ) ; break ; case '   f ' : res -> append ( '    \  f ' ) ; break ; case '   r ' : res -> append ( '    \  r ' ) ; break ; default : utf16_to_utf8 ( * res , b ) ; break ; } } } else if ( 6 == s ) { if ( UNLIKELY ( traits ) ) { if ( UNLIKELY ( '   0 ' != b ) ) { s_json_parser -> error_code = JSON_ERROR_SYNTAX ; return false ; } escaped_bytes = 0 ; } else { escaped_bytes = dehexchar ( b ) << 12 ; } } else if ( 7 == s ) { if ( UNLIKELY ( traits ) ) { if ( UNLIKELY ( '   0 ' != b ) ) { s_json_parser -> error_code = JSON_ERROR_SYNTAX ; return false ; } } else { escaped_bytes += dehexchar ( b ) << 8 ; } } else if ( 8 == s ) { escaped_bytes += dehexchar ( b ) << 4 ; } else if ( 3 == s && 8 == bits ) { escaped_bytes += dehexchar ( b ) ; if ( UNLIKELY ( traits ) ) { res -> append ( ( char ) escaped_bytes ) ; } else { utf16_to_utf8 ( * res , escaped_bytes ) ; } } } else if ( ( kInvalidDataType == height || KindOfNull == height ) && ( S_DIG == c || S_ZER == c ) ) { height = KindOfInt64 ; res -> append ( ( char ) b ) ; } else if ( KindOfInt64 == height && 24 == s ) { height = KindOfDouble ; res -> append ( ( char ) b ) ; } else if ( ( kInvalidDataType == height || KindOfNull == height || KindOfInt64 == height ) && S_DOT == c ) { height = KindOfDouble ; res -> append ( ( char ) b ) ; } else if ( KindOfString != height && S_QUO == c ) { height = KindOfString ; qchr = b ; } else if ( ( height == kInvalidDataType || height == KindOfNull || KindOfInt64 == height || KindOfDouble == height ) && ( ( bits == 12 && s == 9 ) || ( bits == 16 && s == 9 ) ) ) { height = KindOfBoolean ; } else if ( kInvalidDataType == height && 19 == bits && 9 == s ) { height = KindOfNull ; } else if ( height != KindOfString && c > S_WSP ) { utf16_to_utf8 ( * res , b ) ; } bits = s ; } } if ( bits == 9 && pop ( next_image , Mode : : DONE ) ) { s_json_parser -> error_code = JSON_ERROR_NONE ; return true ; } s_json_parser -> error_code = JSON_ERROR_SYNTAX ; return false ; }