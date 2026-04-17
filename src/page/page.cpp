//
// Created by 松鼠 on 2026/3/31.
//
#include "page.h"

#include <cassert>
#include <stdexcept>

namespace {

constexpr size_t kDatabaseHeaderSize = 100;
constexpr size_t kFirstPageCellCountOffset = 103;
constexpr size_t kOtherPageCellCountOffset = 3;
constexpr size_t kLeafPageHeaderSize = 8;
constexpr size_t kInteriorPageHeaderSize = 12;

// 按 serial type 解码单列数据，统一转成字符串表示。
std::string DecodeSerialValue(const uint8_t* data, int64_t serial_type) {
    if (serial_type == 0) {
        return "";
    }
    if (serial_type == 1) {
        return std::to_string(GetValueFromBinary8(data));
    }
    if (serial_type == 2) {
        return std::to_string(GetValueFromBinary16(data));
    }
    if (serial_type == 3) {
        return std::to_string(GetValueFromBinary24(data));
    }
    if (serial_type == 4) {
        return std::to_string(GetValueFromBinary32(data));
    }
    if (serial_type == 5) {
        return std::to_string(GetValueFromBinary48(data));
    }
    if (serial_type == 6) {
        return std::to_string(GetValueFromBinary64(data));
    }
    if (serial_type >= 12) {
        return GetValueFromBinaryString(data, GetContentSizeThroughSerialType(serial_type));
    }
    return "";
}

}

// 先比较索引列，再比较 rowid，匹配 SQLite 索引项的排序语义。
std::strong_ordering IndexKey::operator<=>(const IndexKey& other) const {
    assert(keys_.size() == other.keys_.size());
    for (size_t i = 0; i < keys_.size(); i++) {
        if (keys_[i] != other.keys_[i]) {
            return keys_[i] <=> other.keys_[i];
        }
    }
    if (rowid_ != other.rowid_) {
        return rowid_ <=> other.rowid_;
    }
    return std::strong_ordering::equal;
}

// 返回索引键中的列值部分。
std::vector<std::string> IndexKey::GetKeys() const {
    return keys_;
}

// 返回索引项携带的 rowid。
int64_t IndexKey::GetRowid() const {
    return rowid_;
}

DatabaseFile::DatabaseFile(std::string path) : path_(std::move(path)), file_(path_, std::ios::binary) {}

// 读取数据库文件头中的页大小字段。
uint16_t DatabaseFile::PageSize() const {
    if (page_size_ != 0) {
        return page_size_;
    }

    assert(file_.is_open());
    file_.clear();
    file_.seekg(16);
    char buffer[2];
    file_.read(buffer, 2);
    page_size_ = static_cast<uint8_t>(buffer[0]) << 8 | static_cast<uint8_t>(buffer[1]);
    return page_size_;
}

// 按页号读取完整页内容，页号从 1 开始。
std::vector<uint8_t> DatabaseFile::ReadPage(uint32_t page_num) const {
    assert(page_num > 0);
    const auto page_size = PageSize();
    std::vector<uint8_t> buffer(page_size);
    assert(file_.is_open());
    file_.clear();
    file_.seekg(static_cast<std::streamoff>(page_num - 1) * page_size);
    file_.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(page_size));
    return buffer;
}

PageView::PageView(const uint8_t* data) : data_(data) {}

// 通过文件头标识判断当前是否为数据库第 1 页。
bool PageView::IsFirstPage() const {
    return std::string(reinterpret_cast<const char*>(data_), 6) == "SQLite";
}

// 读取并校验 B-Tree 页类型。
BTreePageType PageView::Type() const {
    const auto flag = static_cast<BTreePageType>(data_[BTreeHeaderOffset()]);
    switch (flag) {
        case BTreePageType::InteriorIndex:
        case BTreePageType::InteriorTable:
        case BTreePageType::LeafIndex:
        case BTreePageType::LeafTable:
            return flag;
    }
    throw std::runtime_error("invalid page type");
}

// 返回当前页中的 cell 数量。
uint64_t PageView::CellCount() const {
    const size_t offset = IsFirstPage() ? kFirstPageCellCountOffset : kOtherPageCellCountOffset;
    return static_cast<uint64_t>(data_[offset] << 8 | data_[offset + 1]);
}

