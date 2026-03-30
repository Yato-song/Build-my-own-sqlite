#include <fstream>
#include <iostream>
#include <vector>
#include <unordered_map>
#include <string>
#include <algorithm>
#include <cassert>

#include "utils.h"
#include "varint.h"

// func declare
uint16_t GetPageSize(std::ifstream& database_file);
uint16_t GetTableNumber(const uint8_t* data);
uint64_t GetPageCellNum(const uint8_t* data);
std::vector<uint16_t> GetCellPointerArr(const uint8_t* data);
uint64_t GetSizeOfRecord(std::ifstream& database_file, uint16_t offset);
std::vector<std::string> GetTableNamesFromSchema(const uint8_t* data);
uint64_t GetRootPageNumOfTable(const uint8_t* data, std::string tablename);
uint64_t GetTableCount(std::string file, std::string tablename);

int main(int argc, char* argv[]) {
    // Flush after every std::cout / std::cerr
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    // You can use print statements as follows for debugging, they'll be visible when running tests.
    // std::cerr << "Logs from your program will appear here" << std::endl;

    if (argc != 3) {
        std::cerr << "Expected two arguments" << std::endl;
        return 1;
    }

    std::string database_file_path = argv[1];
    std::string command = argv[2];

    if (command == ".dbinfo") {
        std::ifstream database_file(database_file_path, std::ios::binary);
        if (!database_file.is_open()) {
            std::cerr << "Failed to open the database file" << std::endl;
            return 1;
        }

        auto page_size = GetPageSize(database_file);
        std::cout << "database page size: " << page_size << std::endl;
        char buffer[page_size];
        database_file.seekg(0);
        database_file.read(buffer, page_size);

        std::cout << "number of tables: " << GetTableNumber(reinterpret_cast<uint8_t*>(buffer)) << std::endl;
    }

    else if (command == ".tables") {
        std::ifstream database_file(database_file_path, std::ios::binary);

        auto page_size = GetPageSize(database_file);
        char buffer[page_size];
        database_file.seekg(0);
        database_file.read(buffer, page_size);


        // 打印所有表名
        auto res = GetTableNamesFromSchema(reinterpret_cast<uint8_t*>(buffer));
        for (auto& r : res) {
            std::cout << r << " ";
        }
        //std::cout << std::endl;
        // std::cout << "test" << std::endl;
    }

    else {
        std::string tablename = GetLastStr(command);
        // std::cout << tablename << std::endl;
        auto c = GetTableCount(database_file_path, tablename);
        std::cout << c << std::endl;
    }

    return 0;
}

uint16_t GetPageSize(std::ifstream& database_file) {
    database_file.seekg(16);

    char buffer[2];
    database_file.read(buffer, 2);
    return static_cast<uint8_t>(buffer[0]) << 8 | static_cast<uint8_t>(buffer[1]);
}

uint16_t GetTableNumber(const uint8_t* data) {
    auto buffer = data + 103;

    uint16_t table_num = buffer[0] << 8 | buffer[1];

    //std::cout << "number of tables: " << table_num << std::endl;
    return table_num;
}

uint64_t GetPageCellNum(const uint8_t* data) {
    auto target = data + 3;
    return target[0] << 8 | target[1];
}

std::vector<uint16_t> GetCellPointerArr(const uint8_t* data) {
    uint16_t table_num = GetTableNumber(data);
    std::vector<uint16_t> p_arr;

    // Cell Pointer在page中的起始便宜量
    int offset = 0;
    if (data[100] == 0x0a || data[100] == 0x0d)
        // leaf b-tree page，b-tree page header is 8 bytes
        offset = 8;
    else
        // interior b-tree page，b-tree page header is 12 bytes
        offset = 12;

    for (int i = 0; i < table_num; i++) {
        const uint8_t* buffer = data + 100 + offset + i * 2;
        p_arr.push_back(buffer[0] << 8 | buffer[1]);
    }

    return p_arr;
}

