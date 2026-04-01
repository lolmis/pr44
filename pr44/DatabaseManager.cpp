#include "DatabaseManager.h"
#include <iostream>
#include <iomanip>
#include <fstream>

DatabaseManager::DatabaseManager() : hEnv(SQL_NULL_HENV), hDbc(SQL_NULL_HDBC) {
    SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &hEnv);
    SQLSetEnvAttr(hEnv, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3, 0);
    SQLAllocHandle(SQL_HANDLE_DBC, hEnv, &hDbc);
}

DatabaseManager::~DatabaseManager() { disconnect(); }

bool DatabaseManager::connect(std::string connStr) {
    SQLCHAR outStr[1024];
    SQLSMALLINT outLen;
    SQLRETURN ret = SQLDriverConnectA(hDbc, NULL, (SQLCHAR*)connStr.c_str(), SQL_NTS, outStr, 1024, &outLen, SQL_DRIVER_NOPROMPT);
    return (ret == SQL_SUCCESS || ret == SQL_SUCCESS_WITH_INFO);
}

// РЕАЛИЗАЦИЯ: Параметризованный CRUD
bool DatabaseManager::addMaterial(const std::string& name, double quantity) {
    SQLHSTMT hStmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);

    // Только параметры '?', никакой склейки строк!
    std::string sql = "INSERT INTO Materials (MaterialName, StockQuantity) VALUES (?, ?)";
    SQLPrepareA(hStmt, (SQLCHAR*)sql.c_str(), SQL_NTS);

    // Привязка параметров (SQLBindParameter)
    SQLBindParameter(hStmt, 1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 100, 0, (SQLPOINTER)name.c_str(), 0, NULL);
    SQLBindParameter(hStmt, 2, SQL_PARAM_INPUT, SQL_C_DOUBLE, SQL_DOUBLE, 0, 0, &quantity, 0, NULL);

    SQLRETURN ret = SQLExecute(hStmt);
    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    return (ret == SQL_SUCCESS);
}

// РЕАЛИЗАЦИЯ: Вызов хранимой процедуры (Группа 1)
bool DatabaseManager::createOrderTransaction(int employeeId, int productId, int quantity) {
    SQLHSTMT hStmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);

    std::string sql = "{CALL sp_CreateOrder(?, ?, ?)}";
    SQLPrepareA(hStmt, (SQLCHAR*)sql.c_str(), SQL_NTS);

    SQLBindParameter(hStmt, 1, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &employeeId, 0, NULL);
    SQLBindParameter(hStmt, 2, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &productId, 0, NULL);
    SQLBindParameter(hStmt, 3, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &quantity, 0, NULL);

    SQLRETURN ret = SQLExecute(hStmt);
    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    return (ret == SQL_SUCCESS);
}

void DatabaseManager::disconnect() {
    if (hDbc) { SQLDisconnect(hDbc); SQLFreeHandle(SQL_HANDLE_DBC, hDbc); }
    if (hEnv) SQLFreeHandle(SQL_HANDLE_ENV, hEnv);
}
void DatabaseManager::printTopProducts() {
    SQLHSTMT hStmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);

    std::string sql = "SELECT * FROM v_TopProductsReport";
    SQLExecDirectA(hStmt, (SQLCHAR*)sql.c_str(), SQL_NTS);

    SQLCHAR name[100];
    SQLINTEGER total;
    SQLINTEGER rank;

    std::cout << "\n--- ТОП ПРОДАВАЕМЫХ ИЗДЕЛИЙ ---\n";
    std::cout << std::left << std::setw(20) << "Название" << std::setw(10) << "Кол-во" << "Ранг" << std::endl;

    while (SQLFetch(hStmt) == SQL_SUCCESS) {
        SQLGetData(hStmt, 1, SQL_C_CHAR, name, 100, NULL);
        SQLGetData(hStmt, 2, SQL_C_SLONG, &total, 0, NULL);
        SQLGetData(hStmt, 3, SQL_C_SLONG, &rank, 0, NULL);

        std::cout << std::left << std::setw(20) << name << std::setw(10) << total << rank << std::endl;
    }

    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);

}

