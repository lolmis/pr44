#pragma once
#include <string>
#include <vector>

class Employee {
private:
    int id;
    std::string fullName;
    std::string position;
    double salary;

public:
    Employee(int id, std::string name, std::string pos, double sal);

    // Геттеры
    int getId() const;
    std::string getName() const;

    // Валидация данных (Требование ТЗ: std::regex) 
    static bool validateEmail(const std::string& email);
    static bool validateSalary(double sal);

    void displayInfo() const;
};