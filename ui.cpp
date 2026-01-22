#include "ui.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

UI::UI() {
#ifdef _WIN32
    // Для русских букв в Windows
    SetConsoleCP(1251);        // Устанавливаем входящую кодировку
    SetConsoleOutputCP(1251);  // Устанавливаем исходящую кодировку
#endif
}

void UI::clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void UI::printHeader(const std::string& title) {
    clearScreen();
    std::cout << "========================================\n";
    std::cout << "          " << title << "\n";
    std::cout << "========================================\n\n";
}

void UI::printMenu(const std::vector<MenuItem>& items) {
    std::cout << "\nМеню:\n";
    for (size_t i = 0; i < items.size(); ++i) {
        std::cout << "  " << items[i].hotkey << ". " << items[i].name << "\n";
    }
    std::cout << "\nВыберите действие: ";
}

char UI::getChoice() {
    char choice;
    std::cin >> choice;
    std::cin.ignore(1000, '\n');
    return std::toupper(choice);
}

void UI::waitForKey() {
    std::cout << "\nНажмите Enter для продолжения...";
    std::cin.get();
}

void UI::printSuccess(const std::string& message) {
    std::cout << "[OK] " << message << "\n";
}

void UI::printError(const std::string& message) {
    std::cout << "[ERR] " << message << "\n";
}

void UI::printInfo(const std::string& message) {
    std::cout << "[i] " << message << "\n";
}

void UI::printWarning(const std::string& message) {
    std::cout << "[!] " << message << "\n";
}

// ========== ОСНОВНЫЕ ФУНКЦИИ ==========

void UI::run() {
    // Показываем демонстрацию LazySequence при запуске
    demonstrateLazySequence();
    waitForKey();

    showMainModeMenu();

    if (currentMode == CalculationMode::Lazy) {
        showLazyModeMenu();
    }
    else {
        showEagerModeMenu();
    }
}

void UI::showMainModeMenu() {
    while (currentMode == CalculationMode::Undefined) {
        printHeader("ВЫЧИСЛИТЕЛЬНЫЙ ДВИЖОК - ВЫБОР РЕЖИМА");

        std::cout << "Выберите режим вычислений:\n\n";
        std::cout << "1. Ленивые вычисления (Lazy Evaluation)\n";
        std::cout << "   -> Вычисления производятся только при необходимости\n";
        std::cout << "   -> Можно запрашивать значения отдельных переменных\n";
        std::cout << "   -> Экономит ресурсы для сложных зависимостей\n";
        std::cout << "   -> Поддерживает мемоизацию и сброс вычислений\n\n";

        std::cout << "2. Постоянные вычисления (Eager Evaluation)\n";
        std::cout << "   -> Все вычисляются сразу при добавлении\n";
        std::cout << "   -> Все значения всегда доступны\n";
        std::cout << "   -> Простая модель, предсказуемое поведение\n\n";

        std::cout << "Введите 1 или 2: ";

        char choice = getChoice();
        switch (choice) {
        case '1':
            currentMode = CalculationMode::Lazy;
            printSuccess("Выбран режим: Ленивые вычисления");
            waitForKey();
            break;
        case '2':
            currentMode = CalculationMode::Eager;
            printSuccess("Выбран режим: Постоянные вычисления");
            waitForKey();
            break;
        default:
            printError("Неверный выбор. Введите 1 или 2.");
            waitForKey();
        }
    }
}

// ========== РЕЖИМ ЛЕНИВЫХ ВЫЧИСЛЕНИЙ ==========

