#include <fstream>
#include <iostream>
#include <vector>
#include <string>
#include <cassert>

#include "utils.h"
#include "varint.h"
#include  "page.h"
#include "btree.h"

// func declare
uint64_t GetSizeOfRecord(std::ifstream& database_file, uint16_t offset);
std::vector<std::string> GetTableNamesFromSchema(const PageView& page);
uint64_t GetTableCount(std::string file, std::string tablename);

int main(int argc, char* argv[]) {
    // Flush after every std::cout / std::cerr
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    // You can use print statements as follows for debugging, they'll be visible when running tests.
    // std::cerr << "Logs from your program will appear here" << std::endl;

    if (argc != 3) {
        std::cerr << "Expected two arguments" << std::endl;
        return 1;
    }

    std::string database_file_path = argv[1];
    std::string command = argv[2];

    if (command == ".dbinfo") {
        DatabaseFile database_file(database_file_path);
        auto page_size = database_file.PageSize();
        std::cout << "database page size: " << page_size << std::endl;
        auto page = database_file.ReadPage(1);

        std::cout << "number of tables: " << PageView(page.data()).CellCount() << std::endl;
    }

    else if (command == ".tables") {
        DatabaseFile database_file(database_file_path);
        auto buffer = database_file.ReadPage(1);
        PageView page(buffer.data());

        // test
        // SchemaCatalog catalog(page.data());
        // auto aa = catalog.ColumnNames("apples");
        // for (auto& a : aa) {
        //     std::cout << a << " ";
        // }
        // std::cout << std::endl;

        // 打印所有表名
        auto res = GetTableNamesFromSchema(page);
        for (auto& r : res) {
            std::cout << r << " ";
        }
        //std::cout << std::endl;
        // std::cout << "test" << std::endl;
    }

    else {
        SimpleSelectParser parser;
        parser.Parse(command);
        if (parser.GetFieldNames().size() <= 0 || parser.GetTableName().size() == 0) {
            exit(1);
        } else if (parser.GetFieldNames().size() == 1 && parser.GetFieldNames()[0] == "count(*)") {
            // 计算count
            auto c = GetTableCount(database_file_path, parser.GetTableName());
            std::cout << c << std::endl;
        } else {
            // 简单select查询：select col1,col2 from table
            SelectExecutor select_executor(database_file_path, command);
            auto values = select_executor.GetSelectResult();
            // 打印结果
            for (int i = 0; i < values.size(); i++){
                auto r = values[i];
                for (int j = 0; j < r.size(); j++){
                    auto c = r[j];
                    std::cout << c ;
                    if (j < r.size() - 1) {
                        std::cout << "|";
                    }
                }
                if (i < values.size() - 1) {
                    std::cout << std::endl;
                }
            }
        }
    }

    return 0;
}


uint64_t GetSizeOfRecord(std::ifstream& database_file, uint16_t offset) {
    char page_size_buffer[2];
    database_file.seekg(16);
    database_file.read(page_size_buffer, 2);
    uint16_t page_size = static_cast<uint8_t>(page_size_buffer[0]) << 8 | static_cast<uint8_t>(page_size_buffer[1]);
    char buffer[page_size];
    database_file.read(buffer, page_size);

    int bytes_read = 0;
    uint64_t record_size = GetVarintValue(reinterpret_cast<uint8_t*>(buffer) + offset, &bytes_read);

    std::cout << "bytes read: " << bytes_read << std::endl;
    return record_size;
}

// data：page中的数据
// page_size：data的长度
std::vector<std::string> GetTableNamesFromSchema(const PageView& page) {
    return SchemaCatalog(page.Data()).TableNames();
}


uint64_t GetTableCount(std::string file, std::string tablename) {
    DatabaseFile database_file(file);
    auto page_one = database_file.ReadPage(1);
    SchemaCatalog catalog(page_one.data());
    auto root_page = catalog.TableRootPage(tablename);
    assert(root_page > 0);
    auto root = database_file.ReadPage(static_cast<uint32_t>(root_page));
    return PageView(root.data()).CellCount();
}
