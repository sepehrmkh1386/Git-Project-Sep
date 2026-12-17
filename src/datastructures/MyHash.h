#pragma once
#include <string>
using namespace std;

template <typename K>
struct MyHash;

template <>
struct MyHash<int> {
    unsigned int operator()(const int& key) const {
        unsigned int x = static_cast<unsigned int>(key);
        x ^= x >> 16;
        x *= 0x45d9f3bu;
        x ^= x >> 16;
        return x;
    }
};

template <>
struct MyHash<long long> {
    unsigned int operator()(const long long& key) const {
        unsigned long long x = static_cast<unsigned long long>(key);
        x ^= x >> 33;
        x *= 0xff51afd7ed558ccdULL;
        x ^= x >> 33;
        return static_cast<unsigned int>(x);
    }
};

template <>
struct MyHash<string> {
    unsigned int operator()(const string& key) const {
        unsigned int h = 2166136261u;
        for (char c : key) {
            h ^= static_cast<unsigned char>(c);
            h *= 16777619u;
        }
        return h;
    }
};