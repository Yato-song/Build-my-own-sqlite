#include <fstream>
#include <iostream>
#include <vector>
#include <unordered_map>
#include <string>
#include <algorithm>
#include <cassert>
#include <unordered_map>

#include "utils.h"
#include "varint.h"
#include  "page.h"
#include "btree.h"

// func declare
uint64_t GetSizeOfRecord(std::ifstream& database_file, uint16_t offset);
std::vector<std::string> GetTableNamesFromSchema(const uint8_t* data);
uint64_t GetTableCount(std::string file, std::string tablename);
std::vector<std::vector<std::string>> GetColsValuesFromTb(std::string file, std::string sql);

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

        std::cout << "number of tables: " << GetPageCellNum(reinterpret_cast<uint8_t*>(buffer)) << std::endl;
    }

    else if (command == ".tables") {
        std::ifstream database_file(database_file_path, std::ios::binary);

        auto page_size = GetPageSize(database_file);
        char buffer[page_size];
        database_file.seekg(0);
        database_file.read(buffer, page_size);

        // test
        // auto aa = GetColNamesFromSchema(reinterpret_cast<uint8_t*>(buffer), "apples");
        // for (auto& a : aa) {
        //     std::cout << a << " ";
        // }
        // std::cout << std::endl;

        // 打印所有表名
        auto res = GetTableNamesFromSchema(reinterpret_cast<uint8_t*>(buffer));
        for (auto& r : res) {
            std::cout << r << " ";
        }
        //std::cout << std::endl;
        // std::cout << "test" << std::endl;
    }

    else {
        SimpleSelectParser parser;
        parser.Parse(command);
        if (parser.GetFieldNames().size() <= 0 || parser.GetTableName().size() == 0) {
            exit(1);
        } else if (parser.GetFieldNames().size() == 1 && parser.GetFieldNames()[0] == "count(*)") {
            // 计算count
            auto c = GetTableCount(database_file_path, parser.GetTableName());
            std::cout << c << std::endl;
        } else {
            // 简单select查询：select col1,col2 from apples
            // auto values = GetColsValuesFromTb(database_file_path, command);
            SelectExecutor select_executor(database_file_path, command);
            auto values = select_executor.GetSelectResult();
            // 打印结果
            for (int i = 0; i < values.size(); i++){
                auto r = values[i];
                for (int j = 0; j < r.size(); j++){
                    auto c = r[j];
                    std::cout << c ;
                    if (j < r.size() - 1) {
                        std::cout << "|";
                    }
                }
                if (i < values.size() - 1) {
                    std::cout << std::endl;
                }
            }
        }
    }

    return 0;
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

std::vector<std::vector<std::string>> GetColsValuesFromTb(std::string file, std::string sql) {
    std::vector<std::vector<std::string>> res;

    std::ifstream database_file(file, std::ios::binary);
    auto page_size = GetPageSize(database_file);
    uint8_t buffer[page_size];
    database_file.seekg(0);
    database_file.read(reinterpret_cast<char*>(buffer), page_size);

    // step1: 解析select sql
    SimpleSelectParser p1;
    p1.Parse(sql);
    auto tablename = p1.GetTableName();
    auto cols = p1.GetFieldNames();
    auto where_c = p1.GetWhereColumn();
    auto where_v = p1.GetWhereValue();

    // step2: 找到col对应的序号
    auto all_cols = GetColNamesFromSchema(buffer, tablename);
    std::unordered_map<std::string, int> col_index;
    for (auto& c : cols) {
        for (int i = 0; i < all_cols.size(); i++) {
            if (c == all_cols[i]) {
                col_index[c] = i + 1;
            }
        }
    }
    int w_index = 0;
    if (p1.HasWhereClause()) {
        for (int i = 0; i < all_cols.size(); i++) {
            if (where_c == all_cols[i]) {
                w_index = i + 1;
                break;
            }
        }
    }

    // step3: 拿到table所在的page
    auto root_page = GetRootPageNumOfTable(buffer, tablename);
    assert(root_page > 0);
    database_file.seekg((root_page - 1) * page_size, std::ios::beg);
    database_file.read(reinterpret_cast<char*>(buffer), page_size);

    // 循环读每行每列
    auto cell_ptrs = GetCellPointerArr(buffer);
    for (auto& ptr : cell_ptrs) {
        // 判断where条件
        if (p1.HasWhereClause()) {
            assert(w_index > 0);
            auto v = GetValuesOfColFromCell(buffer + ptr, w_index);
            if (v != p1.GetWhereValue()) {
                continue;
            }
        }

        // 满足
        std::vector<std::string> row;
        for (auto &c : cols) {
            auto c_index = col_index[c];
            auto v = GetValuesOfColFromCell(buffer + ptr, c_index);
            row.emplace_back(v);
        }
        res.emplace_back(row);
    }

    return res;
}