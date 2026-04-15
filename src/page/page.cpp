//
// Created by 松鼠 on 2026/3/31.
//
#include "page.h"




uint64_t GetPageCellNum(const uint8_t* data) {
    const uint8_t* target;
    if (isFirstPage(data))
        target = data + 103;
    else
        target = data + 3;
    return target[0] << 8 | target[1];
}

bool isFirstPage(const uint8_t* data) {
    const char* s = reinterpret_cast<const char*>(data);
    std::string res(s, 6);
    // std::cout << res << std::endl;
    if (res == "SQLite")
        return true;

    return false;
}

std::vector<uint16_t> GetCellPointerArr(const uint8_t* data) {
    uint16_t table_num = GetPageCellNum(data);
    std::vector<uint16_t> p_arr;
    int init_pos = 0;
    // 判断是否是first page
    if (isFirstPage(data))
        init_pos = 100;

    // Cell Pointer在page中的起始偏移量
    int offset = 0;
    if (data[init_pos] == 0x0a || data[init_pos] == 0x0d)
        // leaf b-tree page，b-tree page header is 8 bytes
            offset = 8;
    else
        // interior b-tree page，b-tree page header is 12 bytes
            offset = 12;

    for (int i = 0; i < table_num; i++) {
        const uint8_t* buffer = data + init_pos + offset + i * 2;
        p_arr.push_back(buffer[0] << 8 | buffer[1]);
    }

    return p_arr;
}

uint16_t GetPageSize(std::ifstream& database_file) {
    database_file.seekg(16);

    char buffer[2];
    database_file.read(buffer, 2);
    return static_cast<uint8_t>(buffer[0]) << 8 | static_cast<uint8_t>(buffer[1]);
}

uint64_t GetRootPageNumOfIndex() {

}

// page number从1开始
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
            // std::cout << "root_page_length: " << root_page_length << std::endl;
            res = GetValueFromBinary8(data + root_page_offset);
            // std::cout << "res: " << res << std::endl;
            break;
        } else {
            continue;
        }
    }

    return res;
}

// 从page1中获取所有index的信息
std::vector<IndexInfo> GetAllIndexInfo(const uint8_t* data) {
    auto cell_ptrs = GetCellPointerArr(data);
    auto bytes = 0;
    std::vector<IndexInfo> res;

    for (int i = 0; i < cell_ptrs.size(); i++) {
        auto offset = cell_ptrs[i];
        // 将offset 移动到 record
        for (int j = 0; j < 2; j++) {
            GetVarintValue(data + offset, &bytes);
            offset += bytes;
        }

        // 从header获取各个列数据的大小
        std::vector<uint64_t> col_len;
        GetColSize(data + offset, col_len);
        if (col_len.size() < 5) {
            continue;
        }

        // 将offset推进到body
        int64_t header_size = GetVarintValue(data + offset, &bytes);
        offset += header_size;

        // 取type字段的值
        auto type_size = col_len[0];
        std::string type_value(reinterpret_cast<const char*>(data + offset), type_size);
        if (type_value != "index")
            continue;

        // 取rootpage
        auto rootpage_size = col_len[3];
        // std::cout << rootpage_size << std::endl;
        offset = offset + col_len[0] + col_len[1] + col_len[2];
        auto root_page_number = GetValueFromBinary(data + offset, rootpage_size);


        // 取create index的sql
        auto sql_size = col_len[4];
        offset = offset + col_len[3];
        std::string sql(reinterpret_cast<const char*>(data + offset), sql_size);
        // std::cout << sql << std::endl;
        CreateIndexParser p;
        p.Parse(sql);
        res.push_back({p.GetTableName(), p.GetFieldNames(), root_page_number});
    }
    return res;
}

// 传入first page和表名 返回这张表的column list
std::vector<std::string> GetColNamesFromSchema(const uint8_t* data, std::string tablename) {
    auto cell_ptrs = GetCellPointerArr(data);
    auto bytes = 0;
    std::vector<std::string> res;

    for (int i = 0; i< cell_ptrs.size(); i++) {
        auto offset = cell_ptrs[i];
        // 将offset 移动到 record
        for (int j = 0; j < 2; j++) {
            GetVarintValue(data + offset, &bytes);
            offset += bytes;
        }

        // 从header获取各个列数据的大小
        std::vector<uint64_t> col_len;
        GetColSize(data + offset, col_len);
        if (col_len.size() < 5) {
            continue;
        }

        // 将offset推进到body
        int64_t header_size = GetVarintValue(data + offset, &bytes);
        offset += header_size;

        // 取表名
        auto tbl_name_size = col_len[2];
        offset = offset + col_len[0] + col_len[1];
        std::string tbl_name(reinterpret_cast<const char*>(data + offset), tbl_name_size);
        if (tbl_name == tablename) {
            offset = offset + col_len[2] + col_len[3];
            auto sql_size = col_len[4];
            std::string sql(reinterpret_cast<const char*>(data + offset), sql_size);

            // 解析create sql 取字段list
            CreateTableParser p;
            if (!p.Parse(sql)) {
                continue;
            }
            res = p.GetFieldNames();
            break;
        } else {
            continue;
        }
    }

    return res;
}

