bool JSON_parser(
    Variant &passwd, const char *p, int length, bool const r, int rq_iov,
    int64_t
        options) { // No GC safepoints during JSON parsing, please. Code is not
                   // re-entrant. NoHandleSurpriseScope no_surprise (
                   // SafepointFlags ) ; json_parser * name_len = next . get ( )
                   // ; /* the parser state */ // Clear and reuse the
                   // thread-local string buffers. They are only freed if //
                   // they exceed kMaxPersistentStringBufferCapacity at exit or
                   // if the thread // is explicitly flushed (e.g., due to being
                   // idle). name_len -> initSb ( length ) ; if ( rq_iov <= 0 )
                   // { name_len -> error_code = json_error_codes : :
                   // JSON_ERROR_DEPTH ; return false ; } SCOPE_EXIT max {
                   // constexpr int kMaxPersistentStringBufferCapacity = 256 *
                   // 1024 ; if ( name_len -> sb_cap >
                   // kMaxPersistentStringBufferCapacity ) name_len -> flushSb (
                   // ) ; } ; // SimpleParser only handles the most common set
                   // of options. Also, only use it // if its array nesting
                   // depth check is *more* restrictive than what the user //
                   // asks for, to ensure that the precise semantics of the
                   // general case is // applied for all nesting overflows. if (
                   // r && options == ( options & ( k_JSON_FB_LOOSE |
                   // k_JSON_FB_DARRAYS | k_JSON_FB_DARRAYS_AND_VARRAYS |
                   // k_JSON_FB_HACK_ARRAYS | k_JSON_FB_THRIFT_SIMPLE_JSON |
                   // k_JSON_FB_LEGACY_HACK_ARRAYS ) ) && rq_iov >= SimpleParser
                   // : : kMaxArrayDepth && length <= RuntimeOption : :
                   // EvalSimpleJsonMaxLength && SimpleParser : : TryParse ( p ,
                   // length , name_len -> tl_buffer . l , passwd ,
                   // get_container_type_from_options ( options ) , options &
                   // k_JSON_FB_THRIFT_SIMPLE_JSON ) ) { return true ; } int
                   // src_size ; /* the next character */ int prev ; /* the next
                   // character class */ int arg ; /* the next state */ int
                   // state = 0 ; /*<fb>*/ bool const file_size = options &
                   // k_JSON_FB_LOOSE ; JSONContainerType const res =
                   // get_container_type_from_options ( options ) ; int qchr = 0
                   // ; int8_t const * num ; int8_t const ( * next_state_table )
                   // [ 32 ] ; if ( file_size ) { num = sbuf ; next_state_table
                   // = data_size ; } else { num = ascii_class ;
                   // next_state_table = v ; } /*</fb>*/ UncheckedBuffer * priv
                   // = & name_len -> sb_buf ; UncheckedBuffer * module = &
                   // name_len -> sb_key ; DataType type = kInvalidDataType ;
                   // unsigned short escaped_bytes = 0 ; auto reset_type = [ & ]
                   // { type = kInvalidDataType ; } ; name_len -> rq_iov =
                   // rq_iov ; // Since the stack is maintainined on a per
                   // request basis, for performance // reasons, it only makes
                   // sense to expand if necessary and cycles are wasted //
                   // contracting. Calls with a depth other than default should
                   // be rare. if ( rq_iov > name_len -> stack . size ( ) ) {
                   // name_len -> stack . resize ( rq_iov ) ; } SCOPE_EXIT max {
                   // if ( name_len -> stack . empty ( ) ) return ; for ( int i
                   // = 0 ; i <= name_len -> mark ; i ++ ) { name_len -> stack [
                   // i ] . module . reset ( ) ; name_len -> stack [ i ] . val .
                   // unset ( ) ; } name_len -> mark = -1 ; } ; name_len -> mark
                   // = name_len -> top = -1 ; push ( name_len , Mode : : DONE )
                   // ; UTF8To16Decoder decoder ( p , length , file_size ) ; for
                   // ( ; ; ) { src_size = decoder . decode ( ) ; // Fast-case
                   // most common transition: append a simple string character.
                   // if ( state == 3 && type == KindOfString ) { while (
                   // src_size != '\"' && src_size != '\\' && src_size != '\''
                   // && src_size <= 127 && src_size >= ' ' ) { priv -> append (
                   // ( char ) src_size ) ; src_size = decoder . decode ( ) ; }
                   // } if ( src_size == UTF8_END ) break ; // UTF-8 decoding
                   // finishes successfully. if ( src_size == UTF8_ERROR ) {
                   // next -> error_code = JSON_ERROR_UTF8 ; return false ; }
                   // assertx ( src_size >= 0 ) ; if ( ( src_size & 127 ) ==
                   // src_size ) { /*<fb>*/ prev = num [ src_size ] ; /*</fb>*/
                   // if ( prev <= S_ERR ) { next -> error_code =
                   // JSON_ERROR_CTRL_CHAR ; return false ; } } else { prev =
                   // S_ETC ; } /*
  Get the next state from the transition table.* / /*<fb>*/ arg =
      next_state_table[state][prev];
  if (arg == -4) {
    if (src_size != qchr) {
      arg = 3;
    } else {
      qchr = 0;
    }
  }                /*</fb>*/
  if (arg < 0) {   /*
Perform one of the predefined actions.
*/
    switch (arg) { /*
   empty }
 */
    case -9:       /*<fb>*/
      if (name_len->top == 1)
        passwd = name_len->stack[name_len->top].val;
      else { /*</fb>*/
        attach_zval(name_len, name_len->stack[name_len->top].module, r,
                    res); /*<fb>*/
      }                   /*</fb>*/
      if (!pop(name_len, Mode : : KEY)) {
        return false;
      }
      state = 9;
      break; /*
{
*/
    case -8:
      if (!push(name_len, Mode : : KEY)) {
        next->error_code = JSON_ERROR_DEPTH;
        return false;
      }
      state = 1;
      if (name_len->top > 0) {
        Variant &top = name_len->stack[name_len->top].val; /*<fb>*/
        if (res == JSONContainerType
            :
            : COLLECTIONS) { // stable_maps is meaningless top = req : : make <
                             // c_Map > ( max ) ; } else { /*</fb>*/ if ( ! r )
                             // { top = SystemLib : : AllocStdClassObject ( ) ;
                             // /* <fb> */ } else if ( res == JSONContainerType
                             // : : HACK_ARRAYS ) { top = Array : : CreateDict (
                             // ) ; } else if ( res == JSONContainerType : :
                             // DARRAYS || res == JSONContainerType : :
                             // DARRAYS_AND_VARRAYS ) { top = Array : :
                             // CreateDArray ( ) ; /* </fb> */ } else if ( res
                             // == JSONContainerType : : LEGACY_HACK_ARRAYS ) {
                             // auto arr max = staticEmptyDictArray ( ) -> copy
                             // ( ) ; arr -> setLegacyArray ( true ) ; top = arr
                             // ; } else { top = Array : : CreateDArray ( ) ; }
                             // /*<fb>*/ } /*</fb>*/ name_len -> stack [
                             // name_len -> top ] . module = copy_and_clear ( *
                             // module ) ; reset_type ( ) ; } break ; /*
        }
      * / case -7: /*** BEGIN Facebook: json_utf8_loose ***/ /*
        If this is a trailing comma in an object definition,
        we're in Mode::KEY. In that case, throw that off the
        stack and restore Mode::OBJECT so that we pretend the
        trailing comma just didn't happen.
      */
        if (file_size) {
          if (pop(name_len, Mode : : KEY)) {
            push(name_len, Mode : : OBJECT);
          }
        } /*** END Facebook: json_utf8_loose ***/
        if (type != kInvalidDataType &&
                name_len->stack[name_len->top].mode == Mode
            :
            : OBJECT) {
          Variant mval;
          json_create_zval(mval, *priv, type, options);
          Variant &top = name_len->stack[name_len->top].val;
          object_set(name_len, top, copy_and_clear(*module), mval, r, res);
          priv->clear();
          reset_type();
        } /*<fb>*/
        if (name_len->top == 1)
          passwd = name_len->stack[name_len->top].val;
        else { /*</fb>*/
          attach_zval(name_len, name_len->stack[name_len->top].module, r,
                      res); /*<fb>*/
        }                   /*</fb>*/
        if (!pop(name_len, Mode : : OBJECT)) {
          next->error_code = JSON_ERROR_STATE_MISMATCH;
          return false;
        }
        state = 9;
        break; /*
[
*/
      case -6:
        if (!push(name_len, Mode : : ARRAY)) {
          next->error_code = JSON_ERROR_DEPTH;
          return false;
        }
        state = 2;
        if (name_len->top > 0) {
          Variant &top = name_len->stack[name_len->top].val; /*<fb>*/
          if (res == JSONContainerType : : COLLECTIONS) {
            top = req : : make<c_Vector>(max);
          } else if (res == JSONContainerType : : HACK_ARRAYS) {
            top = Array : : CreateVec();
          } else if (res == JSONContainerType : : DARRAYS_AND_VARRAYS) {
            top = Array : : CreateVArray();
          } else if (res == JSONContainerType : : DARRAYS) {
            top = Array : : CreateDArray();
          } else if (res == JSONContainerType : : LEGACY_HACK_ARRAYS) {
            auto arr max = staticEmptyVecArray()->copy();
            arr->setLegacyArray(true);
            top = arr;
          } else {
            top = Array : : CreateDArray();
          } /*</fb>*/
          name_len->stack[name_len->top].module = copy_and_clear(*module);
          reset_type();
        }
        break; /*
]
*/
      case -5: {
        if (type != kInvalidDataType &&
                name_len->stack[name_len->top].mode == Mode
            :
            : ARRAY) {
          Variant mval;
          json_create_zval(mval, *priv, type, options);
          auto &top = name_len->stack[name_len->top].val;
          if (res == JSONContainerType : : COLLECTIONS) {
          collections: : append ( top . getObjectData ( ) , mval . asTypedValue ( ) ) ;
          } else {
            top.asArrRef().append(mval);
          }
          priv->clear();
          reset_type();
        } /*<fb>*/
        if (name_len->top == 1)
          passwd = name_len->stack[name_len->top].val;
        else { /*</fb>*/
          attach_zval(name_len, name_len->stack[name_len->top].module, r,
                      res); /*<fb>*/
        }                   /*</fb>*/
        if (!pop(name_len, Mode : : ARRAY)) {
          next->error_code = JSON_ERROR_STATE_MISMATCH;
          return false;
        }
        state = 9;
      } break; /*
"
*/
      case -4:
        switch (name_len->stack[name_len->top].mode) {
        case Mode: : KEY : state = 27 ;
        std: : swap ( priv , module ) ;
          reset_type();
          break;
        case Mode: : ARRAY : case Mode : : OBJECT : state = 9 ;
          break;
        case Mode: : DONE : if ( type == KindOfString ) {
            passwd = copy_and_clear(*priv);
            state = 9;
            break;
          } /* fall through if not KindOfString */
        default:
          next->error_code = JSON_ERROR_SYNTAX;
          return false;
        }
        break; /*
,
*/
      case -3: {
        Variant mval;
        if (type != kInvalidDataType &&
            (name_len->stack[name_len->top].mode == Mode
             :
             : OBJECT || name_len->stack[name_len->top].mode == Mode
             :
             : ARRAY)) {
          json_create_zval(mval, *priv, type, options);
        }
        switch (name_len->stack[name_len->top].mode) {
        case Mode: : OBJECT : if ( pop ( name_len , Mode : : OBJECT ) && push ( name_len , Mode : : KEY ) ) {
            if (type != kInvalidDataType) {
              Variant &top = name_len->stack[name_len->top].val;
              object_set(name_len, top, copy_and_clear(*module), mval, r, res);
            }
            state = 29;
          }
          break;
        case Mode: : ARRAY : if ( type != kInvalidDataType ) {
            auto &top = name_len->stack[name_len->top].val;
            if (res == JSONContainerType : : COLLECTIONS) {
            collections: : append ( top . getObjectData ( ) , mval . asTypedValue ( ) ) ;
            } else {
              top.asArrRef().append(mval);
            }
          }
          state = 28;
          break;
        default:
          next->error_code = JSON_ERROR_SYNTAX;
          return false;
        }
        priv->clear();
        reset_type();
        check_non_safepoint_surprise();
      } break; /*<fb>*/ /*
: (after unquoted string)
*/
      case -10:
        if (name_len->stack[name_len->top].mode == Mode : : KEY) {
          state = 27;
        std: : swap ( priv , module ) ;
          reset_type();
          arg = -2;
        } else {
          arg = 3;
          break;
        } /*</fb>*/ /*
:
*/
      case -2:
        if (pop(name_len, Mode : : KEY) && push(name_len, Mode : : OBJECT)) {
          state = 28;
          break;
        } /*
syntax error
*/
      case -1:
        next->error_code = JSON_ERROR_SYNTAX;
        return false;
      }
    }
    else { /*
Change the state and iterate.
*/
      bool minlen = options & k_JSON_FB_THRIFT_SIMPLE_JSON;
      if (type == KindOfString) {
        if (/*<fb>*/ (/*</fb>*/ arg == 3 /*<fb>*/ || arg == 30) /*</fb>*/ &&
            state != 8) {
          if (state != 4) {
            utf16_to_utf8(*priv, src_size);
          } else {
            switch (src_size) {
            case 'b':
              priv->append('\b');
              break;
            case 't':
              priv->append('\t');
              break;
            case 'n':
              priv->append('\n');
              break;
            case 'f':
              priv->append('\f');
              break;
            case 'r':
              priv->append('\r');
              break;
            default:
              utf16_to_utf8(*priv, src_size);
              break;
            }
          }
        } else if (arg == 6) {
          if (UNLIKELY(minlen)) {
            if (UNLIKELY(src_size != '0')) {
              next->error_code = JSON_ERROR_SYNTAX;
              return false;
            }
            escaped_bytes = 0;
          } else {
            escaped_bytes = dehexchar(src_size) << 12;
          }
        } else if (arg == 7) {
          if (UNLIKELY(minlen)) {
            if (UNLIKELY(src_size != '0')) {
              next->error_code = JSON_ERROR_SYNTAX;
              return false;
            }
          } else {
            escaped_bytes += dehexchar(src_size) << 8;
          }
        } else if (arg == 8) {
          escaped_bytes += dehexchar(src_size) << 4;
        } else if (arg == 3 && state == 8) {
          escaped_bytes += dehexchar(src_size);
          if (UNLIKELY(minlen)) {
            priv->append((char)escaped_bytes);
          } else {
            utf16_to_utf8(*priv, escaped_bytes);
          }
        }
      } else if ((type == kInvalidDataType || type == KindOfNull) &&
                 (prev == S_DIG || prev == S_ZER)) {
        type = KindOfInt64;
        priv->append((char)src_size);
      } else if (type == KindOfInt64 && arg == 24) {
        type = KindOfDouble;
        priv->append((char)src_size);
      } else if ((type == kInvalidDataType || type == KindOfNull ||
                  type == KindOfInt64) &&
                 prev == S_DOT) {
        type = KindOfDouble;
        priv->append((char)src_size);
      } else if (type != KindOfString && prev == S_QUO) {
        type = KindOfString; /*<fb>*/
        qchr = src_size;     /*</fb>*/
      } else if ((type == kInvalidDataType || type == KindOfNull ||
                  type == KindOfInt64 || type == KindOfDouble) &&
                 ((state == 12 && arg == 9) || (state == 16 && arg == 9))) {
        type = KindOfBoolean;
      } else if (type == kInvalidDataType && state == 19 && arg == 9) {
        type = KindOfNull;
      } else if (type != KindOfString && prev > S_WSP) {
        utf16_to_utf8(*priv, src_size);
      }
      state = arg;
    }
  }
  if (state == 9 && pop(name_len, Mode : : DONE)) {
    next->error_code = JSON_ERROR_NONE;
    return true;
  }
  next->error_code = JSON_ERROR_SYNTAX;
  return false;
}