// 解析 cell pointer array，返回所有 cell 在页内的偏移。
std::vector<uint16_t> PageView::CellPointers() const {
    std::vector<uint16_t> pointers;
    pointers.reserve(CellCount());
    const size_t base = CellPointerArrayOffset();
    for (uint64_t i = 0; i < CellCount(); i++) {
        const uint8_t* ptr = data_ + base + i * 2;
        pointers.push_back(static_cast<uint16_t>(ptr[0] << 8 | ptr[1]));
    }
    return pointers;
}

// 读取内部页的最右子指针。
uint32_t PageView::RightMostPointer() const {
    return static_cast<uint32_t>(GetValueFromBinary32(data_ + BTreeHeaderOffset() + 8));
}

// 暴露底层页数据，供更高层的 cell/view 组合使用。
const uint8_t* PageView::Data() const {
    return data_;
}

// 计算 B-Tree 页头在当前页中的起始位置，第 1 页需要跳过数据库文件头。
size_t PageView::BTreeHeaderOffset() const {
    return IsFirstPage() ? kDatabaseHeaderSize : 0;
}

// 根据页类型计算 cell pointer array 的起始偏移。
size_t PageView::CellPointerArrayOffset() const {
    switch (Type()) {
        case BTreePageType::LeafIndex:
        case BTreePageType::LeafTable:
            return BTreeHeaderOffset() + kLeafPageHeaderSize;
        case BTreePageType::InteriorIndex:
        case BTreePageType::InteriorTable:
            return BTreeHeaderOffset() + kInteriorPageHeaderSize;
    }
    throw std::runtime_error("invalid page type");
}

RecordView::RecordView(const uint8_t* data) : data_(data) {}

// 解析 record 中每一列对应的数据长度。
std::vector<uint64_t> RecordView::ColumnSizes() const {
    std::vector<uint64_t> sizes;
    GetColSize(data_, sizes);
    return sizes;
}

// 返回 record header 的总长度。
uint64_t RecordView::HeaderSize() const {
    int bytes = 0;
    return GetVarintValue(data_, &bytes);
}

// 按 1-based 列序号读取对应的 serial type。
int64_t RecordView::SerialTypeByIndex(int index) const {
    assert(index > 0);
    int offset = 0;
    int bytes = 0;
    for (int i = 0; i < index; i++) {
        GetVarintValue(data_ + offset, &bytes);
        offset += bytes;
    }
    return GetVarintValue(data_ + offset, &bytes);
}

// 计算指定列在 record payload 中的起始偏移。
int RecordView::ColumnOffset(int index) const {
    int64_t col_offset = static_cast<int64_t>(HeaderSize());
    int offset = 0;
    int bytes = 0;
    GetVarintValue(data_ + offset, &bytes);
    offset += bytes;
    for (int i = 0; i < index - 1; i++) {
        const int64_t type_code = GetVarintValue(data_ + offset, &bytes);
        col_offset += GetContentSizeThroughSerialType(type_code);
        offset += bytes;
    }
    return static_cast<int>(col_offset);
}

// 按列序号读取列值，并统一转换为字符串。
std::string RecordView::ColumnValue(int index) const {
    return DecodeSerialValue(ColumnData(index), SerialTypeByIndex(index));
}

// 按列序号读取整数列，常用于 rootpage / rowid 等数值字段。
int64_t RecordView::ColumnInteger(int index) const {
    const auto sizes = ColumnSizes();
    if (index - 1 < 0 || static_cast<size_t>(index - 1) >= sizes.size()) {
        return 0;
    }
    return GetValueFromBinary(ColumnData(index), sizes[index - 1]);
}

// 返回指定列原始数据的起始地址。
const uint8_t* RecordView::ColumnData(int index) const {
    return data_ + ColumnOffset(index);
}

TableLeafCellView::TableLeafCellView(const uint8_t* data) : data_(data) {}

// 读取表叶子 cell 中的 rowid。
int64_t TableLeafCellView::RowId() const {
    int bytes = 0;
    GetVarintValue(data_, &bytes);
    return GetVarintValue(data_ + bytes, &bytes);
}

// 读取指定列的文本表示，必要时把空主键映射为 rowid。
std::string TableLeafCellView::ColumnValue(int index) const {
    if (index == 1) {
        RecordView record(RecordData());
        if (record.SerialTypeByIndex(1) == 0) {
            return std::to_string(RowId());
        }
    }
    return Record().ColumnValue(index);
}

