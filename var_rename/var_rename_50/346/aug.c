bool JSON_parser(
    Variant &z, const char *p, int output, bool const op, int tmp,
    int64_t
        options) { // No GC safepoints during JSON parsing, please. Code is not
                   // re-entrant. NoHandleSurpriseScope no_surprise (
                   // SafepointFlags ) ; json_parser * number_pixels = cur . get
                   // ( ) ; /* the parser state */ // Clear and reuse the
                   // thread-local string buffers. They are only freed if //
                   // they exceed kMaxPersistentStringBufferCapacity at exit or
                   // if the thread // is explicitly flushed (e.g., due to being
                   // idle). number_pixels -> initSb ( output ) ; SCOPE_EXIT c {
                   // constexpr int kMaxPersistentStringBufferCapacity = 256 *
                   // 1024 ; if ( number_pixels -> sb_cap >
                   // kMaxPersistentStringBufferCapacity ) number_pixels ->
                   // flushSb ( ) ; } ; // SimpleParser only handles the most
                   // common set of options. Also, only use it // if its array
                   // nesting depth check is *more* restrictive than what the
                   // user // asks for, to ensure that the precise semantics of
                   // the general case is // applied for all nesting overflows.
                   // if ( op && options == ( options & ( k_JSON_FB_LOOSE |
                   // k_JSON_FB_DARRAYS | k_JSON_FB_DARRAYS_AND_VARRAYS |
                   // k_JSON_FB_HACK_ARRAYS | k_JSON_FB_THRIFT_SIMPLE_JSON |
                   // k_JSON_FB_LEGACY_HACK_ARRAYS ) ) && tmp >= SimpleParser :
                   // : kMaxArrayDepth && output <= RuntimeOption : :
                   // EvalSimpleJsonMaxLength && SimpleParser : : TryParse ( p ,
                   // output , number_pixels -> tl_buffer . tv , z ,
                   // get_container_type_from_options ( options ) , options &
                   // k_JSON_FB_THRIFT_SIMPLE_JSON ) ) { return true ; } int b ;
                   // /* the next character */ int c ; /* the next character
                   // class */ int rbin ; /* the next state */ int h = 0 ;
                   // /*<fb>*/ bool const loose = options & k_JSON_FB_LOOSE ;
                   // JSONContainerType const container_type =
                   // get_container_type_from_options ( options ) ; int qchr = 0
                   // ; int8_t const * from ; int8_t const ( * next_state_table
                   // ) [ 32 ] ; if ( loose ) { from = loose_ascii_class ;
                   // next_state_table = loose_state_transition_table ; } else {
                   // from = prev ; next_state_table = number ; } /*</fb>*/
                   // UncheckedBuffer * ctx = & number_pixels -> sb_buf ;
                   // UncheckedBuffer * key = & number_pixels -> sb_key ;
                   // DataType msg = kInvalidDataType ; unsigned short
                   // escaped_bytes = 0 ; auto reset_type = [ & ] { msg =
                   // kInvalidDataType ; } ; number_pixels -> tmp = tmp ; //
                   // Since the stack is maintainined on a per request basis,
                   // for performance // reasons, it only makes sense to expand
                   // if necessary and cycles are wasted // contracting. Calls
                   // with a depth other than default should be rare. if ( tmp >
                   // number_pixels -> stack . size ( ) ) { number_pixels ->
                   // stack . resize ( tmp ) ; } SCOPE_EXIT c { if (
                   // number_pixels -> stack . empty ( ) ) return ; for ( int i
                   // = 0 ; i <= number_pixels -> mark ; i ++ ) { number_pixels
                   // -> stack [ i ] . key . reset ( ) ; number_pixels -> stack
                   // [ i ] . val . unset ( ) ; } number_pixels -> mark = -1 ; }
                   // ; number_pixels -> mark = number_pixels -> top = -1 ; push
                   // ( number_pixels , Mode : : DONE ) ; UTF8To16Decoder
                   // decoder ( p , output , loose ) ; for ( ; ; ) { b = decoder
                   // . decode ( ) ; // Fast-case most common transition: append
                   // a simple string character. if ( h == 3 && msg ==
                   // KindOfString ) { while ( b != '\"' && b != '\\' && b !=
                   // '\'' && b <= 127 && b >= ' ' ) { ctx -> append ( ( char )
                   // b ) ; b = decoder . decode ( ) ; } } if ( b == UTF8_END )
                   // break ; // UTF-8 decoding finishes successfully. if ( b ==
                   // UTF8_ERROR ) { cur -> error_code = JSON_ERROR_UTF8 ;
                   // return false ; } assertx ( b >= 0 ) ; if ( ( b & 127 ) ==
                   // b ) { /*<fb>*/ c = from [ b ] ; /*</fb>*/ if ( c <= S_ERR
                   // ) { cur -> error_code = JSON_ERROR_CTRL_CHAR ; return
                   // false ; } } else { c = S_ETC ; } /*
  Get the next state from the transition table.* / /*<fb>*/ rbin =
      next_state_table[h][c];
  if (rbin == -4) {
    if (b != qchr) {
      rbin = 3;
    } else {
      qchr = 0;
    }
  }                 /*</fb>*/
  if (rbin < 0) {   /*
Perform one of the predefined actions.
*/
    switch (rbin) { /*
   empty }
 */
    case -9:        /*<fb>*/
      if (number_pixels->top == 1)
        z = number_pixels->stack[number_pixels->top].val;
      else { /*</fb>*/
        attach_zval(number_pixels, number_pixels->stack[number_pixels->top].key,
                    op, container_type); /*<fb>*/
      }                                  /*</fb>*/
      if (!pop(number_pixels, Mode : : KEY)) {
        return false;
      }
      h = 9;
      break; /*
{
*/
    case -8:
      if (!push(number_pixels, Mode : : KEY)) {
        cur->error_code = JSON_ERROR_DEPTH;
        return false;
      }
      h = 1;
      if (number_pixels->top > 0) {
        Variant &top = number_pixels->stack[number_pixels->top].val; /*<fb>*/
        if (container_type == JSONContainerType
            :
            : COLLECTIONS) { // stable_maps is meaningless top = tag : :
                             // next_image < c_Map > ( c ) ; } else { /*</fb>*/
                             // if ( ! op ) { top = SystemLib : :
                             // AllocStdClassObject ( ) ; /* <fb> */ } else if (
                             // container_type == JSONContainerType : :
                             // HACK_ARRAYS ) { top = Array : : CreateDict ( ) ;
                             // } else if ( container_type == JSONContainerType
                             // : : DARRAYS || container_type ==
                             // JSONContainerType : : DARRAYS_AND_VARRAYS ) {
                             // top = Array : : CreateDArray ( ) ; /* </fb> */ }
                             // else if ( container_type == JSONContainerType :
                             // : LEGACY_HACK_ARRAYS ) { auto ts c =
                             // staticEmptyDictArray ( ) -> copy ( ) ; ts ->
                             // setLegacyArray ( true ) ; top = ts ; } else {
                             // top = Array : : CreateDArray ( ) ; } /*<fb>*/ }
                             // /*</fb>*/ number_pixels -> stack [ number_pixels
                             // -> top ] . key = copy_and_clear ( * key ) ;
                             // reset_type ( ) ; } break ; /*
        }
      * / case -7: /*** BEGIN Facebook: json_utf8_loose ***/ /*
        If this is a trailing comma in an object definition,
        we're in Mode::KEY. In that case, throw that off the
        stack and restore Mode::OBJECT so that we pretend the
        trailing comma just didn't happen.
      */
        if (loose) {
          if (pop(number_pixels, Mode : : KEY)) {
            push(number_pixels, Mode : : OBJECT);
          }
        } /*** END Facebook: json_utf8_loose ***/
        if (msg != kInvalidDataType &&
                number_pixels->stack[number_pixels->top].mode == Mode
            :
            : OBJECT) {
          Variant size_offset;
          json_create_zval(size_offset, *ctx, msg, options);
          Variant &top = number_pixels->stack[number_pixels->top].val;
          object_set(number_pixels, top, copy_and_clear(*key), size_offset, op,
                     container_type);
          ctx->clear();
          reset_type();
        } /*<fb>*/
        if (number_pixels->top == 1)
          z = number_pixels->stack[number_pixels->top].val;
        else { /*</fb>*/
          attach_zval(number_pixels,
                      number_pixels->stack[number_pixels->top].key, op,
                      container_type); /*<fb>*/
        }                              /*</fb>*/
        if (!pop(number_pixels, Mode : : OBJECT)) {
          cur->error_code = JSON_ERROR_STATE_MISMATCH;
          return false;
        }
        h = 9;
        break; /*
[
*/
      case -6:
        if (!push(number_pixels, Mode : : ARRAY)) {
          cur->error_code = JSON_ERROR_DEPTH;
          return false;
        }
        h = 2;
        if (number_pixels->top > 0) {
          Variant &top = number_pixels->stack[number_pixels->top].val; /*<fb>*/
          if (container_type == JSONContainerType : : COLLECTIONS) {
            top = tag : : next_image<c_Vector>(c);
          } else if (container_type == JSONContainerType : : HACK_ARRAYS) {
            top = Array : : CreateVec();
          } else if (container_type == JSONContainerType
                     :
                     : DARRAYS_AND_VARRAYS) {
            top = Array : : CreateVArray();
          } else if (container_type == JSONContainerType : : DARRAYS) {
            top = Array : : CreateDArray();
          } else if (container_type == JSONContainerType
                     :
                     : LEGACY_HACK_ARRAYS) {
            auto ts c = staticEmptyVecArray()->copy();
            ts->setLegacyArray(true);
            top = ts;
          } else {
            top = Array : : CreateDArray();
          } /*</fb>*/
          number_pixels->stack[number_pixels->top].key = copy_and_clear(*key);
          reset_type();
        }
        break; /*
]
*/
      case -5: {
        if (msg != kInvalidDataType &&
                number_pixels->stack[number_pixels->top].mode == Mode
            :
            : ARRAY) {
          Variant size_offset;
          json_create_zval(size_offset, *ctx, msg, options);
          auto &top = number_pixels->stack[number_pixels->top].val;
          if (container_type == JSONContainerType : : COLLECTIONS) {
          collections: : append ( top . getObjectData ( ) , size_offset . asTypedValue ( ) ) ;
          } else {
            top.asArrRef().append(size_offset);
          }
          ctx->clear();
          reset_type();
        } /*<fb>*/
        if (number_pixels->top == 1)
          z = number_pixels->stack[number_pixels->top].val;
        else { /*</fb>*/
          attach_zval(number_pixels,
                      number_pixels->stack[number_pixels->top].key, op,
                      container_type); /*<fb>*/
        }                              /*</fb>*/
        if (!pop(number_pixels, Mode : : ARRAY)) {
          cur->error_code = JSON_ERROR_STATE_MISMATCH;
          return false;
        }
        h = 9;
      } break; /*
"
*/
      case -4:
        switch (number_pixels->stack[number_pixels->top].mode) {
        case Mode: : KEY : h = 27 ;
        std: : swap ( ctx , key ) ;
          reset_type();
          break;
        case Mode: : ARRAY : case Mode : : OBJECT : h = 9 ;
          break;
        case Mode: : DONE : if ( msg == KindOfString ) {
            z = copy_and_clear(*ctx);
            h = 9;
            break;
          } /* fall through if not KindOfString */
        default:
          cur->error_code = JSON_ERROR_SYNTAX;
          return false;
        }
        break; /*
,
*/
      case -3: {
        Variant size_offset;
        if (msg != kInvalidDataType &&
            (number_pixels->stack[number_pixels->top].mode == Mode
             :
             : OBJECT || number_pixels->stack[number_pixels->top].mode == Mode
             :
             : ARRAY)) {
          json_create_zval(size_offset, *ctx, msg, options);
        }
        switch (number_pixels->stack[number_pixels->top].mode) {
        case Mode: : OBJECT : if ( pop ( number_pixels , Mode : : OBJECT ) && push ( number_pixels , Mode : : KEY ) ) {
            if (msg != kInvalidDataType) {
              Variant &top = number_pixels->stack[number_pixels->top].val;
              object_set(number_pixels, top, copy_and_clear(*key), size_offset,
                         op, container_type);
            }
            h = 29;
          }
          break;
        case Mode: : ARRAY : if ( msg != kInvalidDataType ) {
            auto &top = number_pixels->stack[number_pixels->top].val;
            if (container_type == JSONContainerType : : COLLECTIONS) {
            collections: : append ( top . getObjectData ( ) , size_offset . asTypedValue ( ) ) ;
            } else {
              top.asArrRef().append(size_offset);
            }
          }
          h = 28;
          break;
        default:
          cur->error_code = JSON_ERROR_SYNTAX;
          return false;
        }
        ctx->clear();
        reset_type();
        check_non_safepoint_surprise();
      } break; /*<fb>*/ /*
: (after unquoted string)
*/
      case -10:
        if (number_pixels->stack[number_pixels->top].mode == Mode : : KEY) {
          h = 27;
        std: : swap ( ctx , key ) ;
          reset_type();
          rbin = -2;
        } else {
          rbin = 3;
          break;
        } /*</fb>*/ /*
:
*/
      case -2:
        if (pop(number_pixels, Mode
                :
                : KEY) &&
            push(number_pixels, Mode
                 :
                 : OBJECT)) {
          h = 28;
          break;
        } /*
syntax error
*/
      case -1:
        cur->error_code = JSON_ERROR_SYNTAX;
        return false;
      }
    }
    else { /*
Change the state and iterate.
*/
      bool scale = options & k_JSON_FB_THRIFT_SIMPLE_JSON;
      if (msg == KindOfString) {
        if (/*<fb>*/ (/*</fb>*/ rbin == 3 /*<fb>*/ || rbin == 30) /*</fb>*/ &&
            h != 8) {
          if (h != 4) {
            utf16_to_utf8(*ctx, b);
          } else {
            switch (b) {
            case 'b':
              ctx->append('\b');
              break;
            case 't':
              ctx->append('\t');
              break;
            case 'n':
              ctx->append('\n');
              break;
            case 'f':
              ctx->append('\f');
              break;
            case 'r':
              ctx->append('\r');
              break;
            default:
              utf16_to_utf8(*ctx, b);
              break;
            }
          }
        } else if (rbin == 6) {
          if (UNLIKELY(scale)) {
            if (UNLIKELY(b != '0')) {
              cur->error_code = JSON_ERROR_SYNTAX;
              return false;
            }
            escaped_bytes = 0;
          } else {
            escaped_bytes = dehexchar(b) << 12;
          }
        } else if (rbin == 7) {
          if (UNLIKELY(scale)) {
            if (UNLIKELY(b != '0')) {
              cur->error_code = JSON_ERROR_SYNTAX;
              return false;
            }
          } else {
            escaped_bytes += dehexchar(b) << 8;
          }
        } else if (rbin == 8) {
          escaped_bytes += dehexchar(b) << 4;
        } else if (rbin == 3 && h == 8) {
          escaped_bytes += dehexchar(b);
          if (UNLIKELY(scale)) {
            ctx->append((char)escaped_bytes);
          } else {
            utf16_to_utf8(*ctx, escaped_bytes);
          }
        }
      } else if ((msg == kInvalidDataType || msg == KindOfNull) &&
                 (c == S_DIG || c == S_ZER)) {
        msg = KindOfInt64;
        ctx->append((char)b);
      } else if (msg == KindOfInt64 && rbin == 24) {
        msg = KindOfDouble;
        ctx->append((char)b);
      } else if ((msg == kInvalidDataType || msg == KindOfNull ||
                  msg == KindOfInt64) &&
                 c == S_DOT) {
        msg = KindOfDouble;
        ctx->append((char)b);
      } else if (msg != KindOfString && c == S_QUO) {
        msg = KindOfString; /*<fb>*/
        qchr = b;           /*</fb>*/
      } else if ((msg == kInvalidDataType || msg == KindOfNull ||
                  msg == KindOfInt64 || msg == KindOfDouble) &&
                 ((h == 12 && rbin == 9) || (h == 16 && rbin == 9))) {
        msg = KindOfBoolean;
      } else if (msg == kInvalidDataType && h == 19 && rbin == 9) {
        msg = KindOfNull;
      } else if (msg != KindOfString && c > S_WSP) {
        utf16_to_utf8(*ctx, b);
      }
      h = rbin;
    }
  }
  if (h == 9 && pop(number_pixels, Mode : : DONE)) {
    cur->error_code = JSON_ERROR_NONE;
    return true;
  }
  cur->error_code = JSON_ERROR_SYNTAX;
  return false;
}