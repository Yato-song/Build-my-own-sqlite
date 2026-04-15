//
// Created by 松鼠 on 2026/3/30.
//
#include<algorithm>
#include <cctype>
#include "../../include/utils.h"

// 获取一个string的最后一个单词
std::string GetLastStr(std::string str) {
    if (str.size() == 0)
        return "";
    std::reverse(str.begin(), str.end());
    auto it = str.begin();
    while (it != str.end() && *it != ' ') {
        it++;
    }

    std::string res(str.begin(), it);
    std::reverse(res.begin(), res.end());

    return res;
}

int64_t GetValueFromBinary(const uint8_t* data, uint64_t len) {
    if (len == 0) {
        return 0;
    }

    uint64_t res = 0;
    for (uint64_t i = 0; i < len; i++) {
        res = (res << 8) | data[i];
    }

    // 对不足 8 字节的整数执行符号扩展
    if (len < 8 && (data[0] & 0x80) != 0) {
        res |= (~0ULL) << (len * 8);
    }

    return static_cast<int64_t>(res);
}


int16_t GetValueFromBinary8(const uint8_t* data) {
    uint8_t res = 0;
    for (int i = 0; i < 1; i++) {
        auto v = data[i];
        res = res << 8 | v;
    }
    return static_cast<int16_t>(static_cast<int8_t>(res));
}
int16_t GetValueFromBinary16(const uint8_t* data) {
    uint16_t res = 0;
    for (int i = 0; i < 2; i++) {
        auto v = data[i];
        res = res << 8 | v;
    }
    return static_cast<int16_t>(res);
}

int32_t GetValueFromBinary24(const uint8_t* data) {
    uint32_t res = 0;
    for (int i = 0; i < 3; i++) {
        auto v = data[i];
        res = res << 8 | v;
    }
    res &= 0xFFFFFF;
    if (res & 0x800000) {
        res |= 0xFF000000; // 高8位填1
    }
    return static_cast<int32_t>(res);
}

int32_t GetValueFromBinary32(const uint8_t* data) {
    uint32_t res = 0;
    for (int i = 0; i < 4; i++) {
        auto v = data[i];
        res = res << 8 | v;
    }
    return static_cast<int32_t>(res);
}

int64_t GetValueFromBinary48(const uint8_t* data) {
    uint64_t res = 0;

    // 累加 6 个字节
    for (int i = 0; i < 6; i++) {
        res = (res << 8) | data[i];
    }

    // 检查符号位（bit 47）
    if (res & 0x800000000000) {  // 48-bit 的最高位
        res |= 0xFFFF000000000000; // 高 16 位填 1，符号扩展
    }

    return static_cast<int64_t>(res);
}

int64_t GetValueFromBinary64(const uint8_t* data) {
    uint64_t res = 0;
    for (int i = 0; i < 8; i++) {
        auto v = data[i];
        res = res << 8 | v;
    }
    return static_cast<int64_t>(res);
}

std::string GetValueFromBinaryString(const uint8_t* data, uint64_t len) {
    std::string s(reinterpret_cast<const char*>(data), len);
    return s;
}

// 去除首尾的空格，tab，换行，回车等空白字符
std::string Trim(const std::string& s) {
    size_t left = 0;
    while (left < s.size() && std::isspace(static_cast<unsigned char>(s[left]))) {
        left++;
    }

    if (left == s.size()) {
        return "";
    }

    size_t right = s.size() - 1;
    while (right > left && std::isspace(static_cast<unsigned char>(s[right]))) {
        right--;
    }

    return s.substr(left, right - left + 1);
}

// 转大写
std::string ToLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return s;
}

