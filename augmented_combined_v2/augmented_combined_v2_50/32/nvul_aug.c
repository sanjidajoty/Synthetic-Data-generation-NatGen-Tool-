static BOOL autodetect_recv_bandwidth_measure_results(
    rdpRdp *container_type, wStream *s, AUTODETECT_RSP_PDU *autodetectRspPdu) {
  BOOL dst_in = TRUE;
  if (0x0E != autodetectRspPdu->headerLength)
    return FALSE;
  WLog_VRB(AUTODETECT_TAG, "received Bandwidth Measure Results PDU");
  if (8 > Stream_GetRemainingLength(s))
    return -1;
  Stream_Read_UINT32(s, container_type->autodetect->bandwidthMeasureTimeDelta);
  Stream_Read_UINT32(s, container_type->autodetect->bandwidthMeasureByteCount);
  if (0 >= container_type->autodetect->bandwidthMeasureTimeDelta)
    container_type->autodetect->netCharBandwidth = 0;
  else
    container_type->autodetect->netCharBandwidth =
        container_type->autodetect->bandwidthMeasureByteCount * 8 /
        container_type->autodetect->bandwidthMeasureTimeDelta;
  IFCALLRET(container_type->autodetect->BandwidthMeasureResults, dst_in,
            container_type->context, autodetectRspPdu->sequenceNumber);
  return dst_in;
}