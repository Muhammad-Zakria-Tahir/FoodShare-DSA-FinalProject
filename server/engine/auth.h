#pragma once

#include <cstdint>
#include <string>

// Generates `count` random bytes using OpenSSL. Returns true on success.
bool generate_random_bytes(uint8_t* out, int count);

// Generates a random 16-byte salt for a new user account.
bool generate_salt(uint8_t out_salt[16]);

// Hashes (16-byte salt + password) with SHA-256 into a 32-byte hash.
// Uses OpenSSL's EVP_Digest system library.
bool hash_password(const std::string& password,
                   const uint8_t salt[16],
                   uint8_t out_hash[32]);

// Checks if a typed password matches the saved salt and hash.
bool verify_password(const std::string& password,
                     const uint8_t saved_salt[16],
                     const uint8_t saved_hash[32]);

// Generates a random 32-character lowercase hex session token.
// Returns an empty string on failure.
std::string generate_session_token();