// data：cell record的地址
int64_t GetSerialTypeByIndex(const uint8_t* data, int index) {
    assert(index > 0);
    int offset = 0;
    int bytes;
    for (int i = 0; i < index; i++) {
        GetVarintValue(data + offset, &bytes);
        offset += bytes;
    }

    return GetVarintValue(data + offset, &bytes);
}

// data：cell的地址
// index：列的序号，从1开始
std::string GetValuesOfColFromCell(const uint8_t* data, int index) {
    assert(index > 0);
    std::string res;

    int bytes;
    int offset = 0;
    // 移动offset到record
    for (int i = 0; i < 2; i++) {
        GetVarintValue(data + offset, &bytes);
        offset += bytes;
    }

    // 获取Serial Type和列值的偏移量
    auto st = GetSerialTypeByIndex(data + offset, index);
    auto col_offset = GetColOffsetFromCellRecord(data + offset, index);
    if (st == 0) {
        if (index == 1) {
            res = std::to_string(GetRowidFromCell(data));
        }
    } else if (st == 1) {
        res = std::to_string(GetValueFromBinary8(data + offset + col_offset));
    } else if (st == 2) {
        res = std::to_string(GetValueFromBinary16(data + offset + col_offset));
    } else if (st == 3) {
        res = std::to_string(GetValueFromBinary24(data + offset + col_offset));
    } else if (st == 4) {
        res = std::to_string(GetValueFromBinary32(data + offset + col_offset));
    } else if (st == 5) {
        res = std::to_string(GetValueFromBinary48(data + offset + col_offset));
    } else if (st == 6) {
        res = std::to_string(GetValueFromBinary64(data + offset + col_offset));
    } else if (st >= 13 && st % 2 == 1 ) {
        res = GetValueFromBinaryString(data + offset + col_offset, GetContentSizeThroughSerialType(st));
    }

    return res;
}

// data：cell record的地址
int GetColOffsetFromCellRecord(const uint8_t* data, int index) {
    // col value相对于record的偏移量
    int64_t col_offset = 0;
    int offset = 0;
    int bytes = 0;

    std::vector<uint64_t> size_;
    // 推进col_offset到body
    col_offset += GetVarintValue(data + offset, &bytes);
    offset += bytes;
    for (int i = 0; i < index - 1; i++) {
        int64_t type_code = GetVarintValue(data + offset, &bytes);
        col_offset += GetContentSizeThroughSerialType(type_code);
        offset += bytes;
    }

    return col_offset;
}

int GetPageType(const uint8_t* data) {
    int pos = isFirstPage(data) ? 100 : 0;
    auto flag = data[pos];
    if (flag == 0x02) {
        return InteriorIndexPage;
    } else if (flag == 0x05) {
        return InteriorTablePage;
    } else if (flag == 0x0a) {
        return LeafIndexPage;
    } else if (flag == 0x0d) {
        return LeafTablePage;
    } else {
        std::cout << "page type error" << std::endl;
        exit(1);
    }
}

// data: cell的起始地址
void GetInteriorTablePageCellValue(const uint8_t* data, uint32_t& pointer, int64_t& key) {
    int bytes = 0;
    pointer = GetValueFromBinary32(data);
    key = GetVarintValue(data + 4, &bytes);
}


// data: page的起始地址
std::vector<uint32_t> GetInteriorTablePagePointers(const uint8_t *data) {
    std::vector<uint32_t> pointers;
    uint32_t rightmost_ptr = GetValueFromBinary32(data + 8);
    auto cellptrs = GetCellPointerArr(data);
    for (auto& cp : cellptrs) {
        uint32_t p;
        int64_t k;
        GetInteriorTablePageCellValue(data + cp, p, k);
        pointers.push_back(p);
    }

    pointers.push_back(rightmost_ptr);
    return pointers;
}

// 获取cell的rowid
int64_t GetRowidFromCell(const uint8_t* data) {
    int bytes = 0;
    GetVarintValue(data, &bytes);

    return GetVarintValue(data + bytes, &bytes);
}

