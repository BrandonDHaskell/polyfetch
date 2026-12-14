// Byte and line counting: a line is one '\n' byte, wherever chunks split.

#include <string>
#include <vector>

#include "check.hpp"
#include "process.hpp"

namespace {

StreamProcessor feed(const std::vector<std::string>& chunks) {
    StreamProcessor p;
    for (const auto& c : chunks) {
        p.consume(reinterpret_cast<const unsigned char*>(c.data()), c.size());
    }
    return p;
}

}  // namespace

int main() {
    {
        StreamProcessor p = feed({});
        CHECK_EQ(p.size_bytes(), 0);
        CHECK_EQ(p.line_count(), 0);
        CHECK_EQ(p.sha_hex(),
                 std::string("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    }
    {
        // No final newline: the last line isn't counted.
        StreamProcessor p = feed({"a\nb\nc"});
        CHECK_EQ(p.size_bytes(), 5);
        CHECK_EQ(p.line_count(), 2);
    }
    {
        // The same bytes split across chunks, including an empty chunk and a
        // split right after a newline, give the same counts and hash.
        StreamProcessor whole = feed({"a\nb\nc"});
        StreamProcessor split = feed({"a\n", "", "b", "\nc"});
        CHECK_EQ(split.size_bytes(), 5);
        CHECK_EQ(split.line_count(), 2);
        CHECK_EQ(split.sha_hex(), whole.sha_hex());
    }
    {
        StreamProcessor p = feed({"\n\n", "\n"});
        CHECK_EQ(p.size_bytes(), 3);
        CHECK_EQ(p.line_count(), 3);
    }
    {
        // Only '\n' counts: a CRLF line ending is one line, a lone '\r' none.
        StreamProcessor p = feed({"one\r\ntwo\rthree\n"});
        CHECK_EQ(p.size_bytes(), 15);
        CHECK_EQ(p.line_count(), 2);
    }
    {
        // Bytes above 0x7f and NUL bytes are counted like any other.
        const std::string binary("\x00\xff\n\x80", 4);
        StreamProcessor p = feed({binary});
        CHECK_EQ(p.size_bytes(), 4);
        CHECK_EQ(p.line_count(), 1);
    }
    return check::finish("process_test");
}