void DatabaseManager::searchEmployees(std::string name, std::string pos, double minSalary, int page) {
    SQLHSTMT hStmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);

    std::string sql = "{CALL sp_SearchEmployees(?, ?, ?, ?, ?)}";
    SQLPrepareA(hStmt, (SQLCHAR*)sql.c_str(), SQL_NTS);

    // Параметризация (защита от инъекций)
    SQLBindParameter(hStmt, 1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 100, 0, (SQLPOINTER)name.c_str(), 0, NULL);
    SQLBindParameter(hStmt, 2, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 50, 0, (SQLPOINTER)pos.c_str(), 0, NULL);
    SQLBindParameter(hStmt, 3, SQL_PARAM_INPUT, SQL_C_DOUBLE, SQL_DOUBLE, 0, 0, &minSalary, 0, NULL);
    int pageSize = 5;
    SQLBindParameter(hStmt, 4, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &page, 0, NULL);
    SQLBindParameter(hStmt, 5, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &pageSize, 0, NULL);

    SQLExecute(hStmt);

    // Код вывода результатов в консоль (аналогично printTopProducts)
    // ...
    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
}



void DatabaseManager::exportMaterialsToCSV(std::string filename) {
    SQLHSTMT hStmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);

    std::string sql = "SELECT MaterialID, MaterialName, StockQuantity FROM Materials";

    if (SQLExecDirectA(hStmt, (SQLCHAR*)sql.c_str(), SQL_NTS) != SQL_SUCCESS) {
        std::cout << ">>> Ошибка при формировании отчета в БД." << std::endl;
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
        return;
    }

    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cout << ">>> Ошибка: Не удалось создать файл " << filename << std::endl;
        return;
    }

    file << "ID;Наименование материала;Остаток на складе" << std::endl;

    SQLINTEGER id;
    SQLCHAR name[100];
    SQLDOUBLE qty;

    while (SQLFetch(hStmt) == SQL_SUCCESS) {
        SQLGetData(hStmt, 1, SQL_C_SLONG, &id, 0, NULL);
        SQLGetData(hStmt, 2, SQL_C_CHAR, name, 100, NULL);
        SQLGetData(hStmt, 3, SQL_C_DOUBLE, &qty, 0, NULL);
        file << id << ";" << name << ";" << qty << std::endl;
    }

    file.close();
    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);

    std::cout << ">>> ОТЧЕТ СФОРМИРОВАН: " << filename << std::endl;
}
void DatabaseManager::printMaterials() {
    SQLHSTMT hStmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);

    std::string sql = "SELECT MaterialID, MaterialName, StockQuantity FROM Materials";
    SQLExecDirectA(hStmt, (SQLCHAR*)sql.c_str(), SQL_NTS);

    SQLINTEGER id;
    SQLCHAR name[100];
    SQLDOUBLE qty;

    std::cout << "\n--- СПИСОК МАТЕРИАЛОВ НА СКЛАДЕ ---\n";
    std::cout << std::left << std::setw(5) << "ID" << std::setw(25) << "Наименование" << "Остаток" << std::endl;
    std::cout << "----------------------------------------------------" << std::endl;

    while (SQLFetch(hStmt) == SQL_SUCCESS) {
        SQLGetData(hStmt, 1, SQL_C_SLONG, &id, 0, NULL);
        SQLGetData(hStmt, 2, SQL_C_CHAR, name, 100, NULL);
        SQLGetData(hStmt, 3, SQL_C_DOUBLE, &qty, 0, NULL);

        std::cout << std::left << std::setw(5) << id << std::setw(25) << name << qty << std::endl;
    }
    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
}
void DatabaseManager::printEmployees() {
    SQLHSTMT hStmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);

    std::string sql = "SELECT EmployeeID, FullName, Position, Salary FROM Employees";
    SQLExecDirectA(hStmt, (SQLCHAR*)sql.c_str(), SQL_NTS);

    SQLINTEGER id;
    SQLCHAR name[100], pos[50];
    SQLDOUBLE salary;

    std::cout << "\n--- ШТАТ СОТРУДНИКОВ ---\n";
    std::cout << std::left << std::setw(5) << "ID" << std::setw(25) << "ФИО" << std::setw(20) << "Должность" << "Зарплата" << std::endl;
    std::cout << "----------------------------------------------------------------------" << std::endl;

    while (SQLFetch(hStmt) == SQL_SUCCESS) {
        SQLGetData(hStmt, 1, SQL_C_SLONG, &id, 0, NULL);
        SQLGetData(hStmt, 2, SQL_C_CHAR, name, 100, NULL);
        SQLGetData(hStmt, 3, SQL_C_CHAR, pos, 50, NULL);
        SQLGetData(hStmt, 4, SQL_C_DOUBLE, &salary, 0, NULL);

        std::cout << std::left << std::setw(5) << id << std::setw(25) << name << std::setw(20) << pos << salary << std::endl;
    }
    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
}
void DatabaseManager::printProducts() {
    SQLHSTMT hStmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);

    std::string sql = "SELECT ProductID, ProductName FROM Products";
    SQLExecDirectA(hStmt, (SQLCHAR*)sql.c_str(), SQL_NTS);

    SQLINTEGER id;
    SQLCHAR name[100];

    std::cout << "\n--- КАТАЛОГ ГОТОВЫХ ИЗДЕЛИЙ ---\n";
    std::cout << std::left << std::setw(10) << "ID" << "Название изделия" << std::endl;
    std::cout << "------------------------------------------" << std::endl;

    while (SQLFetch(hStmt) == SQL_SUCCESS) {
        SQLGetData(hStmt, 1, SQL_C_SLONG, &id, 0, NULL);
        SQLGetData(hStmt, 2, SQL_C_CHAR, name, 100, NULL);

        std::cout << std::left << std::setw(10) << id << name << std::endl;
    }
    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
}
void DatabaseManager::printAuditLog() {
    SQLHSTMT hStmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);

    // Берем последние 10 записей для краткости
    std::string sql = "SELECT TOP 10 TableName, ActionType, OldValue, NewValue, ChangeDate FROM AuditLog ORDER BY ChangeDate DESC";
    SQLExecDirectA(hStmt, (SQLCHAR*)sql.c_str(), SQL_NTS);

    SQLCHAR tbl[50], act[20], oldV[200], newV[200], cDate[30];

    std::cout << "\n--- ЖУРНАЛ ИЗМЕНЕНИЙ (АУДИТ) ---\n";
    std::cout << std::left << std::setw(15) << "Таблица" << std::setw(10) << "Действие" << std::setw(25) << "Было" << std::setw(25) << "Стало" << "Дата" << std::endl;
    std::cout << "----------------------------------------------------------------------------------------------------" << std::endl;

    while (SQLFetch(hStmt) == SQL_SUCCESS) {
        SQLGetData(hStmt, 1, SQL_C_CHAR, tbl, 50, NULL);
        SQLGetData(hStmt, 2, SQL_C_CHAR, act, 20, NULL);
        SQLGetData(hStmt, 3, SQL_C_CHAR, oldV, 200, NULL);
        SQLGetData(hStmt, 4, SQL_C_CHAR, newV, 200, NULL);
        SQLGetData(hStmt, 5, SQL_C_CHAR, cDate, 30, NULL);

        std::cout << std::left << std::setw(15) << tbl << std::setw(10) << act << std::setw(25) << oldV << std::setw(25) << newV << cDate << std::endl;
    }
    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
}
bool DatabaseManager::deleteMaterial(int id) {
    SQLHSTMT hStmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);

    std::string sql = "DELETE FROM Materials WHERE MaterialID = ?";
    SQLPrepareA(hStmt, (SQLCHAR*)sql.c_str(), SQL_NTS);
    SQLBindParameter(hStmt, 1, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    SQLRETURN ret = SQLExecute(hStmt);
    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    return (ret == SQL_SUCCESS);
}
void DatabaseManager::printShortStats() {
    SQLHSTMT hStmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);

    // Считаем количество записей в двух таблицах сразу
    std::string sql = "SELECT (SELECT COUNT(*) FROM Employees), (SELECT COUNT(*) FROM Materials)";
    SQLExecDirectA(hStmt, (SQLCHAR*)sql.c_str(), SQL_NTS);

    int empCount, matCount;
    if (SQLFetch(hStmt) == SQL_SUCCESS) {
        SQLGetData(hStmt, 1, SQL_C_SLONG, &empCount, 0, NULL);
        SQLGetData(hStmt, 2, SQL_C_SLONG, &matCount, 0, NULL);
        std::cout << "\n>>> КРАТКАЯ СВОДКА: Сотрудников в штате: " << empCount
            << " | Типов материалов: " << matCount << std::endl;
    }
    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
}
void DatabaseManager::clearAuditLog() {
    SQLHSTMT hStmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);

    std::string sql = "TRUNCATE TABLE AuditLog"; // Полная очистка таблицы
    if (SQLExecDirectA(hStmt, (SQLCHAR*)sql.c_str(), SQL_NTS) == SQL_SUCCESS)
        std::cout << ">>> Журнал аудита успешно очищен." << std::endl;
    else
        std::cout << ">>> Ошибка при очистке журнала." << std::endl;

    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
}
