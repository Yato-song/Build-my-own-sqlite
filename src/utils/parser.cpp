//
// Created by 松鼠 on 2026/4/1.
//

#include "utils.h"
#include <cctype>

namespace {

bool StartsWith(const std::string& s, const std::string& prefix) {
    return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
}

size_t FindKeywordOutsideQuotes(const std::string& s, const std::string& keyword, size_t start_pos = 0) {
    bool in_single_quote = false;
    for (size_t i = start_pos; i + keyword.size() <= s.size(); i++) {
        if (s[i] == '\'') {
            if (in_single_quote && i + 1 < s.size() && s[i + 1] == '\'') {
                i++;
                continue;
            }
            in_single_quote = !in_single_quote;
            continue;
        }

        if (in_single_quote) {
            continue;
        }

        if (s.compare(i, keyword.size(), keyword) != 0) {
            continue;
        }

        const bool left_ok = (i == 0) || std::isspace(static_cast<unsigned char>(s[i - 1]));
        const bool right_ok = (i + keyword.size() == s.size()) ||
                              std::isspace(static_cast<unsigned char>(s[i + keyword.size()]));
        if (left_ok && right_ok) {
            return i;
        }
    }
    return std::string::npos;
}

std::string ParseIdentifier(const std::string& s, size_t* consumed) {
    *consumed = 0;
    if (s.empty()) {
        return "";
    }

    if (s[0] == '"') {
        std::string out;
        for (size_t i = 1; i < s.size(); i++) {
            if (s[i] == '"') {
                if (i + 1 < s.size() && s[i + 1] == '"') {
                    out.push_back('"');
                    i++;
                    continue;
                }
                *consumed = i + 1;
                return out;
            }
            out.push_back(s[i]);
        }
        return "";
    }

    if (s[0] == '`') {
        size_t end = s.find('`', 1);
        if (end == std::string::npos) {
            return "";
        }
        *consumed = end + 1;
        return s.substr(1, end - 1);
    }

    if (s[0] == '[') {
        size_t end = s.find(']', 1);
        if (end == std::string::npos) {
            return "";
        }
        *consumed = end + 1;
        return s.substr(1, end - 1);
    }

    size_t i = 0;
    while (i < s.size() && !std::isspace(static_cast<unsigned char>(s[i])) && s[i] != '(') {
        i++;
    }
    *consumed = i;
    return s.substr(0, i);
}

bool IsTableConstraint(const std::string& first_token) {
    const std::string t = ToLower(first_token);
    return t == "constraint" || t == "primary" || t == "foreign" || t == "unique" || t == "check";
}

std::string ParseSingleQuotedValue(const std::string& s, size_t* consumed) {
    *consumed = 0;
    if (s.empty() || s[0] != '\'') {
        return "";
    }

    std::string out;
    for (size_t i = 1; i < s.size(); i++) {
        if (s[i] == '\'') {
            if (i + 1 < s.size() && s[i + 1] == '\'') {
                out.push_back('\'');
                i++;
                continue;
            }
            *consumed = i + 1;
            return out;
        }
        out.push_back(s[i]);
    }

    return "";
}

}