void UI::showLazyModeMenu() {
    while (true) {
        printHeader("РЕЖИМ ЛЕНИВЫХ ВЫЧИСЛЕНИЙ");

        std::vector<MenuItem> menuItems = {
            {"Добавить выражение", [this]() { addExpression(); }, '1'},
            {"Вычислить конкретную переменную", [this]() { evaluateVariable(); }, '2'},
            {"Показать значение переменной", [this]() { showVariableValue(); }, '3'},
            {"Показать все выражения", [this]() { showAllExpressions(); }, '4'},
            {"Показать статус вычислений", [this]() { showComputationStatus(); }, '5'},
            {"Сбросить все вычисления", [this]() { resetAllComputations(); }, '6'},
            {"Вычислить ВСЕ переменные", [this]() { evaluateAll(); }, '7'},
            {"Визуализировать граф зависимостей", [this]() { visualizeGraph(); }, '8'},
            {"Очистить все выражения", [this]() { clearAll(); }, '9'},
            {"Выход", []() { exit(0); }, '0'}
        };

        printMenu(menuItems);

        char choice = getChoice();
        bool found = false;

        for (const auto& item : menuItems) {
            if (std::toupper(choice) == item.hotkey) {
                item.action();
                found = true;
                break;
            }
        }

        if (!found) {
            printError("Неверный выбор. Попробуйте снова.");
            waitForKey();
        }
    }
}

void UI::evaluateVariable() {
    printHeader("ВЫЧИСЛЕНИЕ КОНКРЕТНОЙ ПЕРЕМЕННОЙ");

    std::cout << "Введите имя переменной для вычисления: ";
    std::string varName;
    std::getline(std::cin, varName);

    try {
        auto& origExprs = engine.getOriginalExpressions();
        auto it = origExprs.find(varName);

        if (it == origExprs.end()) {
            printError("Переменная '" + varName + "' не найдена.");
            waitForKey();
            return;
        }

        std::cout << "\nВычисляем: " << varName << " = " << it->second << "\n";
        std::cout << "Вычисление (ленивое)...\n";

        // В ленивом режиме используем computeVariable
        engine.computeVariable(varName);
        int value = engine.getValueLazy(varName);

        std::cout << "\n";
        printSuccess("Результат: " + varName + " = " + std::to_string(value));

    }
    catch (const std::exception& e) {
        printError(e.what());
    }

    waitForKey();
}

void UI::showVariableValue() {
    printHeader("ПОКАЗАТЬ ЗНАЧЕНИЕ ПЕРЕМЕННОЙ");

    std::cout << "Введите имя переменной: ";
    std::string varName;
    std::getline(std::cin, varName);

    try {
        auto& origExprs = engine.getOriginalExpressions();
        auto it = origExprs.find(varName);

        if (it == origExprs.end()) {
            printError("Переменная '" + varName + "' не найдена.");
        }
        else {
            std::cout << "\nПеременная: " << varName << "\n";
            std::cout << "Выражение: " << it->second << "\n";

            // Проверяем статус вычисления
            if (engine.isVariableComputed(varName)) {
                int value = engine.getValueLazy(varName);
                std::cout << "Значение: " << value << " [ВЫЧИСЛЕНО]\n";
            }
            else {
                std::cout << "Значение: [НЕ ВЫЧИСЛЕНО]\n";
                std::cout << "Для вычисления используйте пункт меню '2'\n";
            }
        }

    }
    catch (const std::exception& e) {
        printError(e.what());
    }

    waitForKey();
}

void UI::showComputationStatus() {
    printHeader("СТАТУС ВЫЧИСЛЕНИЙ");
    engine.printComputationStatus();
    waitForKey();
}

void UI::resetAllComputations() {
    printHeader("СБРОС ВЫЧИСЛЕНИЙ");

    std::cout << "Вы уверены, что хотите сбросить все вычисленные значения? (y/n): ";
    char choice = getChoice();

    if (choice == 'Y' || choice == 'y') {
        engine.resetAllComputations();
        printSuccess("Все вычисления сброшены!");
        printInfo("Теперь все переменные будут вычисляться заново при запросе.");
    }
    else {
        printInfo("Отменено");
    }

    waitForKey();
}

// ========== РЕЖИМ ПОСТОЯННЫХ ВЫЧИСЛЕНИЙ ==========

