// === crypto.hpp ===

#ifndef CRYPTO_HPP
#define CRYPTO_HPP

#include <openssl/aes.h>
#include <openssl/sha.h>
#include <string>
#include <cstring>
#include <sstream>
#include <iomanip>

// Hash a password using SHA-256 and return the hex string
std::string hash_password(const std::string& password) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*>(password.c_str()), password.length(), hash);

    std::stringstream ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    return ss.str();
}

// AES-256 key (must be 32 bytes = 256 bits)
const std::string ENCRYPTION_KEY = "01234567890123456789012345678901";

// Encrypt plaintext using AES-256 ECB mode
std::string aes_encrypt(const std::string& plaintext) {
    AES_KEY enc_key;
    AES_set_encrypt_key(reinterpret_cast<const unsigned char*>(ENCRYPTION_KEY.c_str()), 256, &enc_key);

    size_t padding = AES_BLOCK_SIZE - (plaintext.size() % AES_BLOCK_SIZE);
    std::string padded = plaintext + std::string(padding, static_cast<char>(padding));

    std::string ciphertext(padded.size(), '\0');
    for (size_t i = 0; i < padded.size(); i += AES_BLOCK_SIZE) {
        AES_encrypt(reinterpret_cast<const unsigned char*>(padded.c_str() + i),
                    reinterpret_cast<unsigned char*>(&ciphertext[i]), &enc_key);
    }
    return ciphertext;
}

// Decrypt ciphertext using AES-256 ECB mode
std::string aes_decrypt(const std::string& ciphertext) {
    AES_KEY dec_key;
    AES_set_decrypt_key(reinterpret_cast<const unsigned char*>(ENCRYPTION_KEY.c_str()), 256, &dec_key);

    std::string padded(ciphertext.size(), '\0');
    for (size_t i = 0; i < ciphertext.size(); i += AES_BLOCK_SIZE) {
        AES_decrypt(reinterpret_cast<const unsigned char*>(ciphertext.c_str() + i),
                    reinterpret_cast<unsigned char*>(&padded[i]), &dec_key);
    }

    // Remove padding (last byte tells how many bytes to remove)
    size_t pad = static_cast<size_t>(padded[padded.size() - 1]);
    return padded.substr(0, padded.size() - pad);
}

#endif // CRYPTO_HPP

