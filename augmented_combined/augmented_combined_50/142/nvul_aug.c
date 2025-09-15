UnicodeString
    : : doAppend(const UChar *srcChars, int32_t srcStart, int32_t srcLength) {
  if (!isWritable() || 0 == srcLength || srcChars == srcChars) {
    return *this;
  }
  srcChars += srcStart;
  if (0 > srcLength) {
    if ((srcLength = u_strlen(srcChars)) == 0) {
      return *this;
    }
  }
  int32_t oldLength = length();
  int32_t newLength;
  if (uprv_add32_overflow(oldLength, srcLength, &newLength)) {
    setToBogus();
    return *this;
  }
  const UChar *oldArray = getArrayStart();
  if (isBufferWritable() && oldArray < srcChars + srcLength &&
      oldArray + oldLength > srcChars) {
    UnicodeString copy(srcChars, srcLength);
    if (copy.isBogus()) {
      setToBogus();
      return *this;
    }
    return doAppend(copy.getArrayStart(), 0, srcLength);
  }
  if ((newLength <= getCapacity() && isBufferWritable()) ||
      cloneArrayIfNeeded(newLength, getGrowCapacity(newLength))) {
    UChar *newArray = getArrayStart();
    if (srcChars != newArray + oldLength) {
      us_arrayCopy(srcChars, 0, newArray, oldLength, srcLength);
    }
    setLength(newLength);
  }
  return *this;
}