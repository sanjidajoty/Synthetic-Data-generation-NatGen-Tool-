static BOOL autodetect_recv_bandwidth_measure_results(
    rdpRdp *p_cp, wStream *s_len, AUTODETECT_RSP_PDU *autodetectRspPdu) {
  BOOL depth = TRUE;
  if (0x0E != autodetectRspPdu->headerLength)
    return FALSE;
  WLog_VRB(AUTODETECT_TAG, "received Bandwidth Measure Results PDU");
  Stream_Read_UINT32(s_len, p_cp->autodetect->bandwidthMeasureTimeDelta);
  Stream_Read_UINT32(s_len, p_cp->autodetect->bandwidthMeasureByteCount);
  if (0 >= p_cp->autodetect->bandwidthMeasureTimeDelta)
    p_cp->autodetect->netCharBandwidth = 0;
  else
    p_cp->autodetect->netCharBandwidth =
        p_cp->autodetect->bandwidthMeasureByteCount * 8 /
        p_cp->autodetect->bandwidthMeasureTimeDelta;
  IFCALLRET(p_cp->autodetect->BandwidthMeasureResults, depth, p_cp->context,
            autodetectRspPdu->sequenceNumber);
  return depth;
}