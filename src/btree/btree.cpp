//
// Created by 松鼠 on 2026/3/30.
//
#include "btree.h"

#include <iostream>

std::vector<std::vector<std::string>> SelectExecutor::GetSelectResult() {
    ResetExecutionState();
    // 初始化基本信息
    InitBaseInfo();

    auto page_one = GetDBFilePage(1);
    SchemaCatalog catalog(page_one.data());

    // 判断是否走索引
    bool flag = false;
    int index_rootpage = 0;
    auto index_info = catalog.Indexes();
    for (auto& i : index_info) {
        if (i.tablename_ == baseinfo_.table_name_ && i.cols_ == std::vector<std::string>{baseinfo_.where_c_}) {
            flag = true;
            index_rootpage = i.rootpage_;
            break;
        }
    }

    // 拿到表的root_page
    auto table_rootpage = catalog.TableRootPage(baseinfo_.table_name_);

    if (!flag) {
        ScanTableBTree(table_rootpage);
    } else {
        // std::cout << "Scan by Index: " << std::endl;
        IndexScanner s(filename_, index_rootpage, baseinfo_.where_v_);
        auto rowids = s.GetRowIdlist();
        ScanTableBTreeUseIndex(table_rootpage, rowids);
    }

    return res;
}

void SelectExecutor::ResetExecutionState() {
    baseinfo_ = BaseInfo{};
    res.clear();
}

void SelectExecutor::InitBaseInfo() {
    parser_.Parse(sql_);
    baseinfo_.table_name_ = parser_.GetTableName();
    baseinfo_.cols_ = parser_.GetFieldNames();
    baseinfo_.where_c_ = parser_.GetWhereColumn();
    baseinfo_.where_v_ = parser_.GetWhereValue();

    // 获取表的所有列
    auto page_one = GetDBFilePage(1);
    SchemaCatalog catalog(page_one.data());
    auto all_cols = catalog.ColumnNames(baseinfo_.table_name_);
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
    return db_.ReadPage(page_num);
}

// 递归遍历table的每一个page
void SelectExecutor::ScanTableBTree(uint32_t page_num) {
    // 将page读入内存
    auto v = GetDBFilePage(page_num);
    auto buffer = v.data();
    PageView page(buffer);

    // 边界条件： 该page为leaf page
    if (page.Type() == BTreePageType::LeafTable) {
        // 读cell中数据 return
        TableLeafPageView leaf_page(buffer);
        for (const auto& cell : leaf_page.Cells()) {
            // 判断where条件
            if (parser_.HasWhereClause()) {
                assert(baseinfo_.w_index_ > 0);
                auto vv = cell.ColumnValue(baseinfo_.w_index_);
                if (vv != parser_.GetWhereValue()) {
                    continue;
                }
            }

            // 满足
            std::vector<std::string> row;
            for (auto &c : baseinfo_.cols_) {
                auto c_index = baseinfo_.col_index_[c];
                auto vv = cell.ColumnValue(c_index);
                row.emplace_back(vv);
            }
            res.emplace_back(row);
        }

        return;
    }

    // 处理当前节点：取出所有pointer
    auto pointers = TableInteriorPageView(buffer).ChildPointers();

    // 递归每一个子节点
    for (auto& ptr : pointers) {
        ScanTableBTree(ptr);
    }
}

void SelectExecutor::ScanTableBTreeUseIndex(uint32_t page_num, std::vector<int64_t> rowids) {
    // 边界条件：leaf节点或者rowids为空
    if (rowids.empty()) return;
    // leaf节点
    auto v = GetDBFilePage(page_num);
    auto buffer = v.data();
    PageView page(buffer);
    if (page.Type() == BTreePageType::LeafTable) {
        TableLeafPageView leaf_page(buffer);
        auto cells = leaf_page.Cells();
        // 二分查找每个rowid所在的cell， 并读取结果
        for (auto &rowid : rowids) {
            auto l = leaf_page.FindCellIndexByRowId(rowid);
            // 不可能没找到
            assert(l != -1);

            // 取select字段的值
            std::vector<std::string> row;
            for (auto &c : baseinfo_.cols_) {
                auto c_index = baseinfo_.col_index_[c];
                auto vv = cells[l].ColumnValue(c_index);
                row.emplace_back(vv);
            }
            res.emplace_back(row);
        }
        return;
    }

    // 找出需要遍历的子树
    TableInteriorPageView interior_page(buffer);
    auto cells = interior_page.Cells();
    std::map<int, std::vector<int64_t>> m;
    auto upper = interior_page.SeparatorKeys();
    for (auto& v : rowids) {
        auto it = std::lower_bound(upper.begin(), upper.end(), v);
        if (it == upper.end()) {
            m[upper.size()].push_back(v);
            continue;
        }
        int index = it - upper.begin();
        m[index].push_back(v);
    }
    // 遍历子树
    for (auto it = m.begin(); it != m.end(); ++it) {
        if (it->first == upper.size()) {
            // 获取right-most pointer
            auto pointer = interior_page.ChildPointers().back();
            ScanTableBTreeUseIndex(pointer, it -> second);
            continue;
        }

        ScanTableBTreeUseIndex(cells[it->first].LeftChild(), it -> second);
    }
}


