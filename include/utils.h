//
// Created by 松鼠 on 2026/3/30.
//

#ifndef SQLITE_STARTER_CPP_UTILS_H
#define SQLITE_STARTER_CPP_UTILS_H

#include <string>
#include <cstdint>

std::string GetLastStr(std::string str);

uint64_t GetValueFromBinary(const uint8_t* data, uint64_t len);



#endif //SQLITE_STARTER_CPP_UTILS_H