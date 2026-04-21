#ifndef DYNAMIC_BITSET_HPP
#define DYNAMIC_BITSET_HPP

#include <vector>
#include <cstring>
#include <cstdint>
#include <iostream>
#include <algorithm>
#include <string>

struct dynamic_bitset {
    std::vector<uint64_t> bits;
    std::size_t n_bits = 0;

    void clean_unused_bits() {
        if (n_bits % 64 != 0 && !bits.empty()) {
            bits.back() &= (1ULL << (n_bits % 64)) - 1;
        }
    }

    dynamic_bitset() = default;
    ~dynamic_bitset() = default;
    dynamic_bitset(const dynamic_bitset &) = default;
    dynamic_bitset &operator = (const dynamic_bitset &) = default;

    dynamic_bitset(std::size_t n) : n_bits(n) {
        bits.assign((n + 63) / 64, 0);
    }

    dynamic_bitset(const std::string &str) : n_bits(str.size()) {
        bits.assign((n_bits + 63) / 64, 0);
        for (std::size_t i = 0; i < n_bits; ++i) {
            if (str[i] == '1') {
                bits[i / 64] |= (1ULL << (i % 64));
            }
        }
    }

    bool operator [] (std::size_t n) const {
        if (n >= n_bits) return false;
        return (bits[n / 64] >> (n % 64)) & 1;
    }

    dynamic_bitset &set(std::size_t n, bool val = true) {
        if (n >= n_bits) return *this;
        if (val) {
            bits[n / 64] |= (1ULL << (n % 64));
        } else {
            bits[n / 64] &= ~(1ULL << (n % 64));
        }
        return *this;
    }

    dynamic_bitset &push_back(bool val) {
        if (n_bits % 64 == 0) {
            bits.push_back(0);
        }
        if (val) {
            bits[n_bits / 64] |= (1ULL << (n_bits % 64));
        }
        n_bits++;
        return *this;
    }

    bool none() const {
        if (n_bits == 0) return true;
        for (std::size_t i = 0; i < bits.size(); ++i) {
            if (bits[i] != 0) return false;
        }
        return true;
    }

    bool all() const {
        if (n_bits == 0) return true;
        for (std::size_t i = 0; i < n_bits / 64; ++i) {
            if (bits[i] != ~0ULL) return false;
        }
        if (n_bits % 64 != 0) {
            uint64_t mask = (1ULL << (n_bits % 64)) - 1;
            if ((bits[n_bits / 64] & mask) != mask) return false;
        }
        return true;
    }

    std::size_t size() const {
        return n_bits;
    }

    dynamic_bitset &operator |= (const dynamic_bitset &other) {
        std::size_t common_bits = std::min(n_bits, other.n_bits);
        std::size_t common_words = (common_bits + 63) / 64;
        for (std::size_t i = 0; i < common_words; ++i) {
            uint64_t mask = ~0ULL;
            if (i == common_words - 1 && common_bits % 64 != 0) {
                mask = (1ULL << (common_bits % 64)) - 1;
            }
            bits[i] |= (other.bits[i] & mask);
        }
        return *this;
    }

    dynamic_bitset &operator &= (const dynamic_bitset &other) {
        std::size_t common_bits = std::min(n_bits, other.n_bits);
        std::size_t common_words = (common_bits + 63) / 64;
        for (std::size_t i = 0; i < common_words; ++i) {
            uint64_t mask = ~0ULL;
            if (i == common_words - 1 && common_bits % 64 != 0) {
                mask = (1ULL << (common_bits % 64)) - 1;
            }
            bits[i] = (bits[i] & ~mask) | (bits[i] & other.bits[i] & mask);
        }
        return *this;
    }

    dynamic_bitset &operator ^= (const dynamic_bitset &other) {
        std::size_t common_bits = std::min(n_bits, other.n_bits);
        std::size_t common_words = (common_bits + 63) / 64;
        for (std::size_t i = 0; i < common_words; ++i) {
            uint64_t mask = ~0ULL;
            if (i == common_words - 1 && common_bits % 64 != 0) {
                mask = (1ULL << (common_bits % 64)) - 1;
            }
            bits[i] ^= (other.bits[i] & mask);
        }
        return *this;
    }

    dynamic_bitset &operator <<= (std::size_t n) {
        if (n == 0) return *this;
        std::size_t old_n_bits = n_bits;
        n_bits += n;
        std::size_t old_words = (old_n_bits + 63) / 64;
        std::size_t new_words = (n_bits + 63) / 64;
        
        std::vector<uint64_t> new_bits(new_words, 0);
        std::size_t word_shift = n / 64;
        std::size_t bit_shift = n % 64;
        
        for (std::size_t i = 0; i < old_words; ++i) {
            if (bit_shift == 0) {
                if (i + word_shift < new_words)
                    new_bits[i + word_shift] = bits[i];
            } else {
                if (i + word_shift < new_words)
                    new_bits[i + word_shift] |= (bits[i] << bit_shift);
                if (i + word_shift + 1 < new_words)
                    new_bits[i + word_shift + 1] |= (bits[i] >> (64 - bit_shift));
            }
        }
        bits = std::move(new_bits);
        clean_unused_bits();
        return *this;
    }

    dynamic_bitset &operator >>= (std::size_t n) {
        if (n >= n_bits) {
            n_bits = 0;
            bits.clear();
            return *this;
        }
        
        std::size_t word_shift = n / 64;
        std::size_t bit_shift = n % 64;
        
        std::size_t old_words = (n_bits + 63) / 64;
        std::vector<uint64_t> new_bits((n_bits - n + 63) / 64, 0);
        std::size_t new_n_bits = n_bits - n;
        std::size_t new_words = (new_n_bits + 63) / 64;

        for (std::size_t i = 0; i < new_words; ++i) {
            if (bit_shift == 0) {
                new_bits[i] = bits[i + word_shift];
            } else {
                new_bits[i] = (bits[i + word_shift] >> bit_shift);
                if (i + word_shift + 1 < old_words) {
                    new_bits[i] |= (bits[i + word_shift + 1] << (64 - bit_shift));
                }
            }
        }
        
        n_bits = new_n_bits;
        bits = std::move(new_bits);
        clean_unused_bits();
        return *this;
    }

    dynamic_bitset &set() {
        for (auto &b : bits) b = ~0ULL;
        clean_unused_bits();
        return *this;
    }

    dynamic_bitset &flip() {
        for (auto &b : bits) b = ~b;
        clean_unused_bits();
        return *this;
    }

    dynamic_bitset &reset() {
        for (auto &b : bits) b = 0;
        return *this;
    }
};

#endif
