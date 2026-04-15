//
// Created by 松鼠 on 2026/3/30.
//
#include "../include/utils.h"

#include <assert.h>
#include <iostream>
#include <string>

void test_GetLastStr();
void test_ParseCreateSql();
void test_ParseSimpleSelectSql();
void test_ParseCreateIndexSql();

int main() {
    test_GetLastStr();
    test_ParseCreateSql();
    test_ParseSimpleSelectSql();
    test_ParseCreateIndexSql();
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

void test_ParseSimpleSelectSql() {
    SimpleSelectParser p;

    assert(p.Parse("SELECT name, color FROM apples WHERE color = 'Yellow'"));
    assert(p.GetTableName() == "apples");
    assert((p.GetFieldNames() == std::vector<std::string>{"name", "color"}));
    assert(p.HasWhereClause());
    assert(p.GetWhereColumn() == "color");
    assert(p.GetWhereOperator() == "=");
    assert(p.GetWhereValue() == "Yellow");

    assert(p.Parse("select name from apples where id = 10;"));
    assert(p.GetTableName() == "apples");
    assert((p.GetFieldNames() == std::vector<std::string>{"name"}));
    assert(p.HasWhereClause());
    assert(p.GetWhereColumn() == "id");
    assert(p.GetWhereOperator() == "=");
    assert(p.GetWhereValue() == "10");

    assert(p.Parse("SELECT name FROM apples"));
    assert(!p.HasWhereClause());

    assert(!p.Parse("SELECT name FROM apples WHERE"));
    assert(!p.Parse("SELECT name FROM apples WHERE color"));
}

void test_ParseCreateIndexSql() {
    CreateIndexParser p;

    assert(p.Parse("CREATE INDEX idx_companies_country on companies (country)"));
    assert(p.GetIndexName() == "idx_companies_country");
    assert(p.GetTableName() == "companies");
    assert((p.GetFieldNames() == std::vector<std::string>{"country"}));

    assert(p.Parse("CREATE INDEX IF NOT EXISTS idx_users_name_email ON users (name, email);"));
    assert(p.GetIndexName() == "idx_users_name_email");
    assert(p.GetTableName() == "users");
    assert((p.GetFieldNames() == std::vector<std::string>{"name", "email"}));

    assert(!p.Parse("CREATE INDEX idx_only_name"));
}
