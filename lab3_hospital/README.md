# 实验三 医院诊疗信息管理系统（Qt + MySQL）

## 功能

- 登录 / 注册：`User` 表校验用户名密码，错误有提示；注册时检查用户名重复
- 患者管理（必做）：
  - 列表显示：`QSqlTableModel + QTableView`，中文表头，按创建时间倒序
  - 查询：姓名 / 身份证号 / 手机号 模糊匹配，无结果时界面有提示
  - 新增 / 修改：表单校验必填项、身份证 18 位、手机号格式，保存后列表刷新
  - 删除：先确认再删，删除失败显示数据库原始报错
- 性别列自定义代理：数据库存 1/0，界面显示“男/女”，双击单元格用下拉框编辑
- 医生管理 / 科室管理为选做内容，本工程未实现（欢迎页按钮置灰）
- 顶栏显示开发者姓名和学号

## 环境

- Qt 5.12.11（MinGW 7.3.0 64-bit）
- MySQL 8.0（本机 127.0.0.1:3306，账号密码见 `database.cpp` 顶部）
- Qt 官方 MinGW 包不带 MySQL 驱动，需要先自行编译 QMYSQL 插件，见下文

## 数据库准备

```bash
mysql -u root -p < sql/schema.sql
```

脚本会创建 `hospital` 库、五张表（Patient / User / Doctor / Department / History）和种子数据。
默认登录账号：`admin` / `123456`。

## 编译运行

Qt Creator 打开 `Hospital.pro` 直接构建运行；或命令行：

```bash
mkdir build && cd build
qmake ../Hospital.pro
mingw32-make
```

## QMYSQL 驱动说明

Qt 5.12.11 官方 MinGW 包只带 QSQLITE / QODBC / QPSQL，没有 QMYSQL。本机编译方法：

1. 从 Qt 源码库取 `qtbase` v5.12.11 中 `src/plugins/sqldrivers/mysql/` 下的
   `qsql_mysql.cpp`、`qsql_mysql_p.h`、`main.cpp`、`mysql.json`；
2. 用一个只包含这些文件的 qmake 工程，指定 MySQL 8.0 的 `include` 和 `lib` 目录编译出 `qsqlmysql.dll`
   （Qt 5.12.11 的源码已经处理了 MySQL 8 删除 `my_bool` 的问题，无需改代码）；
3. `qsqlmysql.dll` 放入 `<Qt>/5.12.11/mingw73_64/plugins/sqldrivers/`；
4. MySQL 自带的 `libmysql.dll`、`libssl-3-x64.dll`、`libcrypto-3-x64.dll` 放入
   `<Qt>/5.12.11/mingw73_64/bin/`（放插件目录 Qt 找不到，必须在 PATH 上的目录）。

## 目录结构

```
mainwindow.*         QStackedWidget 宿主 + 顶栏（返回/标题/开发者信息）
loginpage.*          登录页（登录、注册入口）
registerdialog.*     注册对话框（用户名唯一性、密码二次确认）
welcomepage.*        欢迎页（患者/医生/科室三个入口）
patientpage.*        患者管理（列表、查询、删除、性别代理）
patienteditpage.*    新增/编辑患者表单
sexdelegate.*        性别列自定义代理
database.*           数据库连接单例（QMYSQL，连接失败给出明确提示）
sql/schema.sql       建库建表脚本 + 种子数据
```
