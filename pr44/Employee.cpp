#include "Employee.h"
#include <iostream>
#include <regex>

Employee::Employee(int id, std::string name, std::string pos, double sal)
    : id(id), fullName(name), position(pos), salary(sal) {
}

int Employee::getId() const { return id; }
std::string Employee::getName() const { return fullName; }

// Пример валидации через регулярные выражения 
bool Employee::validateEmail(const std::string& email) {
    const std::regex pattern(R"((\w+)(\.|_)?(\w*)@(\w+)(\.(\w+))+)");
    return std::regex_match(email, pattern);
}

bool Employee::validateSalary(double sal) {
    return sal >= 0; // Числовая валидация 
}

void Employee::displayInfo() const {
    std::cout << "ID: " << id << " | Имя: " << fullName
        << " | Должность: " << position << " | Зарплата: " << salary << std::endl;
}