// 返回当前 cell 对应的 record 视图。
RecordView TableLeafCellView::Record() const {
    return RecordView(RecordData());
}

// 跳过 payload size 和 rowid，定位到 record 起始位置。
const uint8_t* TableLeafCellView::RecordData() const {
    int bytes = 0;
    int offset = 0;
    for (int i = 0; i < 2; i++) {
        GetVarintValue(data_ + offset, &bytes);
        offset += bytes;
    }
    return data_ + offset;
}

TableInteriorCellView::TableInteriorCellView(const uint8_t* data) : data_(data) {}

// 读取表内部 cell 指向的左子页号。
uint32_t TableInteriorCellView::LeftChild() const {
    return static_cast<uint32_t>(GetValueFromBinary32(data_));
}

// 读取表内部 cell 的分隔键。
int64_t TableInteriorCellView::Key() const {
    int bytes = 0;
    return GetVarintValue(data_ + 4, &bytes);
}

IndexLeafCellView::IndexLeafCellView(const uint8_t* data) : data_(data) {}

// 将叶子索引 cell 解析为可比较的索引键。
IndexKey IndexLeafCellView::Key() const {
    return ParseIndexKeyFromRecord(RecordData());
}

// 跳过 payload size，定位到索引 record 起始位置。
const uint8_t* IndexLeafCellView::RecordData() const {
    int bytes = 0;
    GetVarintValue(data_, &bytes);
    return data_ + bytes;
}

IndexInteriorCellView::IndexInteriorCellView(const uint8_t* data) : data_(data) {}

// 读取索引内部 cell 指向的左子页号。
uint32_t IndexInteriorCellView::LeftChild() const {
    return static_cast<uint32_t>(GetValueFromBinary32(data_));
}

// 将内部索引 cell 中保存的 record 解析为索引键。
IndexKey IndexInteriorCellView::Key() const {
    return ParseIndexKeyFromRecord(RecordData());
}

// 跳过左子指针和 payload size，定位到索引 record 起始位置。
const uint8_t* IndexInteriorCellView::RecordData() const {
    int bytes = 0;
    GetVarintValue(data_ + 4, &bytes);
    return data_ + 4 + bytes;
}

TableLeafPageView::TableLeafPageView(const uint8_t* data) : page_(data) {}

// 枚举当前表叶子页中的所有 cell。
std::vector<TableLeafCellView> TableLeafPageView::Cells() const {
    std::vector<TableLeafCellView> cells;
    for (auto offset : page_.CellPointers()) {
        cells.emplace_back(page_.Data() + offset);
    }
    return cells;
}

// 在按 rowid 有序的叶子页中二分查找目标 cell。
int TableLeafPageView::FindCellIndexByRowId(int64_t rowid) const {
    const auto pointers = page_.CellPointers();
    if (pointers.empty()) {
        return -1;
    }

    int left = 0;
    int right = static_cast<int>(pointers.size());
    while (left < right) {
        const int mid = left + (right - left) / 2;
        const TableLeafCellView cell(page_.Data() + pointers[mid]);
        if (cell.RowId() < rowid) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }

    if (left >= static_cast<int>(pointers.size())) {
        return -1;
    }
    return TableLeafCellView(page_.Data() + pointers[left]).RowId() == rowid ? left : -1;
}

TableInteriorPageView::TableInteriorPageView(const uint8_t* data) : page_(data) {}

// 枚举当前表内部页中的所有 cell。
std::vector<TableInteriorCellView> TableInteriorPageView::Cells() const {
    std::vector<TableInteriorCellView> cells;
    for (auto offset : page_.CellPointers()) {
        cells.emplace_back(page_.Data() + offset);
    }
    return cells;
}

// 按从左到右顺序返回所有子页指针，包含最右子指针。
std::vector<uint32_t> TableInteriorPageView::ChildPointers() const {
    std::vector<uint32_t> pointers;
    auto cells = Cells();
    pointers.reserve(cells.size() + 1);
    for (const auto& cell : cells) {
        pointers.push_back(cell.LeftChild());
    }
    pointers.push_back(page_.RightMostPointer());
    return pointers;
}

// 返回内部页中每个 cell 携带的分隔键。
std::vector<int64_t> TableInteriorPageView::SeparatorKeys() const {
    std::vector<int64_t> keys;
    for (const auto& cell : Cells()) {
        keys.push_back(cell.Key());
    }
    return keys;
}

