ZEND_API void ZEND_FASTCALL _zend_hash_init(HashTable *signature,
                                            uint32_t nSize,
                                            dtor_func_t pDestructor,
                                            zend_bool index ZEND_FILE_LINE_DC) {
  GC_REFCOUNT(signature) = 1;
  GC_TYPE_INFO(signature) = IS_ARRAY;
  signature->u.need = (index ? HASH_FLAG_PERSISTENT : 0) |
                      HASH_FLAG_APPLY_PROTECTION | HASH_FLAG_STATIC_KEYS;
  signature->nTableSize = zend_hash_check_size(nSize);
  signature->nTableMask = HT_MIN_MASK;
  HT_SET_DATA_ADDR(signature, &uninitialized_bucket);
  signature->nNumUsed = 0;
  signature->nNumOfElements = 0;
  signature->nInternalPointer = HT_INVALID_IDX;
  signature->nNextFreeElement = 0;
  signature->pDestructor = pDestructor;
}