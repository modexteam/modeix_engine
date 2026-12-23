// g++ -std=c++20 -I src/xrCore tests/string_read.cpp -o /tmp/string_read && /tmp/string_read
#include "string_read.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>

using namespace XRay::StringRead;

// Mirrors IReader::r_string: walk a whole stream into std::string lines.
static std::vector<std::string> lines(const std::string& s)
{
	std::vector<std::string> out;
	for (size_t pos = 0; pos < s.size();)
	{
		const Line l = scan_line(s.data() + pos, s.size() - pos);
		assert(l.consumed > 0 && l.length <= l.consumed);
		out.emplace_back(s, pos, l.length);
		pos += l.consumed;
	}
	return out;
}

int main()
{
	using V = std::vector<std::string>;
	assert((lines("a\r\nbb\n\n\nccc") == V{"a", "bb", "ccc"}));
	assert((lines("\r\nx\r\n") == V{"", "x"}));
	assert((lines("").empty()));
	assert((lines(std::string(100000, 'q'))[0].size() == 100000));

	// exact-size heap buffers: a sanitizer catches any read past the end
	const std::vector<char> raw{'a', 'b', 'c'};
	assert(scan_line(raw.data(), raw.size()).length == 3);
	assert(bounded_length(raw.data(), raw.size()) == 3);
	assert(bounded_length("ab\0cd", 5) == 2);
	assert(bounded_length(nullptr, 0) == 0);

	std::vector<char> dst(4, 'x');
	assert(copy_truncate(dst.data(), 4, "abc", 3) && std::string(dst.data()) == "abc");	// exact fit
	assert(!copy_truncate(dst.data(), 4, "abcd", 4) && std::string(dst.data()) == "abc");
	assert(copy_truncate(dst.data(), 4, "", 0) && !dst[0]);
	assert(!copy_truncate(dst.data(), 1, "a", 1) && !dst[0]);
	assert(!copy_truncate(nullptr, 0, "a", 1));

	std::puts("string_read: OK");
}
