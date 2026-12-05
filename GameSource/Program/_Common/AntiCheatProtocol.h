#ifndef FLYFF_ANTICHEAT_PROTOCOL_H
#define FLYFF_ANTICHEAT_PROTOCOL_H

// Anti-cheat phase 2: session heartbeat and client integrity reports.
// Shared by the WorldServer (AntiCheatHeartbeat.h) and the client
// (Neuz/AntiCheatClient.cpp). Standard C++ only, so both sides and the unit
// tests compile it unchanged.
//
// Flow (all over the existing game connection):
//   1. Join: the server sends a random 32-byte session key.
//   2. Every IntervalSec the server sends a challenge: sequence number + 16 random bytes.
//   3. The client answers with a Report and
//        mac = HMAC-SHA256(sessionKey, Serialize(challenge, report)).
//   4. The server checks the MAC, the deadline, and the report contents. It decides;
//      the client only reports.
//
// This is a filter on top of the server-side checks, not a replacement: the key
// travels over the game connection, so a determined cheater can rebuild the
// answer. It stops modified clients and bots that don't run the real client.

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace FlyffAntiCheat {

// ---------------------------------------------------------------------------
// SHA-256 (FIPS 180-4) and HMAC-SHA256 (RFC 2104).
// ---------------------------------------------------------------------------
class Sha256 {
public:
    Sha256() { Reset(); }
    void Reset()
    {
        static const uint32_t init[8] = { 0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
                                          0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u };
        std::memcpy(h_, init, sizeof(h_));
        len_ = 0; used_ = 0;
    }
    void Update(const void* data, size_t n)
    {
        const uint8_t* p = (const uint8_t*)data;
        len_ += (uint64_t)n;
        while (n) {
            const size_t take = (64 - used_) < n ? (64 - used_) : n;
            std::memcpy(buf_ + used_, p, take);
            used_ += take; p += take; n -= take;
            if (used_ == 64) { Block(buf_); used_ = 0; }
        }
    }
    void Final(uint8_t out[32])
    {
        const uint64_t bits = len_ * 8;
        const uint8_t pad = 0x80;
        Update(&pad, 1);
        const uint8_t zero = 0;
        while (used_ != 56) Update(&zero, 1);
        uint8_t l[8];
        for (int i = 0; i < 8; ++i) l[i] = (uint8_t)(bits >> (56 - 8 * i));
        Update(l, 8);
        for (int i = 0; i < 8; ++i) {
            out[4 * i] = (uint8_t)(h_[i] >> 24); out[4 * i + 1] = (uint8_t)(h_[i] >> 16);
            out[4 * i + 2] = (uint8_t)(h_[i] >> 8); out[4 * i + 3] = (uint8_t)h_[i];
        }
        Reset();
    }
    static void Hash(const void* data, size_t n, uint8_t out[32]) { Sha256 s; s.Update(data, n); s.Final(out); }

private:
    static uint32_t R(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
    void Block(const uint8_t* b)
    {
        static const uint32_t k[64] = {
            0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
            0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
            0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
            0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
            0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
            0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
            0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
            0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u };
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) w[i] = (uint32_t)b[4*i] << 24 | (uint32_t)b[4*i+1] << 16 | (uint32_t)b[4*i+2] << 8 | b[4*i+3];
        for (int i = 16; i < 64; ++i) {
            const uint32_t s0 = R(w[i-15], 7) ^ R(w[i-15], 18) ^ (w[i-15] >> 3);
            const uint32_t s1 = R(w[i-2], 17) ^ R(w[i-2], 19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        uint32_t a = h_[0], bb = h_[1], c = h_[2], d = h_[3], e = h_[4], f = h_[5], g = h_[6], h = h_[7];
        for (int i = 0; i < 64; ++i) {
            const uint32_t t1 = h + (R(e, 6) ^ R(e, 11) ^ R(e, 25)) + ((e & f) ^ (~e & g)) + k[i] + w[i];
            const uint32_t t2 = (R(a, 2) ^ R(a, 13) ^ R(a, 22)) + ((a & bb) ^ (a & c) ^ (bb & c));
            h = g; g = f; f = e; e = d + t1; d = c; c = bb; bb = a; a = t1 + t2;
        }
        h_[0] += a; h_[1] += bb; h_[2] += c; h_[3] += d; h_[4] += e; h_[5] += f; h_[6] += g; h_[7] += h;
    }
    uint32_t h_[8];
    uint64_t len_;
    uint8_t buf_[64];
    size_t used_;
};

inline void HmacSha256(const uint8_t* key, size_t keyLen, const void* msg, size_t msgLen, uint8_t out[32])
{
    uint8_t k[64] = {};
    if (keyLen > 64) Sha256::Hash(key, keyLen, k); else std::memcpy(k, key, keyLen);
    uint8_t ipad[64], opad[64];
    for (int i = 0; i < 64; ++i) { ipad[i] = (uint8_t)(k[i] ^ 0x36); opad[i] = (uint8_t)(k[i] ^ 0x5c); }
    uint8_t inner[32];
    Sha256 s;
    s.Update(ipad, 64); s.Update(msg, msgLen); s.Final(inner);
    s.Update(opad, 64); s.Update(inner, 32); s.Final(out);
}

// Constant-time comparison for MACs.
inline bool SameBytes(const uint8_t* a, const uint8_t* b, size_t n)
{
    uint8_t d = 0;
    for (size_t i = 0; i < n; ++i) d |= (uint8_t)(a[i] ^ b[i]);
    return d == 0;
}

// ---------------------------------------------------------------------------
// Messages
// ---------------------------------------------------------------------------
const uint16_t kProtocolVersion = 1;
const size_t kKeyBytes = 32, kNonceBytes = 16, kHashBytes = 32, kMacBytes = 32;
const size_t kMaxForeignNames = 4, kMaxNameChars = 48;

struct Challenge {
    uint32_t seq = 0;
    uint8_t nonce[kNonceBytes] = {};
};

// What the client reports. Every field is covered by the MAC.
struct Report {
    uint16_t version = kProtocolVersion;
    uint32_t seq = 0;                       // echoes Challenge::seq
    uint8_t exeHash[kHashBytes] = {};       // SHA-256 of the running client exe file
    uint8_t dataHash[kHashBytes] = {};      // SHA-256 over the checked data files (in a fixed order)
    uint32_t tickMs = 0;                    // GetTickCount() - session start, as the client sees it
    uint32_t perfMs = 0;                    // QueryPerformanceCounter time since session start, in ms
    uint8_t debugger = 0;                   // bit 0: IsDebuggerPresent, bit 1: remote debugger
    uint16_t foreignModules = 0;            // loaded DLLs outside the game folder and Windows folders
    std::vector<std::string> foreignNames;  // up to kMaxForeignNames file names, each <= kMaxNameChars
};

// Canonical bytes for the MAC (little-endian, fixed field order, length-prefixed names).
inline std::vector<uint8_t> Serialize(const Challenge& c, const Report& r)
{
    std::vector<uint8_t> b;
    auto u8 = [&](uint8_t v) { b.push_back(v); };
    auto u16 = [&](uint16_t v) { u8((uint8_t)v); u8((uint8_t)(v >> 8)); };
    auto u32 = [&](uint32_t v) { u16((uint16_t)v); u16((uint16_t)(v >> 16)); };
    auto raw = [&](const uint8_t* p, size_t n) { b.insert(b.end(), p, p + n); };
    raw((const uint8_t*)"FAC2", 4);
    u32(c.seq); raw(c.nonce, kNonceBytes);
    u16(r.version); u32(r.seq);
    raw(r.exeHash, kHashBytes); raw(r.dataHash, kHashBytes);
    u32(r.tickMs); u32(r.perfMs); u8(r.debugger); u16(r.foreignModules);
    const size_t n = r.foreignNames.size() < kMaxForeignNames ? r.foreignNames.size() : kMaxForeignNames;
    u8((uint8_t)n);
    for (size_t i = 0; i < n; ++i) {
        const std::string& s = r.foreignNames[i];
        const size_t len = s.size() < kMaxNameChars ? s.size() : kMaxNameChars;
        u8((uint8_t)len); raw((const uint8_t*)s.data(), len);
    }
    return b;
}

inline void ComputeMac(const uint8_t key[kKeyBytes], const Challenge& c, const Report& r, uint8_t mac[kMacBytes])
{
    const std::vector<uint8_t> b = Serialize(c, r);
    HmacSha256(key, kKeyBytes, b.data(), b.size(), mac);
}

inline std::string Hex(const uint8_t* p, size_t n)
{
    static const char* d = "0123456789abcdef";
    std::string s; s.reserve(n * 2);
    for (size_t i = 0; i < n; ++i) { s += d[p[i] >> 4]; s += d[p[i] & 15]; }
    return s;
}

} // namespace FlyffAntiCheat

#endif