IndexLeafPageView::IndexLeafPageView(const uint8_t* data) : page_(data) {}

// 枚举当前索引叶子页中的所有 cell。
std::vector<IndexLeafCellView> IndexLeafPageView::Cells() const {
    std::vector<IndexLeafCellView> cells;
    for (auto offset : page_.CellPointers()) {
        cells.emplace_back(page_.Data() + offset);
    }
    return cells;
}

IndexInteriorPageView::IndexInteriorPageView(const uint8_t* data) : page_(data) {}

// 枚举当前索引内部页中的所有 cell。
std::vector<IndexInteriorCellView> IndexInteriorPageView::Cells() const {
    std::vector<IndexInteriorCellView> cells;
    for (auto offset : page_.CellPointers()) {
        cells.emplace_back(page_.Data() + offset);
    }
    return cells;
}

// 返回索引内部页的最右子指针。
uint32_t IndexInteriorPageView::RightMostPointer() const {
    return page_.RightMostPointer();
}

SchemaCatalog::SchemaCatalog(const uint8_t* page_one_data) : page_one_(page_one_data) {}

// 从 sqlite_schema 中收集所有表名。
std::vector<std::string> SchemaCatalog::TableNames() const {
    std::vector<std::string> names;
    for (const auto& entry : ReadEntries()) {
        names.push_back(entry.table_name);
    }
    return names;
}

// 返回指定表的根页号，sqlite_schema 固定为第 1 页。
uint64_t SchemaCatalog::TableRootPage(const std::string& tablename) const {
    if (tablename == "sqlite_schema") {
        return 1;
    }
    for (const auto& entry : ReadEntries()) {
        if (entry.type == "table" && entry.table_name == tablename) {
            return static_cast<uint64_t>(entry.root_page);
        }
    }
    return 0;
}

// 解析 CREATE TABLE 语句，返回表的列名列表。
std::vector<std::string> SchemaCatalog::ColumnNames(const std::string& tablename) const {
    if (tablename == "sqlite_schema") {
        return {"type", "name", "tbl_name", "rootpage", "sql"};
    }

    for (const auto& entry : ReadEntries()) {
        if (entry.type != "table" || entry.table_name != tablename) {
            continue;
        }
        CreateTableParser parser;
        if (!parser.Parse(entry.sql)) {
            continue;
        }
        return parser.GetFieldNames();
    }
    return {};
}

// 解析 sqlite_schema 中的索引定义，提取索引元数据。
std::vector<IndexInfo> SchemaCatalog::Indexes() const {
    std::vector<IndexInfo> indexes;
    for (const auto& entry : ReadEntries()) {
        if (entry.type != "index" || entry.sql.empty()) {
            continue;
        }

        CreateIndexParser parser;
        if (!parser.Parse(entry.sql)) {
            continue;
        }
        indexes.push_back({parser.GetTableName(), parser.GetFieldNames(), entry.root_page});
    }
    return indexes;
}

// 读取第 1 页中的全部 schema 记录。
std::vector<SchemaCatalog::SchemaEntry> SchemaCatalog::ReadEntries() const {
    std::vector<SchemaEntry> entries;
    for (auto cell_offset : page_one_.CellPointers()) {
        entries.push_back(ParseEntry(cell_offset));
    }
    return entries;
}

// 将单条 sqlite_schema 记录解析为结构化条目。
SchemaCatalog::SchemaEntry SchemaCatalog::ParseEntry(uint16_t cell_offset) const {
    const TableLeafCellView cell(page_one_.Data() + cell_offset);
    const RecordView record = cell.Record();
    return {
        record.ColumnValue(1),
        record.ColumnValue(2),
        record.ColumnValue(3),
        record.ColumnInteger(4),
        record.ColumnValue(5),
    };
}

// 从索引 record 中提取索引列值和尾部 rowid，构造成 IndexKey。
IndexKey ParseIndexKeyFromRecord(const uint8_t* data) {
    RecordView record(data);
    std::vector<std::string> values;
    const auto sizes = record.ColumnSizes();
    values.reserve(sizes.size());
    for (size_t i = 0; i < sizes.size(); i++) {
        values.push_back(record.ColumnValue(static_cast<int>(i + 1)));
    }
    assert(values.size() >= 2);
    return IndexKey(std::vector<std::string>(values.begin(), values.end() - 1), std::stoll(values.back()));
}
