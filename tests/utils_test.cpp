//
// Created by 松鼠 on 2026/3/30.
//
#include "../include/utils.h"

#include <assert.h>
#include <iostream>
#include <string>

void test_GetLastStr();
void test_ParseCreateSql();

int main() {
    test_GetLastStr();
    test_ParseCreateSql();
}

void test_GetLastStr() {
    std::string str = "select * from apples";
    assert(GetLastStr(str) == "apples");

    std::string str1 = "";
    assert(GetLastStr(str1) == "");

    std::string str2 = "where are you from";
    assert(GetLastStr(str2) == "from");
}

void test_ParseCreateSql() {
    std::string sql1 = "CREATE TABLE sqlite_sequence(name,seq)";
    //std::string sql2 = "CREATE TABLE oranges\n\r(\n\r";
    std::string sql2 = R"TEXT(
    CREATE TABLE oranges
    (
            id integer primary key autoincrement,
            name text,
            description text
    )
    )TEXT";

    CreateTableParser p;
    p.Parse(sql1);
    std::string tablename = "sqlite_sequence";
    std::vector<std::string> names = {"name","seq"};
    assert(p.GetTableName() == tablename);
    assert(p.GetFieldNames() == names);


    p.Parse(sql2);
    std::string tablename1 = "oranges";
    std::vector<std::string> names1 = {"id","name", "description"};
    assert(p.GetTableName() == tablename1);
    assert(p.GetFieldNames() == names1);
}
