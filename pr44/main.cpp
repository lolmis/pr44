#include <iostream>
#include <string>
#include <iomanip>
#include "DatabaseManager.h"
#include "Validator.h"

struct CurrentUser {
    int id;
    std::string login;
    std::string role;
};

CurrentUser session = { 0, "Guest", "Guest" };

void loginSystem() {
    std::cout << "\n--- АВТОРИЗАЦИЯ ---" << std::endl;
    std::cout << "Введите логин: ";
    std::cin >> session.login;
    if (session.login == "admin") session.role = "Admin";
    else session.role = "Worker";
    std::cout << "Добро пожаловать, " << session.login << "! Ваша роль: " << session.role << std::endl;
}

bool hasAccess(std::string requiredRole) {
    if (session.role == "Admin") return true;
    return session.role == requiredRole;
}

int main() {
    setlocale(LC_ALL, "Russian");
    DatabaseManager db;

    std::string conn = "DRIVER={SQL Server};SERVER=localhost\\SQLEXPRESS;DATABASE=pr4;Trusted_Connection=yes;";

    if (db.connect(conn)) {
        std::cout << "Успешное подключение к БД 'Швейный цех'!" << std::endl;
        loginSystem();

        int choice;
        while (true) {
            std::cout << "\n========================================" << std::endl;
            std::cout << "   СИСТЕМА УПРАВЛЕНИЯ ШВЕЙНЫМ ЦЕХОМ" << std::endl;
            std::cout << "   Пользователь: " << session.login << " [" << session.role << "]" << std::endl;
            std::cout << "========================================" << std::endl;
            std::cout << "1. Добавить материал (CRUD)" << std::endl;
            std::cout << "2. Оформить заказ (Транзакция)" << std::endl;
            std::cout << "3. Аналитика: ТОП изделий" << std::endl;
            std::cout << "4. Поиск сотрудников (Пагинация)" << std::endl;
            std::cout << "5. Экспорт отчета в CSV" << std::endl;
            std::cout << "6. ПРОСМОТР ВСЕХ ТАБЛИЦ (Справочники)" << std::endl; 
            std::cout << "7. Удаление и очистка логов" << std::endl; // Новый пункт
            std::cout << "0. Выход" << std::endl;
            std::cout << "----------------------------------------" << std::endl;
            std::cout << "Ваш выбор: ";

            if (!(std::cin >> choice)) {
                std::cin.clear();
                std::cin.ignore(32767, '\n');
                continue;
            }

            if (choice == 1) {
                if (!hasAccess("Admin")) {
                    std::cout << "!!! ОТКАЗАНО В ДОСТУПЕ." << std::endl;
                }
                else {
                    std::string name; double qty;
                    std::cout << "\n[ДОБАВЛЕНИЕ МАТЕРИАЛА]\nНазвание: ";
                    std::cin.ignore(32767, '\n');
                    std::getline(std::cin, name);
                    std::cout << "Количество: "; std::cin >> qty;
                    if (Validator::isValidName(name) && Validator::isValidQuantity(qty)) {
                        if (db.addMaterial(name, qty)) std::cout << ">>> Сохранено!" << std::endl;
                    }
                }
                system("pause");
            }
            else if (choice == 2) {
                int empId, prodId, orderQty;
                std::cout << "\n[ЗАКАЗ]\nID сотрудника: "; std::cin >> empId;
                std::cout << "ID изделия: "; std::cin >> prodId;
                std::cout << "Количество: "; std::cin >> orderQty;
                if (db.createOrderTransaction(empId, prodId, orderQty)) std::cout << ">>> Оформлено!" << std::endl;
                system("pause");
            }
            else if (choice == 3) {
                db.printTopProducts();
                system("pause");
            }
            else if (choice == 4) {
                std::string sName, sPos; double minSal; int page;
                std::cin.ignore(32767, '\n');
                std::cout << "Имя (или '.'): "; std::getline(std::cin, sName); if (sName == ".") sName = "";
                std::cout << "Должность (или '.'): "; std::getline(std::cin, sPos); if (sPos == ".") sPos = "";
                std::cout << "Мин. зарплата: "; std::cin >> minSal;
                std::cout << "Страница: "; std::cin >> page;
                db.searchEmployees(sName, sPos, minSal, page);
                system("pause");
            }
            else if (choice == 5) {
                db.exportMaterialsToCSV("Materials_Report.csv");
                system("pause");
            }
            // --- НОВЫЙ БЛОК: ВЫВОД ТАБЛИЦ ---
            else if (choice == 6) {
                int sub;
                std::cout << "\n--- ВЫБЕРИТЕ ТАБЛИЦУ ДЛЯ ПРОСМОТРА ---" << std::endl;
                std::cout << "1. Материалы (Склад)\n2. Сотрудники\n3. Изделия\n4. Журнал аудита (История)\n0. Назад" << std::endl;
                std::cout << "Ваш выбор: ";
                std::cin >> sub;

                switch (sub) {
                case 1: db.printMaterials(); break;
                case 2: db.printEmployees(); break;
                case 3: db.printProducts(); break;
                case 4: db.printAuditLog(); break;
                default: break;
                }
                system("pause");
            }
            else if (choice == 7) {
                // ПРОВЕРКА ПРАВ: Удаление и очистка логов только для Админа
                if (!hasAccess("Admin")) {
                    std::cout << "!!! ДОСТУП ОГРАНИЧЕН (Только Admin)." << std::endl;
                }
                else {
                    std::cout << "\n--- СЕРВИСНЫЕ ФУНКЦИИ ---\n";
                    std::cout << "1. Удалить материал по ID\n2. Очистить весь аудит\n3. Общая статистика\nВыбор: ";
                    int sub; std::cin >> sub;

                    if (sub == 1) {
                        int id; std::cout << "Введите ID материала: "; std::cin >> id;
                        if (db.deleteMaterial(id)) std::cout << "Удалено!" << std::endl;
                    }
                    else if (sub == 2) db.clearAuditLog();
                    else if (sub == 3) db.printShortStats();
                }
                system("pause");
            }
            else if (choice == 0) break;
        }
    }
    else {
        std::cout << "Ошибка подключения!" << std::endl;
        system("pause");
    }
    return 0;
}