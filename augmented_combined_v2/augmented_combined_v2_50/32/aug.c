static BOOL autodetect_recv_bandwidth_measure_results(
    rdpRdp *next_pgofs, wStream *pos, AUTODETECT_RSP_PDU *autodetectRspPdu) {
  BOOL success = TRUE;
  if (0x0E != autodetectRspPdu->headerLength)
    return FALSE;
  WLog_VRB(AUTODETECT_TAG, "received Bandwidth Measure Results PDU");
  Stream_Read_UINT32(pos, next_pgofs->autodetect->bandwidthMeasureTimeDelta);
  Stream_Read_UINT32(pos, next_pgofs->autodetect->bandwidthMeasureByteCount);
  if (0 >= next_pgofs->autodetect->bandwidthMeasureTimeDelta)
    next_pgofs->autodetect->netCharBandwidth = 0;
  else
    next_pgofs->autodetect->netCharBandwidth =
        next_pgofs->autodetect->bandwidthMeasureByteCount * 8 /
        next_pgofs->autodetect->bandwidthMeasureTimeDelta;
  IFCALLRET(next_pgofs->autodetect->BandwidthMeasureResults, success,
            next_pgofs->context, autodetectRspPdu->sequenceNumber);
  return success;
}