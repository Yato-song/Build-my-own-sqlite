//
// Created by 松鼠 on 2026/3/30.
//
#include<algorithm>
#include "../../include/utils.h"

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

uint64_t GetValueFromBinary(const uint8_t* data, uint64_t len) {
    uint64_t res = 0;
    for (int i = 0; i < len; i++) {
        auto v = data[i];
        res = res << 8 | v;
    }

    return res;
}