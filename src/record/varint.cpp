#include "../../include/varint.h"
#include <cassert>
#include <iostream>
#include <ostream>


// SQLite 的 varint 长度为 1 到 9 字节。
// 前 8 个字节的最高位表示是否还有后续字节。
// 前 8 个字节各提供 7 位有效数据。
// 如果用了第 9 个字节，它提供完整的 8 位数据。
std::uint64_t GetVarintValue(const std::uint8_t* data, int* bytesread) {
    if (bytesread != nullptr) {
        *bytesread = 0;
    } else {
        assert(false);
    }

    if (data == nullptr) {
        return 0;
    }

    std::uint64_t res = 0;
    // 解析前8字节
    for (int i = 0; i < 8; i++) {
        std::uint8_t byte = data[i];
        res = (res << 7) | (byte & 0x7F);
        (*bytesread)++;
        //std::cout << "bytesread: " << *bytesread << std::endl;
        if ((byte & 0x80) == 0) {
            return res;
        }
    }
    // 处理第9字节
    res = (res << 8) | data[8];
    (*bytesread)++;
    return res;
}

void GetColSize(const std::uint8_t* data, std::vector<uint64_t>& v) {
    int header_len_bytes = 0;
    const uint64_t header_size = GetVarintValue(data, &header_len_bytes);

    int offset = 0;
    while (header_len_bytes + offset < static_cast<int>(header_size)) {
        int value_len_bytes = 0;
        uint64_t type_code = GetVarintValue(data + header_len_bytes + offset, &value_len_bytes);
        v.push_back(GetContentSizeThroughSerialType(type_code));
        offset += value_len_bytes;
    }
}

// 先读取第一个 varint 的到record header的总长度
// 再在整个header范围内去解析各个type code
std::vector<uint64_t> GetSerialTypeCodes(const std::uint8_t* data) {
    std::vector<uint64_t> typecodes;
    GetColSize(data, typecodes);
    return typecodes;
}

uint64_t GetContentSizeThroughSerialType(uint64_t st) {
    if (st == 0) {
        return 0;
    }
    if (st == 1) {
        return 1;
    }
    if (st == 2){
        return 2;
    }
    if (st == 3) {
        return 3;
    }
    if (st == 4) {
        return 4;
    }
    if (st == 5) {
        return 6;
    }
    if (st == 6) {
        return 8;
    }
    if (st == 7) {
        return 8;
    }
    if (st == 8 || st == 9) {
        return 0;
    }
    if (st == 10 || st == 11) {
        return -1;
    }
    if (st >= 12 && st % 2 == 0) {
        return (st - 12) / 2;
    }
    if (st >= 13 && st % 2 == 1) {
        return (st - 13) / 2;
    }

    return 0;
}