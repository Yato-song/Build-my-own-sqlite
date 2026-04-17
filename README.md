[![progress-banner](https://backend.codecrafters.io/progress/sqlite/12ea4308-c61d-4869-9640-6e143a66888e)](https://app.codecrafters.io/users/Yato-song?r=2qF)

这是一个基于 C++ 的 [“Build Your Own SQLite” 挑战](https://codecrafters.io/challenges/sqlite) 项目，用于实现一个精简版 SQLite 引擎。

在这个挑战中，目标是逐步构建一个最小可用的 SQLite 实现，使其能够支持 `SELECT` 等基础 SQL 查询。实现过程中会涉及 [SQLite 文件格式](https://www.sqlite.org/fileformat.html)、索引数据在 [B-Tree 中的存储方式](https://jvns.ca/blog/2014/10/02/how-does-sqlite-work-part-2-btrees/) 等核心机制。

**说明**：如果你是在 GitHub 上查看此仓库，建议前往 [codecrafters.io](https://codecrafters.io) 直接参与挑战。

# 通过第一阶段

SQLite 实现的程序入口位于 `src/main.cpp`。阅读并取消相关代码注释后，提交并推送代码即可完成第一阶段：

```sh
git commit -am "pass 1st stage" # 提交信息可自定义
git push origin master
```

完成后即可继续后续阶段。

# 第二阶段及后续阶段

说明：本节适用于第二阶段及之后的开发。

1. 确保本地已安装 `cmake`。
1. 运行 `./your_program.sh` 启动程序，具体实现位于 `src/main.cpp`。
1. 提交修改并执行 `git push origin master`，将解答提交到 CodeCrafters。测试输出会实时回传到终端。

# 示例数据库

为了便于本地调试，仓库根目录内提供了一个示例数据库：`sample.db`。

该数据库包含两张表：`apples` 和 `oranges`，可用于验证前 6 个阶段的实现。

你可以像下面这样通过 `sqlite3` 查看数据库内容：

```sh
$ sqlite3 sample.db "select id, name from apples"
1|Granny Smith
2|Fuji
3|Honeycrisp
4|Golden Delicious
```

此外还可以使用另外两个数据库：

1. `superheroes.db`
   - 它是表扫描阶段测试数据库的一个精简版本。
   - 仅包含一张表：`superheroes`。
   - 文件大小约为 1MB。
1. `companies.db`
   - 它是索引扫描阶段测试数据库的一个精简版本。
   - 包含一张表 `companies`，以及一个索引 `idx_companies_country`。
   - 文件大小约为 7MB。

由于体积较大，这两个数据库未直接纳入仓库。可通过以下脚本下载：

```sh
./download_sample_databases.sh
```

如果脚本执行失败，也可以直接从以下仓库下载：

[codecrafters-io/sample-sqlite-databases](https://github.com/codecrafters-io/sample-sqlite-databases)

# 设计文档

本节描述当前项目的设计方案。项目在对 `page` 模块进行一次更现代化的 C++ 风格重构之后，整体结构已较早期版本更清晰。项目目标仍然不变：在不链接 SQLite 官方库的前提下，直接解析 SQLite 数据库文件，并执行受限子集的 SQL 查询。

## 设计目标

当前实现聚焦于以下能力：

1. 从磁盘读取 SQLite 数据页。
2. 从 `sqlite_schema` 中解析基础模式信息。
3. 解析受限子集的 SQL：
   - `.dbinfo`
   - `.tables`
   - `SELECT ... FROM ...`
   - `SELECT ... FROM ... WHERE col = value`
   - `SELECT count(*) FROM ...`
4. 支持表扫描。
5. 支持基于单列索引的等值扫描。

相较于完整 SQLite，本实现有意保留较多简化，定位是完成 CodeCrafters SQLite 挑战，而不是构建生产级 SQL 引擎。

## 高层架构

项目目前主要划分为四个核心模块：

1. `utils`
2. `record/varint`
3. `page`
4. `btree`

其中，`main.cpp` 作为命令入口，负责将这些模块串联起来。

### 模块概览

`utils`

- 二进制整数解码辅助函数
- 字符串规范化辅助函数
- SQL 解析器类：
  - `SimpleSelectParser`
  - `CreateTableParser`
  - `CreateIndexParser`

`record/varint`

- 解析 SQLite varint
- 解析 serial type 头信息
- 计算记录字段长度

`page`

- 封装数据库页访问与页级解析
- 封装表 / 索引 B-Tree 中 cell 的解析
- 通过 `SchemaCatalog` 封装模式信息解析

`btree`

- 执行表扫描查询
- 执行基于索引的查找
- 负责在 SQL 解析结果与页级访问原语之间建立衔接

## 核心数据流

典型查询执行路径如下：

1. `main.cpp` 接收数据库路径与 SQL 命令。
2. `SimpleSelectParser` 将 SQL 解析为：
   - 表名
   - 目标列列表
   - 可选的 `WHERE` 等值条件
3. `SelectExecutor` 从第 1 页加载模式元数据。
4. `SelectExecutor` 决定执行策略：
   - 直接扫描表 B-Tree
   - 或先扫描索引，再根据 rowid 回表取数
5. 最终结果由 `main.cpp` 负责格式化输出。

## Page 模块设计

`page` 模块是整个二进制文件解析器的核心。重构后，设计从偏 C 风格的自由函数集合，转向以显式对象建模 SQLite 概念，从而使职责边界更清晰。

### `DatabaseFile`

定义于 `include/page.h`。

职责：

- 持有数据库文件路径
- 读取数据库页大小
- 按页号读取指定页

关键方法：

- `uint16_t PageSize() const`
- `std::vector<uint8_t> ReadPage(uint32_t page_num) const`

该类为其他模块提供了统一的数据页加载抽象，避免文件 I/O 逻辑散落在代码库各处。

### `PageView`

职责：

- 为原始页字节提供带类型语义的视图
- 透明处理第 1 页的文件头偏移
- 解析页类型及 cell pointer 等元数据

关键方法：

- `bool IsFirstPage() const`
- `BTreePageType Type() const`
- `uint64_t CellCount() const`
- `std::vector<uint16_t> CellPointers() const`
- `uint32_t RightMostPointer() const`

该类集中处理页头规则，从而避免在多个调用点重复编写偏移计算逻辑。

### `RecordView`

职责：

- 解析 SQLite record header
- 暴露 serial type、列偏移及解码后的列值

关键方法：

- `std::vector<uint64_t> ColumnSizes() const`
- `uint64_t HeaderSize() const`
- `int64_t SerialTypeByIndex(int index) const`
- `int ColumnOffset(int index) const`
- `std::string ColumnValue(int index) const`
- `int64_t ColumnInteger(int index) const`

该类同时被模式解析和表 / 索引 cell 解析复用。

### Cell 视图类

以下轻量级类分别用于建模不同类型的 cell 布局：

- `TableLeafCellView`
- `TableInteriorCellView`
- `IndexLeafCellView`
- `IndexInteriorCellView`

这些类屏蔽了 record 起始偏移以及各类 cell 的二进制布局细节。

示例方法：

- `TableLeafCellView::RowId()`
- `TableLeafCellView::ColumnValue(int index)`
- `TableInteriorCellView::LeftChild()`
- `TableInteriorCellView::Key()`
- `IndexLeafCellView::Key()`
- `IndexInteriorCellView::LeftChild()`
- `IndexInteriorCellView::Key()`

### 面向页类型的视图类

为了避免将页级解析逻辑与 cell 级解析逻辑混杂，项目还引入了按页类型划分的视图对象：

- `TableLeafPageView`
- `TableInteriorPageView`
- `IndexLeafPageView`
- `IndexInteriorPageView`

职责：

- 返回带类型语义的 cell 对象
- 提供页级辅助能力，例如：
  - 在叶子表页中按 rowid 查找
  - 枚举内部页中的子指针
  - 提取内部页中的分隔键

### `SchemaCatalog`

`SchemaCatalog` 是对第 1 页（`sqlite_schema`）的高层抽象接口。

职责：

- 从第 1 页读取 schema 条目
- 暴露表名集合
- 暴露指定表的根页号
- 暴露指定表的列名
- 暴露索引元数据

关键方法：

- `std::vector<std::string> TableNames() const`
- `uint64_t TableRootPage(const std::string& tablename) const`
- `std::vector<std::string> ColumnNames(const std::string& tablename) const`
- `std::vector<IndexInfo> Indexes() const`

该类是早期 schema 相关自由函数的主要替代者。

## SQL 解析器设计

SQL 解析层刻意保持简洁，范围严格受限于当前挑战需求。

### `SimpleSelectParser`

职责：

- 从 `SELECT` 语句中解析表名
- 解析目标字段列表
- 解析可选的简单 `WHERE col = value` 条件

支持的语句形态：

```sql
SELECT col1, col2 FROM table WHERE column = 'value'
```

当前约束：

- 仅支持单表查询
- 仅支持等值谓词
- 不支持 `AND`、`OR`、`ORDER BY`、`LIMIT`、连接查询以及嵌套查询

### `CreateTableParser`

职责：

- 解析 schema 中的 `CREATE TABLE` SQL
- 提取表名
- 按声明顺序提取列名
- 在收集字段名时忽略表级约束

### `CreateIndexParser`

职责：

- 解析 schema 中的 `CREATE INDEX` SQL
- 提取索引名
- 提取目标表名
- 按声明顺序提取被索引列

该解析器由 `SchemaCatalog::Indexes()` 调用。

## B-Tree 执行层

`btree` 模块中承载了实际的查询执行逻辑。

### `SelectExecutor`

职责：

- 对查询执行一次解析
- 构建基础查询元数据
- 判断是否可以使用索引
- 执行以下两种路径之一：
  - 全表扫描
  - 索引扫描 + 基于 rowid 的回表

关键内部步骤：

1. `InitBaseInfo()`
2. 通过 `DatabaseFile` 读取第 1 页
3. 构建 `SchemaCatalog`
4. 解析并确定：
   - 表根页号
   - 目标列下标
   - 可选的 where 列下标
   - 可用索引列表
5. 选择扫描策略

执行方法：

- `ScanTableBTree(uint32_t page_num)`
- `ScanTableBTreeUseIndex(uint32_t page_num, std::vector<int64_t> rowids)`

### `IndexScanner`

职责：

- 针对 `WHERE col = value` 扫描索引 B-Tree
- 返回所有匹配的 rowid

关键方法：

- `std::vector<int64_t> GetRowIdlist()`
- `void ScanIndexBTree(uint32_t page_num)`

当前假设：

- 仅支持单列等值查找
- 索引项按 `(indexed column values, rowid)` 进行比较

## 查询策略

当前查询规划逻辑经过有意简化。

### 表扫描

适用条件：

- 不存在 `WHERE`
- 或不存在合适的单列索引

执行路径：

1. 解析表根页号
2. 递归遍历表 B-Tree
3. 在叶子页中解码每一行，并按需应用 `WHERE` 过滤

### 索引扫描

适用条件：

- 存在 `WHERE`
- 谓词形态为 `col = value`
- 存在匹配的单列索引

执行路径：

1. 从 schema 中解析索引根页号
2. 通过 `IndexScanner` 遍历索引 B-Tree
3. 收集所有匹配的 rowid
4. 基于 rowid 遍历表 B-Tree 完成回表取数

这种做法在保持查询规划器简单的同时，也覆盖了基于索引访问的关键能力。

## 主程序行为

`src/main.cpp` 当前支持三类命令：

1. `.dbinfo`
2. `.tables`
3. `SELECT ...`

`.dbinfo`

- 读取页大小
- 读取第 1 页
- 使用 `PageView` 获取表数量

`.tables`

- 读取第 1 页
- 调用 `SchemaCatalog::TableNames()`

`SELECT`

- 使用 `SimpleSelectParser`
- 对 `count(*)` 做特殊处理
- 通过 `SelectExecutor` 执行一般行查询

## 当前设计权衡

相较于最初的过程式版本，当前结构已经清晰许多，但仍保留了一些有意的简化：

1. `SelectExecutor` 与 `IndexScanner` 仍承担了较多执行策略逻辑。
2. 目前尚未抽离独立的查询规划器对象。
3. 错误处理仍高度依赖 `assert`。
4. `RecordView::ColumnValue()` 目前统一返回字符串，因为外层查询结果同样以字符串形式格式化输出。
5. `SelectExecutor` 仍持有自己的页读取辅助逻辑，而不是直接依赖长期存在的 `DatabaseFile` 成员。

对于挑战范围而言，这些权衡是可接受的，但也正是下一步最自然的重构方向。

## 测试策略

当前项目包含三个测试可执行文件：

1. `varint_test`
2. `utils_test`
3. `btree_test`

`utils_test`

- SQL 解析器测试
- `CREATE TABLE` 解析测试
- `CREATE INDEX` 解析测试

`btree_test`

- 索引扫描测试
- 基于 `companies.db` 的等值查询测试
- 同时覆盖小结果集和大结果集

对于该代码库而言，最有价值的测试仍然是基于真实 SQLite 文件的集成式测试，因为许多问题只有在真实页布局下才会暴露。

## 后续重构方向

建议的后续演进方向如下：

1. 以结构化错误处理替换基于 `assert` 的失败路径。
2. 将 `SelectExecutor` 与 `IndexScanner` 中的文件读取逻辑统一迁移到共享的 `DatabaseFile` 成员。
3. 引入独立的查询规划器对象，以解耦“规划”和“执行”。
4. 用类型约束更强的查询计划结构替代当前的 `BaseInfo`。
5. 将解析器能力从单列等值条件扩展到更丰富的查询条件。

## 总结

当前实现将 SQLite 解析过程组织为一条分层流水线：

1. `DatabaseFile` 读取原始页数据
2. `PageView` 与各类页视图对象解释页结构
3. `RecordView` 解释记录载荷
4. `SchemaCatalog` 暴露模式元数据
5. `SimpleSelectParser` 解析用户 SQL
6. `SelectExecutor` 与 `IndexScanner` 执行查询

这一结构将二进制解析细节局部化，显著提升了代码可理解性，也比最初的过程式实现更易于维护，同时仍能满足 CodeCrafters SQLite 挑战当前阶段所需的功能范围。
