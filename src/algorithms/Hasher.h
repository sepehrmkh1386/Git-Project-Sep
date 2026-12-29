
#pragma once

#include <cstdint>
#include <string>
#include "core/TrackedFile.h"
#include "datastructures/AVLTree.h"

using namespace std;

class Hasher {
public:
    static string sha1(const string& data) {
        uint32_t h0 = 0x67452301u;
        uint32_t h1 = 0xEFCDAB89u;
        uint32_t h2 = 0x98BADCFEu;
        uint32_t h3 = 0x10325476u;
        uint32_t h4 = 0xC3D2E1F0u;

        string message = data;
        uint64_t bitLength =
            static_cast<uint64_t>(data.size()) * 8u;

        message.push_back(static_cast<char>(0x80));

        while (message.size() % 64 != 56) {
            message.push_back(static_cast<char>(0));
        }

        for (int shift = 56; shift >= 0; shift -= 8) {
            message.push_back(
                static_cast<char>((bitLength >> shift) & 0xFFu));
        }

        for (size_t offset = 0;
             offset < message.size();
             offset += 64) {
            uint32_t w[80];

            for (int i = 0; i < 16; i++) {
                size_t p = offset +
                           static_cast<size_t>(i) * 4;

                w[i] =
                    (static_cast<uint32_t>(
                        static_cast<unsigned char>(message[p])) << 24) |
                    (static_cast<uint32_t>(
                        static_cast<unsigned char>(message[p + 1])) << 16) |
                    (static_cast<uint32_t>(
                        static_cast<unsigned char>(message[p + 2])) << 8) |
                    static_cast<uint32_t>(
                        static_cast<unsigned char>(message[p + 3]));
            }

            for (int i = 16; i < 80; i++) {
                w[i] = rotateLeft(
                    w[i - 3] ^ w[i - 8] ^
                    w[i - 14] ^ w[i - 16], 1);
            }

            uint32_t a = h0;
            uint32_t b = h1;
            uint32_t c = h2;
            uint32_t d = h3;
            uint32_t e = h4;

            for (int i = 0; i < 80; i++) {
                uint32_t f, k;

                if (i < 20) {
                    f = (b & c) | ((~b) & d);
                    k = 0x5A827999u;
                } else if (i < 40) {
                    f = b ^ c ^ d;
                    k = 0x6ED9EBA1u;
                } else if (i < 60) {
                    f = (b & c) | (b & d) | (c & d);
                    k = 0x8F1BBCDCu;
                } else {
                    f = b ^ c ^ d;
                    k = 0xCA62C1D6u;
                }

                uint32_t temp =
                    rotateLeft(a, 5) + f + e + k + w[i];

                e = d;
                d = c;
                c = rotateLeft(b, 30);
                b = a;
                a = temp;
            }

            h0 += a;
            h1 += b;
            h2 += c;
            h3 += d;
            h4 += e;
        }

        return toHex(h0) + toHex(h1) + toHex(h2) +
               toHex(h3) + toHex(h4);
    }

    static string hashBlob(const string& content) {
        return sha1(
            "blob " + to_string(content.size()) +
            string(1, '\0') + content);
    }

    static string hashCommit(
        const string& parentHash,
        const AVLTree<string, TrackedFile>& files,
        const string& authorName,
        const string& authorEmail,
        long long timestamp,
        const string& message) {

        return hashCommit(
            parentHash, "", files,
            authorName, authorEmail, timestamp, message);
    }

    static string hashCommit(
        const string& parentHash,
        const string& secondParentHash,
        const AVLTree<string, TrackedFile>& files,
        const string& authorName,
        const string& authorEmail,
        long long timestamp,
        const string& message) {

        string payload =
            "parent\t" + parentHash + "\n";

        if (!secondParentHash.empty()) {
            payload +=
                "parent2\t" + secondParentHash + "\n";
        }

        files.forEach(
            [&payload](const string& path,
                       const TrackedFile& file) {
                payload += "file\t" + path +
                           "\t" + file.hash + "\n";
            });

        payload += "author\t" + authorName +
                   " <" + authorEmail + ">\n";

        payload += "timestamp\t" +
                   to_string(timestamp) + "\n";

        payload += "message\t" + message + "\n";

        return sha1(
            "commit " + to_string(payload.size()) +
            string(1, '\0') + payload);
    }

private:
    static uint32_t rotateLeft(uint32_t value, int bits) {
        return (value << bits) |
               (value >> (32 - bits));
    }

    static string toHex(uint32_t value) {
        const char* digits = "0123456789abcdef";
        string out(8, '0');

        for (int i = 7; i >= 0; i--) {
            out[static_cast<size_t>(i)] =
                digits[value & 0xFu];
            value >>= 4;
        }

        return out;
    }
};
