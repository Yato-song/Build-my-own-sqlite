//
// Created by 松鼠 on 2026/3/31.
//

#ifndef SQLITE_STARTER_CPP_PAGE_H
#define SQLITE_STARTER_CPP_PAGE_H

#include <cstdint>
#include <vector>
#include <fstream>
#include <iostream>
#include <cassert>
#include<unordered_map>

#include "varint.h"
#include "utils.h"

constexpr int InteriorIndexPage = 1;
constexpr int InteriorTablePage = 2;
constexpr int LeafIndexPage = 3;
constexpr int LeafTablePage = 4;

typedef struct IndexInfo {
    std::string tablename_;
    std::vector<std::string> cols_;
    int64_t rootpage_;
}IndexInfo;

class IndexKey {
public:
    IndexKey() = delete;
    IndexKey(std::vector<std::string> keys, int64_t rowid) : keys_(keys), rowid_(rowid) {};

    std::strong_ordering operator<=>(const IndexKey& other) const;
    std::vector<std::string> GetKeys();
    int64_t GetRowid();
private:
    std::vector<std::string> keys_;
    int64_t rowid_;
};

// 获取一个page的cell数量
uint64_t GetPageCellNum(const uint8_t* data);

// 获取一个page的cell pointer数组
std::vector<uint16_t> GetCellPointerArr(const uint8_t* data);

// 获取page size
uint16_t GetPageSize(std::ifstream& database_file);

// 根据表名获取对应的root page
uint64_t GetRootPageNumOfTable(const uint8_t* data, std::string tablename);

// 判断是否是page1
bool isFirstPage(const uint8_t* data);

// 从sqlit_schema获取某张表的column list
std::vector<std::string> GetColNamesFromSchema(const uint8_t* data, std::string tablename);

// 获取第index个字段的Serial Type
int64_t GetSerialTypeByIndex(const uint8_t* data, int index);

// 传入record地址，返回第index列数据相对于record的偏移量
int GetColOffsetFromCellRecord(const uint8_t* data, int index);

// 从一个cell中取出index列的值，存储为string
std::string GetValuesOfColFromCell(const uint8_t* data, int index);

// 识别page类型，入参为page起始位置的指针
int GetPageType(const uint8_t* data);

// 解析interior table page的cell的pointer和key的信息
void GetInteriorTablePageCellValue(const uint8_t* data, uint32_t& pointer, int64_t& key);

// 获取一个interior table page中所有指向子节点的指针
std::vector<uint32_t> GetInteriorTablePagePointers(const uint8_t *data);

// 获取cell中的rowid的值 data：cell的起始地址
int64_t GetRowidFromCell(const uint8_t* data);

// 从Record中解析index key
IndexKey ParseIndexKeyFromRecord(uint8_t* data);

// 从leaf index page中的cell中获取index key
IndexKey GetKeyFromLeafIndexPageCell(uint8_t* data);

// 从interior index page的cell中获取index key
IndexKey GetKeyFromInteriorIndexPageCell(uint8_t* data);

// 从interior index page的cell中获取left pointer的值
uint32_t GetLeftPointerFromIndexPageCell(uint8_t* data);

// 从table leaf page的cell中获取rowid
int64_t GetRowidFromTableLeafCell(uint8_t* data);

// 从table leaf page中找到rowid = 第三个入参的cell的下标
int equalLocationOfTableLeafCell(uint8_t* data, std::vector<uint16_t> cell_ptrs, int64_t rowid);

// 获取所有index的信息
std::vector<IndexInfo> GetAllIndexInfo(const uint8_t* data);


#endif //SQLITE_STARTER_CPP_PAGE_H