#include <string>
#include <regex>

class Validator {
public:
    static bool isValidName(const std::string& name) {
        // Паттерн: 
        // . - любой символ
        // {1,100} - длина от 1 до 100 символов
        // Это сработает для '1', 'Ткань', 'Нитки №10'
        std::regex pattern(R"(.{1,100})");

        return std::regex_match(name, pattern);
    }

    static bool isValidQuantity(double qty) {
        // Простое условие: число не должно быть отрицательным
        return qty >= 0;
    }
};