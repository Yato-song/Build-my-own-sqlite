//
// Created by 松鼠 on 2026/3/30.
//
#include "btree.h"

std::vector<std::vector<std::string>> SelectExecutor::GetSelectResult() {
    // 初始化基本信息
    InitBaseInfo();

    // 判断是否走索引
    bool flag = false;
    int index_rootpage = 0;
    auto index_info = GetAllIndexInfo(GetDBFilePage(1).data());
    for (auto& i : index_info) {
        if (i.tablename_ == baseinfo_.table_name_ && i.cols_ == std::vector<std::string>{baseinfo_.where_c_}) {
            flag = true;
            index_rootpage = i.rootpage_;
            break;
        }
    }

    // 拿到表的root_page
    auto table_rootpage = GetRootPageNumOfTable(GetDBFilePage(1).data(), baseinfo_.table_name_);

    if (!flag) {
        ScanTableBTree(table_rootpage);
    } else {
        // std::cout << "Scan by Index: " << std::endl;
        IndexScanner s(filename_, index_rootpage, baseinfo_.where_v_);
        auto rowids = s.GetRowIdlist();
        for (auto& rowid : rowids) {
            std::cout << rowid << std::endl;
        }
        ScanTableBTreeUseIndex(table_rootpage, rowids);
    }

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
void SelectExecutor::ScanTableBTree(uint32_t page_num) {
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
                auto vv = GetValuesOfColFromCell(buffer + ptr, baseinfo_.w_index_);
                if (vv != parser_.GetWhereValue()) {
                    continue;
                }
            }

            // 满足
            std::vector<std::string> row;
            for (auto &c : baseinfo_.cols_) {
                auto c_index = baseinfo_.col_index_[c];
                auto vv = GetValuesOfColFromCell(buffer + ptr, c_index);
                row.emplace_back(vv);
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

void SelectExecutor::ScanTableBTreeUseIndex(uint32_t page_num, std::vector<int64_t> rowids) {
    // 边界条件：leaf节点或者rowids为空
    if (rowids.empty()) return;
    // leaf节点
    auto v = GetDBFilePage(page_num);
    auto buffer = v.data();
    if (GetPageType(buffer) == LeafTablePage) {
        auto cell_ptrs = GetCellPointerArr(buffer);
        // 二分查找每个rowid所在的cell， 并读取结果
        for (auto &rowid : rowids) {
            auto l = equalLocationOfTableLeafCell(buffer, cell_ptrs, rowid);
            // 不可能没找到
            assert(l != -1);

            // 取select字段的值
            std::vector<std::string> row;
            for (auto &c : baseinfo_.cols_) {
                auto c_index = baseinfo_.col_index_[c];
                auto vv = GetValuesOfColFromCell(buffer + cell_ptrs[l], c_index);
                row.emplace_back(vv);
            }
            res.emplace_back(row);
        }
        return;
    }

    // 找出需要遍历的子树
    auto cell_ptrs = GetCellPointerArr(buffer);
    std::map<int, std::vector<int64_t>> m;
    std::vector<int64_t> upper;
    for (auto& ptr : cell_ptrs) {
        uint32_t l_pointer = 0;
        int64_t key = 0;
        GetInteriorTablePageCellValue(buffer + ptr, l_pointer, key);
        upper.push_back(key);
    }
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
            auto pointer = GetValueFromBinary32(buffer + 8);
            ScanTableBTreeUseIndex(pointer, it -> second);
            continue;
        }

        ScanTableBTreeUseIndex(GetValueFromBinary32(buffer + cell_ptrs[it -> first]), it -> second);
    }
}


std::vector<uint8_t> IndexScanner::GetDBFilePage(int page_num) {
    assert(page_num > 0);
    std::ifstream database_file(filename_, std::ios::binary);
    auto page_size = GetPageSize(database_file);
    std::vector<uint8_t> buffer(page_size);
    database_file.seekg((page_num - 1) * page_size);
    database_file.read(reinterpret_cast<char*>(buffer.data()), page_size);

    return buffer;
}

void IndexScanner::PrintIndexLeafPageInfo(int page_num) {
    // 将page读入内存
    auto v = GetDBFilePage(page_num);
    auto buffer = v.data();

    auto cell_ptrs = GetCellPointerArr(buffer);
    for (auto& ptr : cell_ptrs) {
        auto key = GetKeyFromLeafIndexPageCell(buffer + ptr);
        std::cout << "key: " << key.GetKeys()[0] << " rowid: " << key.GetRowid() << std::endl;
    }
}

void IndexScanner::ScanIndexBTree(uint32_t page_num) {
    // 将page读入内存
    auto v = GetDBFilePage(page_num);
    auto buffer = v.data();

    IndexKey ik(std::vector<std::string>{where_value_}, INT64_MIN);
    IndexKey ik1(std::vector<std::string>{where_value_}, INT64_MAX);
    auto cell_ptrs = GetCellPointerArr(buffer);
    // 边界条件： 读取到index leaf page
    if (GetPageType(buffer) == LeafIndexPage) {
        // 遍历所有cell 获取满足条件的rowid
        for (auto& ptr : cell_ptrs) {
            auto key = GetKeyFromLeafIndexPageCell(buffer + ptr);
            if (key.GetKeys() == ik.GetKeys()) {
                rowid_.push_back(key.GetRowid());
            }
        }
        return;
    }

    // 处理当前节点： 二分查找要遍历哪些子树
    std::vector<IndexKey> all_keys;
    for (auto& ptr : cell_ptrs) {
        // std::cout << "key: " << GetKeyFromInteriorIndexPageCell(buffer + ptr).GetKeys()[0] << " rowid: " << GetKeyFromInteriorIndexPageCell(buffer + ptr).GetRowid() << std::endl;
        IndexKey k = GetKeyFromInteriorIndexPageCell(buffer + ptr);
        all_keys.push_back(k);
    }
    std::vector<uint32_t> pointers;
    int left = lower_bound(all_keys, ik);
    int right = upper_bound(all_keys, ik1);

    assert(left <= right);

    // 按升序遍历btree
    if (left == right && right == all_keys.size()) {
        // pointers.push_back(GetValueFromBinary32(buffer + 8));
        ScanIndexBTree(GetValueFromBinary32(buffer + 8));
    } else if (left < right && right == all_keys.size()) {
        for (int i = left; i < cell_ptrs.size(); i++) {
            //pointers.push_back(GetValueFromBinary32(buffer + cell_ptrs[i]));
            ScanIndexBTree(GetValueFromBinary32(buffer + cell_ptrs[i]));
            IndexKey k = GetKeyFromInteriorIndexPageCell(buffer + cell_ptrs[i]);
            if (k.GetKeys() == ik.GetKeys()) {
                rowid_.push_back(k.GetRowid());
            }
        }
        ScanIndexBTree(GetValueFromBinary32(buffer + 8));
    } else {
        for (int i = left; i <= right; i++) {
            // pointers.push_back(GetValueFromBinary32(buffer + cell_ptrs[i]));
            ScanIndexBTree(GetValueFromBinary32(buffer + cell_ptrs[i]));
            IndexKey k = GetKeyFromInteriorIndexPageCell(buffer + cell_ptrs[i]);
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
