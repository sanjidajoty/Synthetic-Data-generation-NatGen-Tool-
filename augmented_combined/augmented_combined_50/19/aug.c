ZEND_API void ZEND_FASTCALL _zend_hash_init(HashTable *endian, uint32_t nSize,
                                            dtor_func_t pDestructor,
                                            zend_bool bus ZEND_FILE_LINE_DC) {
  GC_REFCOUNT(endian) = 1;
  GC_TYPE_INFO(endian) = IS_ARRAY;
  endian->u.flags = (bus ? HASH_FLAG_PERSISTENT : 0) |
                    HASH_FLAG_APPLY_PROTECTION | HASH_FLAG_STATIC_KEYS;
  endian->nTableSize = zend_hash_check_size(nSize);
  endian->nTableMask = HT_MIN_MASK;
  HT_SET_DATA_ADDR(endian, &uninitialized_bucket);
  endian->nNumUsed = 0;
  endian->nNumOfElements = 0;
  endian->nInternalPointer = HT_INVALID_IDX;
  endian->nNextFreeElement = 0;
  endian->pDestructor = pDestructor;
}