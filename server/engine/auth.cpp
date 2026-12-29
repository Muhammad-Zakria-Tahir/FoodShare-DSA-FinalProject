#include "engine/auth.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

bool generate_random_bytes(uint8_t* out, int count) {
    if (out == nullptr || count <= 0) {
        return false;
    }
    // OpenSSL returns 1 on success.
    return RAND_bytes(out, count) == 1;
}

bool generate_salt(uint8_t out_salt[16]) {
    return generate_random_bytes(out_salt, 16);
}

bool hash_password(const std::string& password,
                   const uint8_t salt[16],
                   uint8_t out_hash[32]) {
    if (salt == nullptr || out_hash == nullptr) {
        return false;
    }

    // Glue the 16-byte salt in front of the password.
    // Same password + different salt produces a completely different hash.
    std::string combined;
    combined.assign((const char*)salt, 16);
    combined += password;

    unsigned int hash_len = 0;
    int ok = EVP_Digest(
        combined.data(),
        combined.size(),
        out_hash,
        &hash_len,
        EVP_sha256(),
        nullptr
    );

    // Wipe the temporary copy of the password from memory.
    OPENSSL_cleanse(&combined[0], combined.size());

    return ok == 1 && hash_len == 32;
}

bool verify_password(const std::string& password,
                     const uint8_t saved_salt[16],
                     const uint8_t saved_hash[32]) {
    uint8_t computed[32] = {};
    if (!hash_password(password, saved_salt, computed)) {
        return false;
    }

    // CRYPTO_memcmp checks all 32 bytes instead of stopping at the first mismatch.
    return CRYPTO_memcmp(computed, saved_hash, 32) == 0;
}

std::string generate_session_token() {
    // 16 random bytes -> 32 hex characters (2 characters per byte).
    uint8_t raw[16] = {};
    if (!generate_random_bytes(raw, 16)) {
        return "";
    }

    const char hex_digits[] = "0123456789abcdef";
    std::string token;
    token.reserve(32);

    for (int i = 0; i < 16; i++) {
        uint8_t value = raw[i];
        token += hex_digits[value / 16]; // First hex digit
        token += hex_digits[value % 16]; // Second hex digit
    }

    return token;
}
