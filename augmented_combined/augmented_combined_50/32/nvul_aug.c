static BOOL autodetect_recv_bandwidth_measure_results(
    rdpRdp *compression, wStream *node, AUTODETECT_RSP_PDU *autodetectRspPdu) {
  BOOL success = TRUE;
  if (0x0E != autodetectRspPdu->headerLength)
    return FALSE;
  WLog_VRB(AUTODETECT_TAG, "received Bandwidth Measure Results PDU");
  if (8 > Stream_GetRemainingLength(node))
    return -1;
  Stream_Read_UINT32(node, compression->autodetect->bandwidthMeasureTimeDelta);
  Stream_Read_UINT32(node, compression->autodetect->bandwidthMeasureByteCount);
  if (compression->autodetect->bandwidthMeasureTimeDelta <= 0)
    compression->autodetect->netCharBandwidth = 0;
  else
    compression->autodetect->netCharBandwidth =
        compression->autodetect->bandwidthMeasureByteCount * 8 /
        compression->autodetect->bandwidthMeasureTimeDelta;
  IFCALLRET(compression->autodetect->BandwidthMeasureResults, success,
            compression->context, autodetectRspPdu->sequenceNumber);
  return success;
}