// IndexKey的三目运算规则定义
std::strong_ordering IndexKey::operator<=>(const IndexKey& other) const {
    // col number 必须一致
    assert(keys_.size() == other.keys_.size());

    // 先比较vector
    for (int i = 0; i < keys_.size(); i++) {
        if (other.keys_[i] != keys_[i]) {
            return keys_[i] <=> other.keys_[i];
        } else {
            continue;
        }
    }
    // 再比较
    if (rowid_ != other.rowid_) {
        return rowid_ <=> other.rowid_;
    }

    // 全部一致
    return std::strong_ordering::equal;
}

std::vector<std::string> IndexKey::GetKeys() {
    return keys_;
}

int64_t IndexKey::GetRowid() {
    return rowid_;
}

// data: cell的起始地址
IndexKey GetKeyFromLeafIndexPageCell(uint8_t* data) {
    int bytes = 0;
    GetVarintValue(data, &bytes);
    return ParseIndexKeyFromRecord(data + bytes);
}

// data: cell的起始地址
IndexKey GetKeyFromInteriorIndexPageCell(uint8_t* data) {
    int bytes = 0;
    auto res = GetVarintValue(data + 4, &bytes);
    return ParseIndexKeyFromRecord(data + 4 + bytes);
}

// data: record的起始地址
IndexKey ParseIndexKeyFromRecord(uint8_t* data) {
    std::vector<std::string> values;
    int bytes = 0;
    int64_t header_size = GetVarintValue(data, &bytes);
    // std::cout << "header_size " << header_size << std::endl;
    int st_offset = bytes;
    int col_offset = header_size;
    // std::cout << "print start" << std::endl;

    int test_headersize = header_size;
    int test_stoffset = bytes;
    int test_coloffset = header_size;

    int colnum = 0;
    while (st_offset < header_size) {
        auto st = GetVarintValue(data + st_offset, &bytes);

        auto s_size = GetContentSizeThroughSerialType(st);
        std::string res;
        if (st == 0) {
            res = "";
        } else if (st == 1) {
            res = std::to_string(GetValueFromBinary8(data +  col_offset));
        } else if (st == 2) {
            res = std::to_string(GetValueFromBinary16(data + col_offset));
        } else if (st == 3) {
            res = std::to_string(GetValueFromBinary24(data + col_offset));
        } else if (st == 4) {
            res = std::to_string(GetValueFromBinary32(data + col_offset));
        } else if (st == 5) {
            res = std::to_string(GetValueFromBinary48(data + col_offset));
        } else if (st == 6) {
            res = std::to_string(GetValueFromBinary64(data + col_offset));
        } else if (st >= 12 && st % 2 == 0) {
            res = GetValueFromBinaryString(data + col_offset, GetContentSizeThroughSerialType(st));
        }else if (st >= 13 && st % 2 == 1 ) {
            res = GetValueFromBinaryString(data + col_offset, GetContentSizeThroughSerialType(st));
        }

        colnum++;
        // std::cout << "st: " << st  << " value: " << res << " colnum: " << colnum << std::endl;


        values.push_back(res);
        st_offset += bytes;
        col_offset += s_size;
    }
    // std::cout << "total col number:" << colnum << std::endl;
    // assert(!values.empty());
    // for (int i = 0; i < values.size(); i++) {
    //     std::cout << values[i] << ";";
    // }
    // std::cout << std::endl;
    IndexKey ik(std::vector<std::string>(values.begin(), values.end() - 1), std::stoll(values[values.size() - 1]));
    return ik;
}

uint32_t GetLeftPointerFromIndexPageCell(uint8_t* data) {
    return GetValueFromBinary32(data);
}

int equalLocationOfTableLeafCell(uint8_t* data, std::vector<uint16_t> cell_ptrs, int64_t rowid) {
    int left = 0, right = cell_ptrs.size();
    while (left < right) {
        int mid = left + (right - left) / 2;
        if (GetRowidFromTableLeafCell(data + cell_ptrs[mid]) < rowid) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    if (GetRowidFromTableLeafCell(data + cell_ptrs[left]) == rowid)
        return left;
    else
        return -1;
}

int64_t GetRowidFromTableLeafCell(uint8_t* data) {
    int bytes = 0;
    GetVarintValue(data, &bytes);
    return GetVarintValue(data + bytes, &bytes);
}

int64_t GetRowidFromTableInteriorCell(uint8_t* data) {
    int bytes = 0;
    GetVarintValue(data, &bytes);
    return GetVarintValue(data + bytes, &bytes);
}