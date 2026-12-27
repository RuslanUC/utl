// Taken from https://github.com/simdutf/simdutf/blob/7431e55c6dde650dd6b8223e8a85e0f6fe319f70/src/simdutf_c.cpp

#include "simdutf.h"
#include "simdutf_c.h"

#if SIMDUTF_FEATURE_UTF8

static simdutf_result to_c_result(const simdutf::result &r) {
  simdutf_result out;
  out.error = static_cast<simdutf_error_code>(r.error);
  out.count = r.count;
  return out;
}

extern "C" simdutf_result simdutf_validate_utf8_with_errors(const char *buf, size_t len) {
  return to_c_result(simdutf::validate_utf8_with_errors(buf, len));
}

#endif