void UI::showEagerModeMenu() {
    while (true) {
        printHeader("РЕЖИМ ПОСТОЯННЫХ ВЫЧИСЛЕНИЙ");

        std::vector<MenuItem> menuItems = {
            {"Добавить выражение", [this]() { addExpression(); }, '1'},
            {"Вычислить и показать все", [this]() { evaluateAndShowAll(); }, '2'},
            {"Показать все выражения", [this]() { showAllExpressions(); }, '3'},
            {"Показать статус вычислений", [this]() { showComputationStatus(); }, '4'},
            {"Визуализировать граф зависимостей", [this]() { visualizeGraph(); }, '5'},
            {"Очистить все", [this]() { clearAll(); }, '6'},
            {"Выход", []() { exit(0); }, '7'}
        };

        printMenu(menuItems);

        char choice = getChoice();
        bool found = false;

        for (const auto& item : menuItems) {
            if (std::toupper(choice) == item.hotkey) {
                item.action();
                found = true;
                break;
            }
        }

        if (!found) {
            printError("Неверный выбор. Попробуйте снова.");
            waitForKey();
        }
    }
}

void UI::evaluateAndShowAll() {
    printHeader("ВЫЧИСЛЕНИЕ И ПОКАЗ ВСЕХ ЗНАЧЕНИЙ");

    try {
        engine.evaluate();
        printSuccess("Все выражения вычислены!");
        showAllExpressions();

    }
    catch (const std::exception& e) {
        printError(e.what());
        waitForKey();
    }
}

// ========== ОБЩИЕ ФУНКЦИИ ==========

void UI::addExpression() {
    printHeader("ДОБАВЛЕНИЕ ВЫРАЖЕНИЯ");

    std::cout << "Формат: <переменная> = <выражение>\n";
    std::cout << "Примеры:\n";
    std::cout << "  x = 5\n";
    std::cout << "  y = x + 3\n";
    std::cout << "  z = y * 2\n";
    std::cout << "  a = -(b + c)\n";
    std::cout << "  total = (price * quantity) - discount\n\n";

    std::cout << "Введите выражение (или пустую строку для отмены):\n> ";

    std::string line;
    std::getline(std::cin, line);

    if (line.empty()) {
        printInfo("Отменено");
        waitForKey();
        return;
    }

    try {
        engine.addExpression(line);
        printSuccess("Выражение добавлено успешно!");

        // В режиме постоянных вычислений вычисляем сразу
        if (currentMode == CalculationMode::Eager) {
            std::cout << "\nВычисление...\n";
            engine.evaluate();
            printSuccess("Вычислено!");
        }
        else {
            // В ленивом режиме просто валидируем граф
            engine.validate();
            printInfo("Выражение добавлено. Для вычисления используйте пункт '2' или '7'.");
        }

    }
    catch (const std::exception& e) {
        printError(e.what());
    }

    waitForKey();
}

void UI::visualizeGraph() {
    printHeader("ВИЗУАЛИЗАЦИЯ ГРАФА ЗАВИСИМОСТЕЙ");

    try {
        printInfo("Запуск визуализации...");
        printInfo("Управление в окне SFML:");
        printInfo("  - LMB + drag: Перемещение камеры");
        printInfo("  - Колёсико мыши: Масштаб");
        printInfo("  - R: Сброс вида");
        printInfo("  - Клик на узел: Информация");
        printInfo("  - C: Центрировать на выбранном узле");
        printInfo("  - Space: Авторазмещение узлов");
        printInfo("  - ESC: Выход из визуализации");

        std::cout << "\n";
        printWarning("Для возврата в консоль закройте окно SFML!");

        engine.visualizeGraphSFML();

        printSuccess("Визуализация завершена");

    }
    catch (const std::exception& e) {
        printError(std::string("Ошибка визуализации: ") + e.what());
    }

    waitForKey();
}