// 解析简单的select sql，获取表名和列名
bool SimpleSelectParser::Parse(const std::string& sql) {
    table_name_.clear();
    field_names_.clear();
    has_where_ = false;
    where_column_.clear();
    where_operator_.clear();
    where_value_.clear();

    // 规范化输入，并去掉可选的结尾分号 ';'
    std::string clean = Trim(sql);
    if (!clean.empty() && clean.back() == ';') {
        clean.pop_back();
        clean = Trim(clean);
    }

    std::string lower = ToLower(clean);
    const size_t select_pos = lower.find("select");
    if (select_pos != 0) {
        return false;
    }

    const size_t from_pos = FindKeywordOutsideQuotes(lower, "from", 6);
    if (from_pos == std::string::npos) {
        return false;
    }

    const size_t where_pos = FindKeywordOutsideQuotes(lower, "where", from_pos + 4);

    // 拆分 SELECT、FROM 和可选 WHERE 部分
    std::string fields_part = Trim(clean.substr(6, from_pos - 6));
    std::string table_part;
    std::string where_part;
    if (where_pos == std::string::npos) {
        table_part = Trim(clean.substr(from_pos + 4));
    } else {
        table_part = Trim(clean.substr(from_pos + 4, where_pos - (from_pos + 4)));
        where_part = Trim(clean.substr(where_pos + 5));
    }

    if (fields_part.empty() || table_part.empty()) {
        return false;
    }

    // 解析逗号分隔的字段列表
    size_t start = 0;
    while (start < fields_part.size()) {
        size_t comma_pos = fields_part.find(',', start);
        if (comma_pos == std::string::npos) {
            comma_pos = fields_part.size();
        }

        std::string field = Trim(fields_part.substr(start, comma_pos - start));
        if (field.empty()) {
            return false;
        }
        field_names_.push_back(field);
        start = comma_pos + 1;
    }

    // 取 FROM 后的标识符作为表名
    size_t table_name_consumed = 0;
    table_name_ = ParseIdentifier(table_part, &table_name_consumed);
    if (table_name_.empty() || table_name_consumed == 0) {
        return false;
    }

    if (!Trim(table_part.substr(table_name_consumed)).empty()) {
        return false;
    }

    if (where_pos == std::string::npos) {
        return true;
    }

    // 解析简单 WHERE：<column> = <value>
    if (where_part.empty()) {
        return false;
    }

    size_t where_column_consumed = 0;
    where_column_ = ParseIdentifier(where_part, &where_column_consumed);
    if (where_column_.empty() || where_column_consumed == 0) {
        return false;
    }

    std::string condition_rest = Trim(where_part.substr(where_column_consumed));
    if (condition_rest.empty() || condition_rest[0] != '=') {
        return false;
    }

    where_operator_ = "=";
    condition_rest = Trim(condition_rest.substr(1));
    if (condition_rest.empty()) {
        return false;
    }

    size_t value_consumed = 0;
    if (condition_rest[0] == '\'') {
        where_value_ = ParseSingleQuotedValue(condition_rest, &value_consumed);
        if (value_consumed == 0) {
            return false;
        }
    } else {
        size_t value_end = condition_rest.find_first_of(" \t\r\n");
        where_value_ = condition_rest.substr(0, value_end);
        value_consumed = where_value_.size();
    }

    if (where_value_.empty()) {
        return false;
    }

    if (!Trim(condition_rest.substr(value_consumed)).empty()) {
        return false;
    }

    has_where_ = true;
    return !table_name_.empty();
}

const std::string& SimpleSelectParser::GetTableName() const {
    return table_name_;
}

const std::vector<std::string>& SimpleSelectParser::GetFieldNames() const {
    return field_names_;
}

bool SimpleSelectParser::HasWhereClause() const {
    return has_where_;
}

const std::string& SimpleSelectParser::GetWhereColumn() const {
    return where_column_;
}

const std::string& SimpleSelectParser::GetWhereOperator() const {
    return where_operator_;
}

const std::string& SimpleSelectParser::GetWhereValue() const {
    return where_value_;
}

bool CreateTableParser::Parse(const std::string& sql) {
    // 每次解析前先清空上次结果，避免脏数据残留
    table_name_.clear();
    field_names_.clear();

    // 1) 预处理 SQL：去掉首尾空白，去掉可选结尾分号
    std::string clean = Trim(sql);
    if (!clean.empty() && clean.back() == ';') {
        clean.pop_back();
        clean = Trim(clean);
    }

    // 2) 校验语句前缀必须是 "create table"（大小写不敏感）
    std::string lower = ToLower(clean);
    const std::string create_table_prefix = "create table";
    if (!StartsWith(lower, create_table_prefix)) {
        return false;
    }

    // 3) 去掉前缀后，继续解析剩余部分；兼容 "if not exists"
    std::string rest = Trim(clean.substr(create_table_prefix.size()));
    std::string rest_lower = ToLower(rest);
    const std::string if_not_exists = "if not exists";
    if (StartsWith(rest_lower, if_not_exists)) {
        rest = Trim(rest.substr(if_not_exists.size()));
    }

    // 4) 解析表名（支持普通标识符与引号标识符）
    size_t table_name_consumed = 0;
    table_name_ = ParseIdentifier(rest, &table_name_consumed);
    if (table_name_.empty() || table_name_consumed == 0) {
        return false;
    }

    // 5) 在表名后定位列定义区域：(...)，提取括号内文本
    rest = Trim(rest.substr(table_name_consumed));
    size_t left_paren = rest.find('(');
    size_t right_paren = rest.rfind(')');
    if (left_paren == std::string::npos || right_paren == std::string::npos || right_paren <= left_paren) {
        return false;
    }

    std::string columns_part = rest.substr(left_paren + 1, right_paren - left_paren - 1);

    // 6) 逐项拆分列定义：
    //    - 只在“当前括号深度为 0”时，逗号才是列分隔符
    //    - 这样可避免把 DECIMAL(10,2) 里的逗号误切开
    size_t item_start = 0;
    int depth = 0;
    for (size_t i = 0; i <= columns_part.size(); i++) {
        const bool at_end = (i == columns_part.size());
        const char ch = at_end ? '\0' : columns_part[i];
        if (!at_end) {
            if (ch == '(') {
                depth++;
            } else if (ch == ')') {
                depth--;
                if (depth < 0) {
                    return false;
                }
            }
        }

        if (at_end || (ch == ',' && depth == 0)) {
            // 7) 对每个分段，取第一个 token 作为“候选字段名”
            std::string item = Trim(columns_part.substr(item_start, i - item_start));
            if (item.empty()) {
                return false;
            }

            size_t consumed = 0;
            std::string first_token = ParseIdentifier(item, &consumed);
            if (first_token.empty()) {
                return false;
            }
            // 8) 若是表级约束（PRIMARY KEY/FOREIGN KEY/UNIQUE/CHECK/CONSTRAINT），跳过；
            //    否则视为字段定义，把字段名按顺序存入 field_names_
            if (!IsTableConstraint(first_token)) {
                field_names_.push_back(first_token);
            }
            item_start = i + 1;
        }
    }

    // 9) 解析成功：至少拿到了非空表名（字段列表允许为空）
    return !table_name_.empty();
}

