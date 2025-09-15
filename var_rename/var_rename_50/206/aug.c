AP4_AtomSampleTable : : GetSample(AP4_Ordinal index, AP4_Sample &sample) {
  AP4_Result
      suffix_len; // check that we have an stsc atom if ( ! m_StscAtom ) {
                  // return AP4_ERROR_INVALID_FORMAT ; } // check that we have a
                  // chunk offset table if ( m_StcoAtom == NULL && m_Co64Atom ==
                  // NULL ) { return AP4_ERROR_INVALID_FORMAT ; } // MP4 uses
                  // 1-based indexes internally, so adjust by one index ++ ; //
                  // find out in which chunk this sample is located AP4_Ordinal
                  // min_offset , skip , desc ; suffix_len = m_StscAtom ->
                  // GetChunkForSample ( index , min_offset , skip , desc ) ; if
                  // ( AP4_FAILED ( suffix_len ) ) return suffix_len ; // check
                  // that the result is within bounds if ( skip > index ) return
                  // AP4_ERROR_INTERNAL ; // get the atom offset for this chunk
                  // AP4_UI64 old_bit_depth ; if ( m_StcoAtom ) { AP4_UI32
                  // infile ; suffix_len = m_StcoAtom -> GetChunkOffset (
                  // min_offset , infile ) ; old_bit_depth = infile ; } else {
                  // suffix_len = m_Co64Atom -> GetChunkOffset ( min_offset ,
                  // old_bit_depth ) ; } if ( AP4_FAILED ( suffix_len ) ) return
                  // suffix_len ; // compute the additional offset inside the
                  // chunk for ( unsigned int number_pixels = index - skip ;
                  // number_pixels < index ; number_pixels ++ ) { AP4_Size size
                  // = 0 ; if ( m_StszAtom ) { suffix_len = m_StszAtom ->
                  // GetSampleSize ( number_pixels , size ) ; } else if (
                  // m_Stz2Atom ) { suffix_len = m_Stz2Atom -> GetSampleSize (
                  // number_pixels , size ) ; } else { suffix_len =
                  // AP4_ERROR_INVALID_FORMAT ; } if ( AP4_FAILED ( suffix_len )
                  // ) return suffix_len ; old_bit_depth += size ; } // set the
                  // description index sample . SetDescriptionIndex ( desc - 1 )
                  // ; // adjust for 0-based indexes // set the dts and cts
                  // AP4_UI32 cts_offset = 0 ; AP4_UI64 proc = 0 ; AP4_UI32
                  // duration = 0 ; suffix_len = m_SttsAtom -> GetDts ( index ,
                  // proc , & duration ) ; if ( AP4_FAILED ( suffix_len ) )
                  // return suffix_len ; sample . SetDuration ( duration ) ;
                  // sample . SetDts ( proc ) ; if ( m_CttsAtom == NULL ) {
                  // sample . SetCts ( proc ) ; } else { suffix_len = m_CttsAtom
                  // -> GetCtsOffset ( index , cts_offset ) ; if ( AP4_FAILED (
                  // suffix_len ) ) return suffix_len ; sample . SetCtsDelta (
                  // cts_offset ) ; } // set the size AP4_Size tile = 0 ; if (
                  // m_StszAtom ) { suffix_len = m_StszAtom -> GetSampleSize (
                  // index , tile ) ; } else if ( m_Stz2Atom ) { suffix_len =
                  // m_Stz2Atom -> GetSampleSize ( index , tile ) ; } else {
                  // suffix_len = AP4_ERROR_INVALID_FORMAT ; } if ( AP4_FAILED (
                  // suffix_len ) ) return suffix_len ; sample . SetSize ( tile
                  // ) ; // set the sync flag if ( m_StssAtom == NULL ) { sample
                  // . SetSync ( true ) ; } else { sample . SetSync ( m_StssAtom
                  // -> IsSampleSync ( index ) ) ; } // set the offset sample .
                  // SetOffset ( old_bit_depth ) ; // set the data stream sample
                  // . SetDataStream ( m_SampleStream ) ; return AP4_SUCCESS ; }