void UI::showAllExpressions() {
    printHeader("ВСЕ ВЫРАЖЕНИЯ");

    try {
        auto& origExprs = engine.getOriginalExpressions();

        if (origExprs.empty()) {
            printInfo("Нет сохраненных выражений");
        }
        else {
            std::cout << "Список выражений:\n";
            std::cout << std::string(60, '=') << "\n";

            for (const auto& pair : origExprs) {
                std::cout << std::setw(12) << std::left << pair.first
                    << " = " << pair.second;

                // Показываем статус вычисления
                if (engine.isVariableComputed(pair.first)) {
                    try {
                        int value = engine.getValueLazy(pair.first);
                        std::cout << "  ->  " << value << " [✓]";
                    }
                    catch (...) {
                        std::cout << "  ->  [ERROR]";
                    }
                }
                else {
                    std::cout << "  ->  [NOT COMPUTED]";
                }
                std::cout << "\n";
            }

            std::cout << std::string(60, '=') << "\n";
            std::cout << "Всего: " << origExprs.size() << " выражений\n";

            // Статистика вычислений
            int computedCount = 0;
            for (const auto& pair : origExprs) {
                if (engine.isVariableComputed(pair.first)) computedCount++;
            }
            std::cout << "Вычислено: " << computedCount << " из " << origExprs.size() << "\n";
        }

    }
    catch (const std::exception& e) {
        printError(e.what());
    }

    waitForKey();
}

void UI::evaluateAll() {
    printHeader("ВЫЧИСЛЕНИЕ ВСЕХ ВЫРАЖЕНИЙ");

    try {
        if (currentMode == CalculationMode::Lazy) {
            printInfo("Режим: Ленивые вычисления");
            printInfo("Вычисление всех переменных...");

            auto& origExprs = engine.getOriginalExpressions();
            for (const auto& pair : origExprs) {
                if (!engine.isVariableComputed(pair.first)) {
                    std::cout << "Вычисляем " << pair.first << "... ";
                    engine.computeVariable(pair.first);
                    std::cout << "OK\n";
                }
            }
        }
        else {
            printInfo("Режим: Постоянные вычисления");
            printInfo("Вычисление всех выражений...");
            engine.evaluate();
        }

        printSuccess("Все выражения успешно вычислены!");

    }
    catch (const std::exception& e) {
        printError(e.what());
    }

    waitForKey();
}

void UI::clearAll() {
    printHeader("ОЧИСТКА ВСЕХ ДАННЫХ");

    std::cout << "Вы уверены, что хотите удалить ВСЕ выражения? (y/n): ";
    char choice = getChoice();

    if (choice == 'Y' || choice == 'y') {
        engine.clear();
        printSuccess("Все данные очищены!");
        printInfo("Теперь можно начать с чистого листа.");
    }
    else {
        printInfo("Отменено");
    }

    waitForKey();
}

// ========== ДЕМОНСТРАЦИОННЫЕ ФУНКЦИИ ==========

void UI::demonstrateLazySequence() {
    printHeader("ДЕМОНСТРАЦИЯ ЛЕНИВЫХ ВЫЧИСЛЕНИЙ");

    std::cout << "Добро пожаловать в вычислительный движок с поддержкой ленивых вычислений!\n\n";

    std::cout << "Что такое ленивые вычисления (Lazy Evaluation)?\n";
    std::cout << "1. Вычисления выполняются только когда результат действительно нужен\n";
    std::cout << "2. Результаты кэшируются (мемоизация)\n";
    std::cout << "3. Экономит ресурсы при сложных зависимостях\n";
    std::cout << "4. Позволяет работать с бесконечными последовательностями\n\n";

    std::cout << "Пример использования:\n";
    std::cout << "  a = 10              # Немедленно вычисляется (константа)\n";
    std::cout << "  b = a * 2           # Не вычисляется до запроса\n";
    std::cout << "  c = b + 5           # Не вычисляется до запроса\n";
    std::cout << "  print(c)            # Только теперь вычисляются b и c\n\n";

    std::cout << "Особенности реализации:\n";
    std::cout << "  - LazyValue<T>: обертка для ленивого значения\n";
    std::cout << "  - LazySequence<T>: ленивая последовательность\n";
    std::cout << "  - Автоматическое обнаружение циклических зависимостей\n";
    std::cout << "  - Возможность сброса вычислений\n\n";
}