std::vector<uint8_t> IndexScanner::GetDBFilePage(int page_num) {
    return db_.ReadPage(page_num);
}

void IndexScanner::PrintIndexLeafPageInfo(int page_num) {
    // 将page读入内存
    auto v = GetDBFilePage(page_num);
    auto buffer = v.data();

    for (const auto& cell : IndexLeafPageView(buffer).Cells()) {
        auto key = cell.Key();
        std::cout << "key: " << key.GetKeys()[0] << " rowid: " << key.GetRowid() << std::endl;
    }
}

void IndexScanner::ScanIndexBTree(uint32_t page_num) {
    // 将page读入内存
    auto v = GetDBFilePage(page_num);
    auto buffer = v.data();
    PageView page(buffer);

    IndexKey ik(std::vector<std::string>{where_value_}, INT64_MIN);
    IndexKey ik1(std::vector<std::string>{where_value_}, INT64_MAX);
    // 边界条件： 读取到index leaf page
    if (page.Type() == BTreePageType::LeafIndex) {
        // 遍历所有cell 获取满足条件的rowid
        for (const auto& cell : IndexLeafPageView(buffer).Cells()) {
            auto key = cell.Key();
            if (key.GetKeys() == ik.GetKeys()) {
                rowid_.push_back(key.GetRowid());
            }
        }
        return;
    }

    // 处理当前节点： 二分查找要遍历哪些子树
    IndexInteriorPageView interior_page(buffer);
    std::vector<IndexKey> all_keys;
    for (const auto& cell : interior_page.Cells()) {
        all_keys.push_back(cell.Key());
    }

    // std::cout << "begin binary search here" << std::endl;
    int left = lower_bound(all_keys, ik);
    int right = upper_bound(all_keys, ik1);

    assert(left <= right);

    // 按升序遍历btree
    if (left == right && right == all_keys.size()) {
        ScanIndexBTree(interior_page.RightMostPointer());
    } else if (left < right && right == all_keys.size()) {
        auto cells = interior_page.Cells();
        for (int i = left; i < cells.size(); i++) {
            ScanIndexBTree(cells[i].LeftChild());
            IndexKey k = cells[i].Key();
            if (k.GetKeys() == ik.GetKeys()) {
                rowid_.push_back(k.GetRowid());
            }
        }
        ScanIndexBTree(interior_page.RightMostPointer());
    } else {
        auto cells = interior_page.Cells();
        for (int i = left; i <= right; i++) {
            ScanIndexBTree(cells[i].LeftChild());
            IndexKey k = cells[i].Key();
            if (k.GetKeys() == ik.GetKeys()) {
                rowid_.push_back(k.GetRowid());
            }
        }
    }
}

std::vector<int64_t> IndexScanner::GetRowIdlist() {
    ScanIndexBTree(root_page_);
    return rowid_;
}

// 二分查找 >=key的下界
int IndexScanner::lower_bound(std::vector<IndexKey>& keys, IndexKey key) {
    int left = 0, right = keys.size();

    while (left < right) {
        int mid = left + (right - left) / 2;
        if (keys[mid] < key) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }

    return left;
}

int IndexScanner::upper_bound(std::vector<IndexKey>& keys, IndexKey key) {
    int left = 0, right = keys.size();

    while (left < right) {
        int mid = left + (right - left) / 2;
        if (keys[mid] > key) {
            right = mid;
        } else {
            left = mid + 1;
        }
    }

    return left;
}
