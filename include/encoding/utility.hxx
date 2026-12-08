#pragma once

#include <bit>
#include <cstring>
#include <type_traits>

template <typename T> T byte_swap(T value) {
  static_assert(std::is_integral_v<T>, "byte_swap requires an integral type");

  using U = std::make_unsigned_t<T>;

  if constexpr (sizeof(T) == 1) {
    return value;
  } else {
    U input = static_cast<U>(value);
    U output = 0;

    for (size_t i = 0; i < sizeof(T); ++i) {
      output = (output << 8) | (input & 0xFF);
      input >>= 8;
    }

    return static_cast<T>(output);
  }
}

template <typename T> T read(const void *buffer) {
  static_assert(std::is_integral_v<T>, "read requires an integral type");

  T value{};
  std::memcpy(&value, buffer, sizeof(T));

  if constexpr (std::endian::native == std::endian::little) {
    return byte_swap(value);
  }

  return value;
}

template <typename T> void write(T value,  void *destination) {
  static_assert(std::is_integral_v<T>, "write requires an integral type");

  if constexpr (std::endian::native == std::endian::little) {
    value = byte_swap(value);
  }

  std::memcpy(destination, &value, sizeof(T));
}
