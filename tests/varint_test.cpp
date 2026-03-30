#include <cassert>
#include <cstdint>
#include <iostream>

#include "../include/varint.h"

void TestGetVarintValue();
void TestGetSerialTypeCodes();
void TestGetColSize();

int main() {


    TestGetVarintValue();
    TestGetSerialTypeCodes();
    TestGetColSize();
    return 0;
}

void TestGetVarintValue() {
    int bytesread = 0;

    const std::uint8_t arr1[] = {0x78};
    assert(GetVarintValue(arr1, &bytesread) == 120);
    assert(bytesread == 1);

    const std::uint8_t arr2[] = {0x81, 0x47};
    assert(GetVarintValue(arr2, &bytesread) == 199);
    assert(bytesread == 2);

    const std::uint8_t one_byte[] = {0x7f};
    assert(GetVarintValue(one_byte, &bytesread) == 127);
    assert(bytesread == 1);

    const std::uint8_t two_bytes[] = {0x81, 0x00};
    assert(GetVarintValue(two_bytes, &bytesread) == 128);
    assert(bytesread == 2);

    const std::uint8_t three_bytes[] = {0x81, 0x80, 0x00};
    assert(GetVarintValue(three_bytes, &bytesread) == 16384);
    assert(bytesread == 3);

    const std::uint8_t nine_bytes[] = {
        0x81, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0xff};
    assert(GetVarintValue(nine_bytes, &bytesread) == 144115188075856127ULL);
    assert(bytesread == 9);

    assert(GetVarintValue(nullptr, &bytesread) == 0);
    assert(bytesread == 0);
}

void TestGetSerialTypeCodes() {
    const std::uint8_t seven_bytes[] = {
        0x07, 0x17, 0x1b, 0x1b, 0x01, 0x81, 0x47, 0x47
    };
    auto t_codes = GetSerialTypeCodes(seven_bytes);
    for (auto& x : t_codes) {
        std::cout << x << " ";
    }
    std::cout << std::endl;
}

void TestGetColSize() {
    const std::uint8_t one_byte_codes[] = {0x05, 0x01, 0x02, 0x03, 0x04};
    std::vector<uint64_t> col_sizes;
    GetColSize(one_byte_codes, col_sizes);
    assert(col_sizes.size() == 4);
    assert(col_sizes[0] == 1);
    assert(col_sizes[1] == 2);
    assert(col_sizes[2] == 3);
    assert(col_sizes[3] == 4);

    const std::uint8_t mixed_varint_codes[] = {0x06, 0x81, 0x47, 0x81, 0x00, 0x7f};
    std::vector<uint64_t> mixed;
    GetColSize(mixed_varint_codes, mixed);
    assert(mixed.size() == 3);
    assert(mixed[0] == 199);
    assert(mixed[1] == 128);
    assert(mixed[2] == 127);
}
