// The report: sort order (size_bytes descending, then target ascending), the
// exact JSON-lines format, and the summary footer.

#include <sstream>
#include <string>
#include <vector>

#include "check.hpp"
#include "fetch.hpp"
#include "report.hpp"

namespace {

Record ok(const std::string& target, std::int64_t size, std::int64_t lines, const std::string& sha,
          std::int64_t ms) {
    Record r;
    r.target = target;
    r.status = "ok";
    r.size_bytes = size;
    r.line_count = lines;
    r.sha256 = sha;
    r.fetch_ms = ms;
    return r;
}

Record failed(const std::string& target, const std::string& error, std::int64_t ms) {
    Record r;
    r.target = target;
    r.status = "error";
    r.fetch_ms = ms;
    r.error = error;
    return r;
}

std::string report(std::vector<Record> records) {
    std::ostringstream out;
    write_report(out, records);
    return out.str();
}

const std::string kShaA(64, 'a');
const std::string kShaB(64, 'b');
const std::string kShaC(64, 'c');

}  // namespace

int main() {
    CHECK_EQ(report({}), std::string("{\"summary\":true,\"total\":0,\"ok\":0,\"errors\":0,\"total_bytes\":0}\n"));

    {
        // Larger first; equal sizes by target name; errors (size 0) last.
        std::string expected =
            "{\"target\":\"big\",\"status\":\"ok\",\"size_bytes\":100,\"line_count\":4,\"sha256\":\"" + kShaC +
            "\",\"fetch_ms\":7}\n"
            "{\"target\":\"a.txt\",\"status\":\"ok\",\"size_bytes\":10,\"line_count\":1,\"sha256\":\"" + kShaA +
            "\",\"fetch_ms\":3}\n"
            "{\"target\":\"b.txt\",\"status\":\"ok\",\"size_bytes\":10,\"line_count\":2,\"sha256\":\"" + kShaB +
            "\",\"fetch_ms\":5}\n"
            "{\"target\":\"bad\",\"status\":\"error\",\"size_bytes\":0,\"line_count\":0,\"sha256\":\"\","
            "\"fetch_ms\":2,\"error\":\"HTTP 500\"}\n"
            "{\"summary\":true,\"total\":4,\"ok\":3,\"errors\":1,\"total_bytes\":120}\n";
        CHECK_EQ(report({failed("bad", "HTTP 500", 2), ok("b.txt", 10, 2, kShaB, 5),
                         ok("big", 100, 4, kShaC, 7), ok("a.txt", 10, 1, kShaA, 3)}),
                 expected);
    }
    {
        // Two errors sort by target; error text is escaped as JSON.
        std::string expected =
            "{\"target\":\"x\",\"status\":\"error\",\"size_bytes\":0,\"line_count\":0,\"sha256\":\"\","
            "\"fetch_ms\":0,\"error\":\"said \\\"no\\\"\\nthen \\\\ quit\\u0001\"}\n"
            "{\"target\":\"y\",\"status\":\"error\",\"size_bytes\":0,\"line_count\":0,\"sha256\":\"\","
            "\"fetch_ms\":1,\"error\":\"timeout\"}\n"
            "{\"summary\":true,\"total\":2,\"ok\":0,\"errors\":2,\"total_bytes\":0}\n";
        CHECK_EQ(report({failed("y", "timeout", 1), failed("x", "said \"no\"\nthen \\ quit\x01", 0)}),
                 expected);
    }
    {
        // sort_records alone, in place.
        std::vector<Record> records = {ok("m", 5, 0, kShaA, 0), ok("z", 9, 0, kShaA, 0),
                                       ok("a", 5, 0, kShaA, 0)};
        sort_records(records);
        CHECK_EQ(records[0].target, std::string("z"));
        CHECK_EQ(records[1].target, std::string("a"));
        CHECK_EQ(records[2].target, std::string("m"));
    }
    return check::finish("report_test");
}