const std::string& CreateTableParser::GetTableName() const {
    return table_name_;
}

const std::vector<std::string>& CreateTableParser::GetFieldNames() const {
    return field_names_;
}

bool CreateIndexParser::Parse(const std::string& sql) {
    index_name_.clear();
    table_name_.clear();
    field_names_.clear();

    std::string clean = Trim(sql);
    if (!clean.empty() && clean.back() == ';') {
        clean.pop_back();
        clean = Trim(clean);
    }

    std::string lower = ToLower(clean);
    const std::string create_index_prefix = "create index";
    if (!StartsWith(lower, create_index_prefix)) {
        return false;
    }

    std::string rest = Trim(clean.substr(create_index_prefix.size()));
    std::string rest_lower = ToLower(rest);
    const std::string if_not_exists = "if not exists";
    if (StartsWith(rest_lower, if_not_exists)) {
        rest = Trim(rest.substr(if_not_exists.size()));
    }

    size_t index_name_consumed = 0;
    index_name_ = ParseIdentifier(rest, &index_name_consumed);
    if (index_name_.empty() || index_name_consumed == 0) {
        return false;
    }

    rest = Trim(rest.substr(index_name_consumed));
    std::string rest_after_index_lower = ToLower(rest);
    const size_t on_pos = FindKeywordOutsideQuotes(rest_after_index_lower, "on");
    if (on_pos != 0) {
        return false;
    }

    rest = Trim(rest.substr(2));
    size_t table_name_consumed = 0;
    table_name_ = ParseIdentifier(rest, &table_name_consumed);
    if (table_name_.empty() || table_name_consumed == 0) {
        return false;
    }

    rest = Trim(rest.substr(table_name_consumed));
    size_t left_paren = rest.find('(');
    size_t right_paren = rest.rfind(')');
    if (left_paren == std::string::npos || right_paren == std::string::npos || right_paren <= left_paren) {
        return false;
    }

    std::string columns_part = rest.substr(left_paren + 1, right_paren - left_paren - 1);
    size_t start = 0;
    int depth = 0;
    for (size_t i = 0; i <= columns_part.size(); i++) {
        const bool at_end = (i == columns_part.size());
        const char ch = at_end ? '\0' : columns_part[i];
        if (!at_end) {
            if (ch == '(') {
                depth++;
            } else if (ch == ')') {
                depth--;
                if (depth < 0) {
                    return false;
                }
            }
        }

        if (at_end || (ch == ',' && depth == 0)) {
            std::string item = Trim(columns_part.substr(start, i - start));
            if (item.empty()) {
                return false;
            }

            size_t consumed = 0;
            std::string field = ParseIdentifier(item, &consumed);
            if (field.empty()) {
                return false;
            }
            field_names_.push_back(field);
            start = i + 1;
        }
    }

    return !index_name_.empty() && !table_name_.empty();
}

const std::string& CreateIndexParser::GetIndexName() const {
    return index_name_;
}

const std::string& CreateIndexParser::GetTableName() const {
    return table_name_;
}

const std::vector<std::string>& CreateIndexParser::GetFieldNames() const {
    return field_names_;
}
