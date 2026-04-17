//
// Created by 松鼠 on 2026/3/30.
//

#ifndef SQLITE_STARTER_CPP_BTREE_H
#define SQLITE_STARTER_CPP_BTREE_H
#include <string>
#include <fstream>
#include <unordered_map>
#include <map>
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
    int w_index_ = 0;
    // 列名与列序号(1开始)的对应关系
    std::unordered_map<std::string, int> col_index_;
}BaseInfo;

class SelectExecutor {
public:
    SelectExecutor() = delete;
    SelectExecutor(std::string filename, std::string sql)
        : filename_(std::move(filename)), sql_(std::move(sql)), db_(filename_) {}

    std::vector<std::vector<std::string>> GetSelectResult();
private:
    void InitBaseInfo();
    void ResetExecutionState();
    std::vector<uint8_t> GetDBFilePage(int page_num);
    void ScanTableBTree(uint32_t page_num);
    void ScanTableBTreeUseIndex(uint32_t page_num, std::vector<int64_t> rowids);
private:
    std::string filename_;
    std::string sql_;
    DatabaseFile db_;
    SimpleSelectParser parser_;
    // sql解析后的各个字段
    BaseInfo baseinfo_;
    // 存储查询结果
    std::vector<std::vector<std::string>> res;
};


class IndexScanner {
public:
    IndexScanner() = delete;
    IndexScanner(std::string filename, uint64_t root_page, std::string where_value)
        : filename_(std::move(filename)), root_page_(root_page), where_value_(std::move(where_value)), db_(filename_) {}

    std::vector<int64_t> GetRowIdlist();

    void PrintIndexLeafPageInfo(int page_num);
private:
    std::vector<uint8_t> GetDBFilePage(int page_num);
    void ScanIndexBTree(uint32_t page_num);
    int lower_bound(std::vector<IndexKey>& keys, IndexKey key);
    int upper_bound(std::vector<IndexKey>& keys, IndexKey key);
private:
    std::string filename_;
    uint64_t root_page_;
    std::string where_value_;
    DatabaseFile db_;

    std::vector<int64_t> rowid_;
};


#endif //SQLITE_STARTER_CPP_BTREE_H
