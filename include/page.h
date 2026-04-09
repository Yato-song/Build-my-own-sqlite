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

#include "varint.h"
#include "utils.h"

constexpr int InteriorIndexPage = 1;
constexpr int InteriorTablePage = 2;
constexpr int LeafIndexPage = 3;
constexpr int LeafTablePage = 4;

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
uint64_t GetSerialTypeByIndex(const uint8_t* data, int index);

// 传入record地址，返回第index列数据相对于record的偏移量
int GetColOffsetFromCellRecord(const uint8_t* data, int index);

// 从一个cell中取出index列的值，存储为string
std::string GetValuesOfColFromCell(const uint8_t* data, int index);

// 识别page类型，入参为page起始位置的指针
int GetPageType(const uint8_t* data);

// 解析interior table page的cell的pointer和key的信息
void GetInteriorTablePageCellValue(const uint8_t* data, uint32_t& pointer, uint64_t& key);

// 获取一个interior table page中所有指向子节点的指针
std::vector<uint32_t> GetInteriorTablePagePointers(const uint8_t *data);

// 获取cell中的rowid的值 data：cell的起始地址
uint64_t GetRowidFromCell(const uint8_t* data);



#endif //SQLITE_STARTER_CPP_PAGE_H