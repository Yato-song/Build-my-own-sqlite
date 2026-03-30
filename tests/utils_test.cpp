//
// Created by 松鼠 on 2026/3/30.
//
#include "../include/utils.h"

#include <assert.h>
#include <iostream>
#include <string>

void test_GetLastStr();
void test_GetValueFromBinary();

int main() {
    test_GetLastStr();
    test_GetValueFromBinary();
}

void test_GetLastStr() {
    std::string str = "select * from apples";
    assert(GetLastStr(str) == "apples");

    std::string str1 = "";
    assert(GetLastStr(str1) == "");

    std::string str2 = "where are you from";
    assert(GetLastStr(str2) == "from");
}

void test_GetValueFromBinary() {
    extern uint64_t GetValueFromBinary(uint8_t* data, uint64_t len);

    uint8_t empty[] = {};
    assert(GetValueFromBinary(empty, 0) == 0);

    uint8_t one_byte[] = {0x7F};
    assert(GetValueFromBinary(one_byte, 1) == 127);

    uint8_t two_bytes[] = {0x01, 0x00};
    assert(GetValueFromBinary(two_bytes, 2) == 256);

    uint8_t leading_zeros[] = {0x00, 0x00, 0x01};
    assert(GetValueFromBinary(leading_zeros, 3) == 1);

    uint8_t four_bytes[] = {0x12, 0x34, 0x56, 0x78};
    assert(GetValueFromBinary(four_bytes, 4) == 0x12345678ULL);

    uint8_t eight_bytes_max[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    assert(GetValueFromBinary(eight_bytes_max, 8) == 0xFFFFFFFFFFFFFFFFULL);
}
