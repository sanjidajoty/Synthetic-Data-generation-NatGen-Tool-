AP4_AtomSampleTable : : GetSample(AP4_Ordinal offs, AP4_Sample &sample) {
  AP4_Result
      depth; // check that we have an stsc atom if ( ! m_StscAtom ) { return
             // AP4_ERROR_INVALID_FORMAT ; } // check that we have a chunk
             // offset table if ( m_StcoAtom == NULL && m_Co64Atom == NULL ) {
             // return AP4_ERROR_INVALID_FORMAT ; } // MP4 uses 1-based indexes
             // internally, so adjust by one offs ++ ; // find out in which
             // chunk this sample is located AP4_Ordinal maxval , handle , width
             // ; depth = m_StscAtom -> GetChunkForSample ( offs , maxval ,
             // handle , width ) ; if ( AP4_FAILED ( depth ) ) return depth ; //
             // check that the result is within bounds if ( handle > offs )
             // return AP4_ERROR_INTERNAL ; // get the atom offset for this
             // chunk AP4_UI64 bits_per_pixel ; if ( m_StcoAtom ) { AP4_UI32 z2
             // ; depth = m_StcoAtom -> GetChunkOffset ( maxval , z2 ) ;
             // bits_per_pixel = z2 ; } else { depth = m_Co64Atom ->
             // GetChunkOffset ( maxval , bits_per_pixel ) ; } if ( AP4_FAILED (
             // depth ) ) return depth ; // compute the additional offset inside
             // the chunk for ( unsigned int inode = offs - handle ; inode <
             // offs ; inode ++ ) { AP4_Size row = 0 ; if ( m_StszAtom ) { depth
             // = m_StszAtom -> GetSampleSize ( inode , row ) ; } else if (
             // m_Stz2Atom ) { depth = m_Stz2Atom -> GetSampleSize ( inode , row
             // ) ; } else { depth = AP4_ERROR_INVALID_FORMAT ; } if (
             // AP4_FAILED ( depth ) ) return depth ; bits_per_pixel += row ; }
             // // set the description index sample . SetDescriptionIndex (
             // width - 1 ) ; // adjust for 0-based indexes // set the dts and
             // cts AP4_UI32 tail = 0 ; AP4_UI64 error = 0 ; AP4_UI32 q = 0 ;
             // depth = m_SttsAtom -> GetDts ( offs , error , & q ) ; if (
             // AP4_FAILED ( depth ) ) return depth ; sample . SetDuration ( q )
             // ; sample . SetDts ( error ) ; if ( m_CttsAtom == NULL ) { sample
             // . SetCts ( error ) ; } else { depth = m_CttsAtom -> GetCtsOffset
             // ( offs , tail ) ; if ( AP4_FAILED ( depth ) ) return depth ;
             // sample . SetCtsDelta ( tail ) ; } // set the size AP4_Size
             // status = 0 ; if ( m_StszAtom ) { depth = m_StszAtom ->
             // GetSampleSize ( offs , status ) ; } else if ( m_Stz2Atom ) {
             // depth = m_Stz2Atom -> GetSampleSize ( offs , status ) ; } else {
             // depth = AP4_ERROR_INVALID_FORMAT ; } if ( AP4_FAILED ( depth ) )
             // return depth ; sample . SetSize ( status ) ; // set the sync
             // flag if ( m_StssAtom == NULL ) { sample . SetSync ( true ) ; }
             // else { sample . SetSync ( m_StssAtom -> IsSampleSync ( offs ) )
             // ; } // set the offset sample . SetOffset ( bits_per_pixel ) ; //
             // set the data stream sample . SetDataStream ( m_SampleStream ) ;
             // return AP4_SUCCESS ; }