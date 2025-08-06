// === protocol.hpp ===

#ifndef PROTOCOL_HPP_
#define PROTOCOL_HPP_

// === Protocol Message Tags ===
#define FILE_TRANSFER_START "[FILE_START]"
#define FILE_TRANSFER_END   "[FILE_END]"
#define FILE_TRANSFER_META  "[FILE_META]"  // Filename and size info

// === Network Limits and Padding ===
enum : unsigned {
    MAX_IP_PACK_SIZE = 512,   // Max IP packet size
    MAX_NICKNAME     = 16,    // Max username size
    PADDING          = 24     // Reserved padding
};

#endif // PROTOCOL_HPP_

