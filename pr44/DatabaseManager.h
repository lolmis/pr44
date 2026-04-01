#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include <windows.h>
#include <sqlext.h>
#include <string>

class DatabaseManager {
private:
    SQLHENV hEnv;
    SQLHDBC hDbc;

public:
    DatabaseManager();
    ~DatabaseManager();

    bool connect(std::string connStr);
    void disconnect();

    // Группа 1
    bool addMaterial(const std::string& name, double quantity);
    bool createOrderTransaction(int employeeId, int productId, int quantity);

    // Группа 2
    void printTopProducts();

    // Группа 3 (Добавьте эти две строки!)
    void exportMaterialsToCSV(std::string filename);
    void searchEmployees(std::string name, std::string pos, double minSalary, int page);
    void printAuditLog();
    void printMaterials();     // Вывод таблицы Materials
    void printEmployees();     // Вывод таблицы Employees
    void printProducts();      // Вывод таблицы Products
    bool deleteMaterial(int id);
    void printShortStats();
    void clearAuditLog();

  
};

#endif