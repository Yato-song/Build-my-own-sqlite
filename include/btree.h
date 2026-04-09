//
// Created by 松鼠 on 2026/3/30.
//

#ifndef SQLITE_STARTER_CPP_BTREE_H
#define SQLITE_STARTER_CPP_BTREE_H
#include <string>
#include <fstream>
#include <unordered_map>
#include "utils.h"
#include "page.h"

typedef struct BaseInfo {
    // 查询的tablename
    std::string table_name_;
    // 查询的列
    std::vector<std::string> cols_;
    // where条件中的列
    std::string where_c_;
    // where条件中的value
    std::string where_v_;
    // where条件中列
    int w_index_;
    // 列名与列序号(1开始)的对应关系
    std::unordered_map<std::string, int> col_index_;
}BaseInfo;

class SelectExecutor {
public:
    SelectExecutor() = delete;
    SelectExecutor(std::string filename, std::string sql) : filename_(filename), sql_(sql) {};

    std::vector<std::vector<std::string>> GetSelectResult();
private:
    void InitBaseInfo();
    std::vector<uint8_t> GetDBFilePage(int page_num);
    void ScanTableBTree(uint64_t page_num);
private:
    std::string filename_;
    std::string sql_;
    SimpleSelectParser parser_;
    // sql解析后的各个字段
    BaseInfo baseinfo_;
    // 存储查询结果
    std::vector<std::vector<std::string>> res;
};


#endif //SQLITE_STARTER_CPP_BTREE_H