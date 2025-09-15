AP4_AtomSampleTable : : GetSample(AP4_Ordinal mask, AP4_Sample &sample) {
  AP4_Result
      sv; // check that we have an stsc atom if ( ! m_StscAtom ) { return
          // AP4_ERROR_INVALID_FORMAT ; } // check that we have a chunk offset
          // table if ( m_StcoAtom == NULL && m_Co64Atom == NULL ) { return
          // AP4_ERROR_INVALID_FORMAT ; } // MP4 uses 1-based indexes
          // internally, so adjust by one mask ++ ; // find out in which chunk
          // this sample is located AP4_Ordinal st , p_image , sdb_parent ; sv =
          // m_StscAtom -> GetChunkForSample ( mask , st , p_image , sdb_parent
          // ) ; if ( AP4_FAILED ( sv ) ) return sv ; // check that the result
          // is within bounds if ( p_image > mask ) return AP4_ERROR_INTERNAL ;
          // // get the atom offset for this chunk AP4_UI64 rsp_iov ; if (
          // m_StcoAtom ) { AP4_UI32 uint64_t ; sv = m_StcoAtom ->
          // GetChunkOffset ( st , uint64_t ) ; rsp_iov = uint64_t ; } else { sv
          // = m_Co64Atom -> GetChunkOffset ( st , rsp_iov ) ; } if ( AP4_FAILED
          // ( sv ) ) return sv ; // compute the additional offset inside the
          // chunk for ( unsigned int index = mask - p_image ; index < mask ;
          // index ++ ) { AP4_Size pixel_info = 0 ; if ( m_StszAtom ) { sv =
          // m_StszAtom -> GetSampleSize ( index , pixel_info ) ; } else if (
          // m_Stz2Atom ) { sv = m_Stz2Atom -> GetSampleSize ( index ,
          // pixel_info ) ; } else { sv = AP4_ERROR_INVALID_FORMAT ; } if (
          // AP4_FAILED ( sv ) ) return sv ; rsp_iov += pixel_info ; } // set
          // the description index sample . SetDescriptionIndex ( sdb_parent - 1
          // ) ; // adjust for 0-based indexes // set the dts and cts AP4_UI32
          // separate = 0 ; AP4_UI64 scan = 0 ; AP4_UI32 zip = 0 ; if (
          // m_SttsAtom ) { sv = m_SttsAtom -> GetDts ( mask , scan , & zip ) ;
          // if ( AP4_FAILED ( sv ) ) return sv ; } sample . SetDuration ( zip )
          // ; sample . SetDts ( scan ) ; if ( m_CttsAtom == NULL ) { sample .
          // SetCts ( scan ) ; } else { sv = m_CttsAtom -> GetCtsOffset ( mask ,
          // separate ) ; if ( AP4_FAILED ( sv ) ) return sv ; sample .
          // SetCtsDelta ( separate ) ; } // set the size AP4_Size source = 0 ;
          // if ( m_StszAtom ) { sv = m_StszAtom -> GetSampleSize ( mask ,
          // source ) ; } else if ( m_Stz2Atom ) { sv = m_Stz2Atom ->
          // GetSampleSize ( mask , source ) ; } else { sv =
          // AP4_ERROR_INVALID_FORMAT ; } if ( AP4_FAILED ( sv ) ) return sv ;
          // sample . SetSize ( source ) ; // set the sync flag if ( m_StssAtom
          // == NULL ) { sample . SetSync ( true ) ; } else { sample . SetSync (
          // m_StssAtom -> IsSampleSync ( mask ) ) ; } // set the offset sample
          // . SetOffset ( rsp_iov ) ; // set the data stream sample .
          // SetDataStream ( m_SampleStream ) ; return AP4_SUCCESS ; }