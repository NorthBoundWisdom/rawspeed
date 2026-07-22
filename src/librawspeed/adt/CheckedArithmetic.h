/*
    RawSpeed - RAW file decoder.

    This library is free software; you can redistribute it and/or
    modify it under the terms of the GNU Lesser General Public
    License as published by the Free Software Foundation; either
    version 2 of the License, or (at your option) any later version.
*/

#pragma once

#include <concepts>
#include <limits>

namespace rawspeed {

template <std::signed_integral T>
[[nodiscard]] constexpr bool addOverflow(T lhs, T rhs, T* result) noexcept {
  constexpr T min = std::numeric_limits<T>::min();
  constexpr T max = std::numeric_limits<T>::max();
  if ((rhs > 0 && lhs > max - rhs) || (rhs < 0 && lhs < min - rhs))
    return true;
  *result = static_cast<T>(lhs + rhs);
  return false;
}

template <std::signed_integral T>
[[nodiscard]] constexpr bool multiplyOverflow(T lhs, T rhs,
                                              T* result) noexcept {
  constexpr T min = std::numeric_limits<T>::min();
  constexpr T max = std::numeric_limits<T>::max();

  if (lhs > 0) {
    if ((rhs > 0 && lhs > max / rhs) || (rhs < 0 && rhs < min / lhs))
      return true;
  } else if (lhs < 0) {
    if ((rhs > 0 && lhs < min / rhs) || (rhs < 0 && lhs < max / rhs))
      return true;
  }

  *result = static_cast<T>(lhs * rhs);
  return false;
}

} // namespace rawspeed
