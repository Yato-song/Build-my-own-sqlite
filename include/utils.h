//
// Created by 松鼠 on 2026/3/30.
//

#ifndef SQLITE_STARTER_CPP_UTILS_H
#define SQLITE_STARTER_CPP_UTILS_H

#include <string>
#include <cstdint>
#include <vector>
#include <cassert>

std::string GetLastStr(std::string str);


// 解析8-bit twos-complement integer
int16_t GetValueFromBinary8(const uint8_t* data);
// 解析big-endian 16-bit twos-complement integer
int16_t GetValueFromBinary16(const uint8_t* data);
// 解析big-endian 24-bit twos-complement integer
int32_t GetValueFromBinary24(const uint8_t* data);
// 解析big-endian 32-bit twos-complement integer
int32_t GetValueFromBinary32(const uint8_t* data);
// 解析big-endian 48-bit twos-complement integer
int64_t GetValueFromBinary48(const uint8_t* data);
// 解析big-endian 64-bit twos-complement integer
int64_t GetValueFromBinary64(const uint8_t* data);
// 解析string
std::string GetValueFromBinaryString(const uint8_t* data, uint64_t len);


std::string Trim(const std::string& s);

std::string ToLower(std::string s);

class SimpleSelectParser {
public:
    // 解析简单 SQL：SELECT col1, col2 FROM table [;]
    bool Parse(const std::string& sql);
    // 返回解析出的表名，仅在 Parse() 返回 true 后有效
    const std::string& GetTableName() const;
    // 返回解析出的字段名列表，仅在 Parse() 返回 true 后有效
    const std::vector<std::string>& GetFieldNames() const;

private:
    std::string table_name_;
    std::vector<std::string> field_names_;
};

class CreateTableParser {
public:
    // 解析 CREATE TABLE 语句，提取表名与字段名（按定义顺序）
    bool Parse(const std::string& sql);
    // 返回解析出的表名，仅在 Parse() 返回 true 后有效
    const std::string& GetTableName() const;
    // 返回解析出的字段名列表，仅在 Parse() 返回 true 后有效
    const std::vector<std::string>& GetFieldNames() const;

private:
    std::string table_name_;
    std::vector<std::string> field_names_;
};





#endif //SQLITE_STARTER_CPP_UTILS_H
