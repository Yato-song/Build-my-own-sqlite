//
// Created by 松鼠 on 2026/3/31.
//

#ifndef SQLITE_STARTER_CPP_PAGE_H
#define SQLITE_STARTER_CPP_PAGE_H

#include <compare>
#include <cstdint>
#include <fstream>
#include <ios>
#include <string>
#include <vector>

#include "utils.h"
#include "varint.h"

struct IndexInfo {
    std::string tablename_;
    std::vector<std::string> cols_;
    int64_t rootpage_;
};

enum class BTreePageType : uint8_t {
    InteriorIndex = 0x02,
    InteriorTable = 0x05,
    LeafIndex = 0x0a,
    LeafTable = 0x0d,
};

// 表示索引项中的复合键值以及对应的 rowid，用于索引比较与遍历。
class IndexKey {
public:
    IndexKey() = delete;
    IndexKey(std::vector<std::string> keys, int64_t rowid) : keys_(std::move(keys)), rowid_(rowid) {}

    std::strong_ordering operator<=>(const IndexKey& other) const;
    std::vector<std::string> GetKeys() const;
    int64_t GetRowid() const;

private:
    std::vector<std::string> keys_;
    int64_t rowid_;
};

// 封装 SQLite 数据库文件的基础读盘操作。
class DatabaseFile {
public:
    explicit DatabaseFile(std::string path);

    uint16_t PageSize() const;
    std::vector<uint8_t> ReadPage(uint32_t page_num) const;

private:
    std::string path_;
    mutable std::ifstream file_;
    mutable uint16_t page_size_ = 0;
};

// 提供对单个数据库页的只读视图，负责解析页头和 cell 指针信息。
class PageView {
public:
    explicit PageView(const uint8_t* data);

    bool IsFirstPage() const;
    BTreePageType Type() const;
    uint64_t CellCount() const;
    std::vector<uint16_t> CellPointers() const;
    uint32_t RightMostPointer() const;
    const uint8_t* Data() const;

private:
    size_t BTreeHeaderOffset() const;
    size_t CellPointerArrayOffset() const;

private:
    const uint8_t* data_;
};

// 提供对 SQLite record 的解析能力，按列暴露类型、偏移和列值。
class RecordView {
public:
    explicit RecordView(const uint8_t* data);

    std::vector<uint64_t> ColumnSizes() const;
    uint64_t HeaderSize() const;
    int64_t SerialTypeByIndex(int index) const;
    int ColumnOffset(int index) const;
    std::string ColumnValue(int index) const;
    int64_t ColumnInteger(int index) const;

private:
    const uint8_t* ColumnData(int index) const;

private:
    const uint8_t* data_;
};

// 表 B-Tree 叶子页中的 cell 视图，负责访问 rowid 和记录内容。
class TableLeafCellView {
public:
    explicit TableLeafCellView(const uint8_t* data);

    int64_t RowId() const;
    std::string ColumnValue(int index) const;
    RecordView Record() const;

private:
    const uint8_t* RecordData() const;

private:
    const uint8_t* data_;
};

// 表 B-Tree 内部页中的 cell 视图，负责访问左子指针和分隔键。
class TableInteriorCellView {
public:
    explicit TableInteriorCellView(const uint8_t* data);

    uint32_t LeftChild() const;
    int64_t Key() const;

private:
    const uint8_t* data_;
};

// 索引 B-Tree 叶子页中的 cell 视图，负责读取索引键。
class IndexLeafCellView {
public:
    explicit IndexLeafCellView(const uint8_t* data);

    IndexKey Key() const;

private:
    const uint8_t* RecordData() const;

private:
    const uint8_t* data_;
};

// 索引 B-Tree 内部页中的 cell 视图，负责读取左子指针和索引键。
class IndexInteriorCellView {
public:
    explicit IndexInteriorCellView(const uint8_t* data);

    uint32_t LeftChild() const;
    IndexKey Key() const;

private:
    const uint8_t* RecordData() const;

private:
    const uint8_t* data_;
};

// 表叶子页的页级视图，提供 cell 枚举和按 rowid 定位能力。
class TableLeafPageView {
public:
    explicit TableLeafPageView(const uint8_t* data);

    std::vector<TableLeafCellView> Cells() const;
    int FindCellIndexByRowId(int64_t rowid) const;

private:
    PageView page_;
};

// 表内部页的页级视图，提供子指针与分隔键访问能力。
class TableInteriorPageView {
public:
    explicit TableInteriorPageView(const uint8_t* data);

    std::vector<TableInteriorCellView> Cells() const;
    std::vector<uint32_t> ChildPointers() const;
    std::vector<int64_t> SeparatorKeys() const;

private:
    PageView page_;
};

// 索引叶子页的页级视图，提供索引 cell 枚举能力。
class IndexLeafPageView {
public:
    explicit IndexLeafPageView(const uint8_t* data);

    std::vector<IndexLeafCellView> Cells() const;

private:
    PageView page_;
};

// 索引内部页的页级视图，提供内部 cell 和最右子指针访问能力。
class IndexInteriorPageView {
public:
    explicit IndexInteriorPageView(const uint8_t* data);

    std::vector<IndexInteriorCellView> Cells() const;
    uint32_t RightMostPointer() const;

private:
    PageView page_;
};

// 基于第 1 页中的 sqlite_schema，提供表和索引元数据查询接口。
class SchemaCatalog {
public:
    explicit SchemaCatalog(const uint8_t* page_one_data);

    std::vector<std::string> TableNames() const;
    uint64_t TableRootPage(const std::string& tablename) const;
    std::vector<std::string> ColumnNames(const std::string& tablename) const;
    std::vector<IndexInfo> Indexes() const;

private:
    struct SchemaEntry {
        std::string type;
        std::string name;
        std::string table_name;
        int64_t root_page = 0;
        std::string sql;
    };

    std::vector<SchemaEntry> ReadEntries() const;
    SchemaEntry ParseEntry(uint16_t cell_offset) const;

private:
    PageView page_one_;
};

// 将索引记录解析为可比较的 IndexKey。
IndexKey ParseIndexKeyFromRecord(const uint8_t* data);

#endif //SQLITE_STARTER_CPP_PAGE_H
