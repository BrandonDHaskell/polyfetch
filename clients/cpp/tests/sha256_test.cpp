// SHA-256 against the published FIPS 180-4 example values, whole and in
// chunks. Matching hashes are the cross-language correctness anchor.

#include <cstddef>
#include <string>

#include "check.hpp"
#include "sha256.hpp"

namespace {

std::string digest(const std::string& message) {
    Sha256 sha;
    sha.update(reinterpret_cast<const unsigned char*>(message.data()), message.size());
    return sha.hex_digest();
}

// Feeds the message in pieces of `chunk` bytes, so block boundaries fall
// inside update() calls.
std::string digest_in_chunks(const std::string& message, std::size_t chunk) {
    Sha256 sha;
    for (std::size_t at = 0; at < message.size(); at += chunk) {
        std::size_t len = message.size() - at < chunk ? message.size() - at : chunk;
        sha.update(reinterpret_cast<const unsigned char*>(message.data()) + at, len);
    }
    return sha.hex_digest();
}

const std::string kEmpty =
    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
const std::string kAbc =
    "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
const std::string k448Bits = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
const std::string k448BitsDigest =
    "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1";
const std::string k896Bits =
    "abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmno"
    "ijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu";
const std::string k896BitsDigest =
    "cf5b16a778af8380036ce59e7b0492370b249b11e8f07a51afac45037afee9d1";
const std::string kMillionADigest =
    "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0";

}  // namespace

int main() {
    CHECK_EQ(digest(""), kEmpty);
    CHECK_EQ(digest("abc"), kAbc);
    CHECK_EQ(digest(k448Bits), k448BitsDigest);
    CHECK_EQ(digest(k896Bits), k896BitsDigest);

    const std::string million_a(1000000, 'a');
    CHECK_EQ(digest(million_a), kMillionADigest);
    for (std::size_t chunk : {1, 3, 55, 63, 64, 65, 1000, 4096}) {
        CHECK_EQ(digest_in_chunks(million_a, chunk), kMillionADigest);
        CHECK_EQ(digest_in_chunks(k896Bits, chunk), k896BitsDigest);
    }

    // reset() makes the object reusable after hex_digest().
    Sha256 sha;
    sha.update(reinterpret_cast<const unsigned char*>("abc"), 3);
    CHECK_EQ(sha.hex_digest(), kAbc);
    sha.reset();
    CHECK_EQ(sha.hex_digest(), kEmpty);

    return check::finish("sha256_test");
}
