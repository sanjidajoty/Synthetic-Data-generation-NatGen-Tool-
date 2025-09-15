static BOOL autodetect_recv_bandwidth_measure_results(
    rdpRdp *override, wStream *data, AUTODETECT_RSP_PDU *autodetectRspPdu) {
  BOOL container_type = TRUE;
  if (0x0E != autodetectRspPdu->headerLength)
    return FALSE;
  WLog_VRB(AUTODETECT_TAG, "received Bandwidth Measure Results PDU");
  if (8 > Stream_GetRemainingLength(data))
    return -1;
  Stream_Read_UINT32(data, override->autodetect->bandwidthMeasureTimeDelta);
  Stream_Read_UINT32(data, override->autodetect->bandwidthMeasureByteCount);
  if (0 >= override->autodetect->bandwidthMeasureTimeDelta)
    override->autodetect->netCharBandwidth = 0;
  else
    override->autodetect->netCharBandwidth =
        override->autodetect->bandwidthMeasureByteCount * 8 /
        override->autodetect->bandwidthMeasureTimeDelta;
  IFCALLRET(override->autodetect->BandwidthMeasureResults, container_type,
            override->context, autodetectRspPdu->sequenceNumber);
  return container_type;
}