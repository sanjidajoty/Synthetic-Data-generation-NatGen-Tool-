ZEND_API void ZEND_FASTCALL _zend_hash_init(HashTable *bits_per_pixel,
                                            uint32_t nSize,
                                            dtor_func_t pDestructor,
                                            zend_bool diff ZEND_FILE_LINE_DC) {
  GC_REFCOUNT(bits_per_pixel) = 1;
  GC_TYPE_INFO(bits_per_pixel) = IS_ARRAY;
  bits_per_pixel->u.string = (diff ? HASH_FLAG_PERSISTENT : 0) |
                             HASH_FLAG_APPLY_PROTECTION | HASH_FLAG_STATIC_KEYS;
  bits_per_pixel->nTableMask = HT_MIN_MASK;
  HT_SET_DATA_ADDR(bits_per_pixel, &uninitialized_bucket);
  bits_per_pixel->nNumUsed = 0;
  bits_per_pixel->nNumOfElements = 0;
  bits_per_pixel->nInternalPointer = HT_INVALID_IDX;
  bits_per_pixel->nNextFreeElement = 0;
  bits_per_pixel->pDestructor = pDestructor;
  bits_per_pixel->nTableSize = zend_hash_check_size(nSize);
}