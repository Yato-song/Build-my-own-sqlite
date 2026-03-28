#pragma once

#include <cstdint>
#include <vector>


// 解析并返回varint的值，并记录读取的字节数
std::uint64_t GetVarintValue(const std::uint8_t* data, int* bytesread);

// 解析一组 varint: 第一个 varint 是总长度, 不写入结果
void GetColSize(const std::uint8_t* data, std::vector<uint64_t>& v);

// 解析cell header中的Serial Type Codes
std::vector<uint64_t> GetSerialTypeCodes(const std::uint8_t* data);

// 根据type code 获取字段长度
uint64_t GetContentSizeThroughSerialType(uint64_t st);