uint64_t GetSizeOfRecord(std::ifstream& database_file, uint16_t offset) {
    uint16_t page_size = GetPageSize(database_file);
    char buffer[page_size];
    database_file.read(buffer, page_size);

    int bytes_read = 0;
    uint64_t record_size = GetVarintValue(reinterpret_cast<uint8_t*>(buffer) + offset, &bytes_read);

    std::cout << "bytes read: " << bytes_read << std::endl;
    return record_size;
}




// data：page中的数据
// page_size：data的长度
std::vector<std::string> GetTableNamesFromSchema(const uint8_t* data) {
    std::vector<std::string> res;

    //获取cell pointer数组
    auto cell_ptrs= GetCellPointerArr(data);

    // 遍历每一个ptr，找到cell中的tbl_name的值
    for (int i = 0; i < cell_ptrs.size(); i++) {
        // step1: 获取每个cell的record format的起始位置
        auto rf_offset = cell_ptrs[i];
        for (int j = 0; j < 2; j++) {
            int bytes = 0;
            GetVarintValue(data + rf_offset, &bytes);
            rf_offset += bytes;
        }

        // step2: 获取record format header的长度
        int byte = 0;
        auto header_size = GetVarintValue(data + rf_offset, &byte);
        auto body_offset = rf_offset + header_size;

        // step3: 获取body中各个字段的长度
        std::vector<uint64_t> col_lens;
        GetColSize(data + rf_offset, col_lens);

        // step4: 获取第三个字段tbl_name的值
        auto tbl_name_offset = body_offset + col_lens[0] + col_lens[1];
        auto tbl_name_length = col_lens[2];

        auto tbl_name_value = std::string(reinterpret_cast<const char*>(data + tbl_name_offset), tbl_name_length);
        res.push_back(tbl_name_value);
    }

    return res;
}


uint64_t GetRootPageNumOfTable(const uint8_t* data, std::string tablename) {
     uint64_t res = 0;

    //获取cell pointer数组
    auto cell_ptrs= GetCellPointerArr(data);

    // 遍历每一个ptr，找到cell中的tbl_name和root page的值
    for (int i = 0; i < cell_ptrs.size(); i++) {
        // step1: 获取每个cell的record format的起始位置
        auto rf_offset = cell_ptrs[i];
        for (int j = 0; j < 2; j++) {
            int bytes = 0;
            GetVarintValue(data + rf_offset, &bytes);
            rf_offset += bytes;
        }

        // step2: 获取record format header的长度
        int byte = 0;
        auto header_size = GetVarintValue(data + rf_offset, &byte);
        auto body_offset = rf_offset + header_size;

        // step3: 获取body中各个字段的长度
        std::vector<uint64_t> col_lens;
        GetColSize(data + rf_offset, col_lens);

        // step4: 获取字段tbl_name 和 root_page的值
        auto tbl_name_offset = body_offset + col_lens[0] + col_lens[1];
        auto tbl_name_length = col_lens[2];
        auto tbl_name_value = std::string(reinterpret_cast<const char*>(data + tbl_name_offset), tbl_name_length);
        // std::cout << tbl_name_value << std::endl;
        if (tbl_name_value == tablename) {
            // 匹配到了对应的表名
            auto root_page_offset = body_offset + col_lens[0] + col_lens[1] + col_lens[2];
            auto root_page_length = col_lens[3];
            // std::cout <<
            res = GetValueFromBinary(data + root_page_offset, root_page_length);
            // std::cout << "res: " << res << std::endl;
            break;
        } else {
            continue;
        }
    }

    return res;
}

uint64_t GetTableCount(std::string file, std::string tablename) {
    //uint64_t root_page = GetRootPageNumOfTable(data, tablename);
    std::ifstream database_file(file, std::ios::binary);
    auto page_size = GetPageSize(database_file);
    uint8_t buffer[page_size];
    database_file.seekg(0);
    database_file.read(reinterpret_cast<char*>(buffer), page_size);

    auto root_page = GetRootPageNumOfTable(buffer, tablename);
    // std::cout << "target table root page num: " <<root_page << std::endl;
    assert(root_page > 0);
    database_file.seekg((root_page - 1) * page_size, std::ios::beg);
    database_file.read(reinterpret_cast<char*>(buffer), page_size);

    auto num = GetPageCellNum(buffer);

    return num;
}