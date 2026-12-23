#pragma once

// Bounded string primitives shared by all engine stream readers.
// Depends only on the standard library so it can be tested standalone (tests/string_read.cpp).
#include <cstddef>
#include <cstring>

namespace XRay::StringRead
{
	struct Line
	{
		size_t length;		// characters in the line, terminators excluded
		size_t consumed;	// bytes to advance: the line plus all following CR/LF
	};

	inline bool is_line_end(char c) { return c == '\r' || c == '\n'; }

	// Never reads outside [src, src + available).
	inline Line scan_line(const char* src, size_t available)
	{
		size_t length = 0;
		while (length < available && !is_line_end(src[length]))
			++length;

		size_t consumed = length;
		while (consumed < available && is_line_end(src[consumed]))
			++consumed;

		return {length, consumed};
	}

	// strlen() that stops at the end of the buffer.
	inline size_t bounded_length(const char* src, size_t available)
	{
		if (!available)
			return 0;

		const void* zero = std::memchr(src, 0, available);
		return zero ? static_cast<size_t>(static_cast<const char*>(zero) - src) : available;
	}

	// Always zero-terminates (if dst_size > 0). Returns false if the text did not fit.
	inline bool copy_truncate(char* dst, size_t dst_size, const char* src, size_t length)
	{
		if (!dst_size)
			return false;

		const size_t count = length < dst_size ? length : dst_size - 1;
		if (count)
			std::memcpy(dst, src, count);
		dst[count] = 0;
		return count == length;
	}
}
