//
// Created by 松鼠 on 2026/3/30.
//
#include "btree.h"

std::vector<std::vector<std::string>> SelectExecutor::GetSelectResult() {
    // 初始化基本信息
    InitBaseInfo();

    // 拿到表的root_page
    auto root_page = GetRootPageNumOfTable(GetDBFilePage(1).data(), baseinfo_.table_name_);

    // 从root_page递归遍历整颗btree，将结果存储在res中
    ScanTableBTree(root_page);

    return res;
}

void SelectExecutor::InitBaseInfo() {
    parser_.Parse(sql_);
    baseinfo_.table_name_ = parser_.GetTableName();
    baseinfo_.cols_ = parser_.GetFieldNames();
    baseinfo_.where_c_ = parser_.GetWhereColumn();
    baseinfo_.where_v_ = parser_.GetWhereValue();

    // 获取表的所有列
    auto all_cols = GetColNamesFromSchema(GetDBFilePage(1).data(), baseinfo_.table_name_);
    for (auto& c : baseinfo_.cols_) {
        for (int i = 0; i < all_cols.size(); ++i) {
            if (c == all_cols[i]) {
                baseinfo_.col_index_[c] = i + 1;
            }
        }
    }

    if (parser_.HasWhereClause()) {
        for (int i = 0; i < all_cols.size(); ++i) {
            if (baseinfo_.where_c_ == all_cols[i]) {
                baseinfo_.w_index_ = i + 1;
                break;
            }
        }
    }
}

std::vector<uint8_t> SelectExecutor::GetDBFilePage(int page_num) {
    assert(page_num > 0);
    std::ifstream database_file(filename_, std::ios::binary);
    auto page_size = GetPageSize(database_file);
    std::vector<uint8_t> buffer(page_size);
    database_file.seekg((page_num - 1) * page_size);
    database_file.read(reinterpret_cast<char*>(buffer.data()), page_size);

    return buffer;
}

// 递归遍历table的每一个page
void SelectExecutor::ScanTableBTree(uint64_t page_num) {
    // 将page读入内存
    auto v = GetDBFilePage(page_num);
    auto buffer = v.data();

    // 边界条件： 该page为leaf page
    if (GetPageType(buffer) == LeafTablePage) {
        // 读cell中数据 return
        auto cell_ptrs = GetCellPointerArr(buffer);
        for (auto& ptr : cell_ptrs) {
            // 判断where条件
            if (parser_.HasWhereClause()) {
                assert(baseinfo_.w_index_ > 0);
                auto v = GetValuesOfColFromCell(buffer + ptr, baseinfo_.w_index_);
                if (v != parser_.GetWhereValue()) {
                    continue;
                }
            }

            // 满足
            std::vector<std::string> row;
            for (auto &c : baseinfo_.cols_) {
                auto c_index = baseinfo_.col_index_[c];
                auto v = GetValuesOfColFromCell(buffer + ptr, c_index);
                row.emplace_back(v);
            }
            res.emplace_back(row);
        }

        return;
    }

    // 处理当前节点：取出所有pointer
    auto pointers = GetInteriorTablePagePointers(buffer);

    // 递归每一个子节点
    for (auto& ptr : pointers) {
        ScanTableBTree(ptr);
    }
}