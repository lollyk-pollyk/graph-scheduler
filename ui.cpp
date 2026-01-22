#include "ui.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <string>
#include <fstream>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#endif

UI::UI() {
#ifdef _WIN32
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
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

bool UI::confirmAction(const std::string& message) {
    std::cout << message << " (y/n): ";
    char choice = getChoice();
    return (choice == 'Y' || choice == 'y');
}


void UI::loadExpressionsFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Не удалось открыть файл: " + filename);
    }

    std::string line;
    int lineNum = 0;
    int successCount = 0;
    int errorCount = 0;

    std::cout << "\nЧтение файла: " << filename << "\n";
    std::cout << std::string(40, '-') << "\n";

    while (std::getline(file, line)) {
        lineNum++;

        line.erase(0, line.find_first_not_of(" \t"));
        if (line.empty() || line[0] == '#') {
            continue;
        }

        size_t commentPos = line.find('#');
        if (commentPos != std::string::npos) {
            line = line.substr(0, commentPos);
        }

        line.erase(line.find_last_not_of(" \t") + 1);

        if (line.empty()) continue;

        try {
            std::cout << "Строка " << lineNum << ": " << line << " ... ";
            engine.addExpression(line);
            std::cout << "OK\n";
            successCount++;
        }
        catch (const std::exception& e) {
            std::cout << "ERROR: " << e.what() << "\n";
            errorCount++;
        }
    }

    file.close();

    std::cout << std::string(40, '-') << "\n";
    std::cout << "Итог: успешно " << successCount
        << ", ошибок " << errorCount << "\n";

    if (errorCount == 0) {
        printSuccess("Файл успешно загружен!");
    }
    else {
        printWarning("Файл загружен с ошибками.");
    }
}

bool UI::exportExpressionsToFile(const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        printError("Не удалось создать файл: " + filename);
        return false;
    }

    try {
        auto& origExprs = engine.getOriginalExpressions();

        if (origExprs.empty()) {
            printError("Нет выражений для сохранения");
            file.close();
            return false;
        }

        file << "# Expressions exported from Calculation Engine\n";
        file << "# Format: variable = expression\n";
        file << "# Generated: " << __DATE__ << " " << __TIME__ << "\n";
        file << std::string(40, '#') << "\n\n";

        int count = 0;
        for (const auto& pair : origExprs) {
            file << pair.first << " = " << pair.second << "\n";
            count++;
        }

        file.close();
        printSuccess("Сохранено " + std::to_string(count) + " выражений в файл: " + filename);
        return true;

    }
    catch (const std::exception& e) {
        printError("Ошибка экспорта: " + std::string(e.what()));
        if (file.is_open()) {
            file.close();
        }
        return false;
    }
}

void UI::createExampleFile(const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        printError("Не удалось создать файл: " + filename);
        return;
    }

    file << "# Пример файла выражений для тестирования\n";
    file << "# Автоматически создан программой\n\n";
    file << "# Базовые переменные\n";
    file << "x = 10\n";
    file << "y = 20\n";
    file << "z = 30\n\n";
    file << "# Простые вычисления\n";
    file << "sum = x + y + z\n";
    file << "product = x * y * z\n";
    file << "average = sum / 3\n\n";
    file << "# Цепочка зависимостей (для теста ленивых вычислений)\n";
    file << "a = 5\n";
    file << "b = a * 3\n";
    file << "c = b + 10\n";
    file << "d = c - 2\n";
    file << "result = a + b + c + d\n\n";
    file << "# Пример с унарным минусом\n";
    file << "neg_x = -x\n";
    file << "neg_sum = -(x + y)\n";

    file.close();
    printSuccess("Пример файла создан: " + filename);
}

void UI::showFileFormatsHelp() {
    std::cout << "\nФормат файла выражений:\n";
    std::cout << std::string(40, '-') << "\n";
    std::cout << "1. Каждая строка содержит одно выражение\n";
    std::cout << "2. Формат: <переменная> = <выражение>\n";
    std::cout << "3. Комментарии начинаются с символа '#'\n";
    std::cout << "4. Пустые строки игнорируются\n";
    std::cout << "5. Поддерживаются пробелы и табуляции\n\n";

    std::cout << "Пример файла:\n";
    std::cout << std::string(40, '-') << "\n";
    std::cout << "# Это пример файла с выражениями\n";
    std::cout << "x = 10\n";
    std::cout << "y = 20\n";
    std::cout << "z = x + y  # сумма\n";
    std::cout << "sum = x + y + z\n";
    std::cout << "product = x * y * z\n";
    std::cout << std::string(40, '-') << "\n";
}



void UI::run() {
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
        std::cout << "   -> Экономит ресурсы для сложных зависимостей\n\n";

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

void UI::showLazyModeMenu() {
    while (true) {
        printHeader("РЕЖИМ ЛЕНИВЫХ ВЫЧИСЛЕНИЙ");

        std::vector<MenuItem> menuItems = {
            {"Добавить НОВУЮ переменную", [this]() { addExpression(); }, '1'},
            {"Переопределить переменную", [this]() { updateVariable(); }, '2'},
            {"Загрузить выражения из файла", [this]() { addExpressionFromFile(); }, '3'},
            {"Сохранить выражения в файл", [this]() { saveExpressionsToFile(); }, '4'},
            {"Вычислить конкретную переменную", [this]() { evaluateVariable(); }, '5'},
            {"Показать значение переменной", [this]() { showVariableValue(); }, '6'},
            {"Показать все выражения", [this]() { showAllExpressions(); }, '7'},
            {"Показать статус вычислений", [this]() { showComputationStatus(); }, '8'},
            {"Сбросить все вычисления", [this]() { resetAllComputations(); }, '9'},
            {"Вычислить ВСЕ переменные", [this]() { evaluateAll(); }, 'A'},
            {"Визуализировать граф зависимостей", [this]() { visualizeGraph(); }, 'V'},
            {"Очистить все выражения", [this]() { clearAll(); }, 'C'},
            {"Создать пример файла", [this]() {
                std::cout << "Введите имя файла [example.txt]: ";
                std::string name;
                std::getline(std::cin, name);
                if (name.empty()) name = "example.txt";
                createExampleFile(name);
                waitForKey();
            }, 'E'},
            {"Справка по формату файлов", [this]() { showFileFormatsHelp(); waitForKey(); }, 'H'},
            {"Выход", []() { exit(0); }, 'Q'}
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


void UI::showEagerModeMenu() {
    while (true) {
        printHeader("РЕЖИМ ПОСТОЯННЫХ ВЫЧИСЛЕНИЙ");

        std::vector<MenuItem> menuItems = {
            {"Добавить НОВУЮ переменную", [this]() { addExpression(); }, '1'},
            {"Переопределить переменную", [this]() { updateVariable(); }, '2'},
            {"Загрузить выражения из файла", [this]() { addExpressionFromFile(); }, '3'},
            {"Сохранить выражения в файл", [this]() { saveExpressionsToFile(); }, '4'},
            {"Вычислить и показать все", [this]() { evaluateAndShowAll(); }, '5'},
            {"Показать все выражения", [this]() { showAllExpressions(); }, '6'},
            {"Показать статус вычислений", [this]() { showComputationStatus(); }, '7'},
            {"Визуализировать граф зависимостей", [this]() { visualizeGraph(); }, '8'},
            {"Очистить все выражения", [this]() { clearAll(); }, '9'},
            {"Создать пример файла", [this]() {
                std::cout << "Введите имя файла [example.txt]: ";
                std::string name;
                std::getline(std::cin, name);
                if (name.empty()) name = "example.txt";
                createExampleFile(name);
                waitForKey();
            }, 'E'},
            {"Справка по формату файлов", [this]() { showFileFormatsHelp(); waitForKey(); }, 'H'},
            {"Выход", []() { exit(0); }, 'Q'}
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



void UI::addExpressionFromFile() {
    printHeader("ЗАГРУЗКА ВЫРАЖЕНИЙ ИЗ ФАЙЛА");

    std::cout << "Введите имя файла (например: expressions.txt): ";
    std::string filename;
    std::getline(std::cin, filename);

    if (filename.empty()) {
        printInfo("Отменено");
        waitForKey();
        return;
    }

   
    if (filename.find('.') == std::string::npos) {
        filename += ".txt";
        printInfo("Добавлено расширение .txt: " + filename);
    }


    std::ifstream testFile(filename);
    if (!testFile.good()) {
        testFile.close();
        std::cout << "\nФайл не найден: " << filename << "\n";
        std::cout << "Создать пример файла? (y/n): ";

        if (confirmAction("")) {
            createExampleFile(filename);
            printSuccess("Пример файла создан: " + filename);
        }
        else {
            printInfo("Отменено");
            waitForKey();
            return;
        }
    }
    else {
        testFile.close();
    }

    try {
 
        auto& currentExprs = engine.getOriginalExpressions();
        if (!currentExprs.empty()) {
            std::cout << "\nВ системе уже есть " << currentExprs.size() << " выражений.\n";
            if (!confirmAction("Загрузить новые выражения поверх существующих?")) {
                printInfo("Отменено");
                waitForKey();
                return;
            }
        }

        loadExpressionsFromFile(filename);

   
        if (currentMode == CalculationMode::Eager) {
            std::cout << "\nВычисление загруженных выражений...\n";
            engine.evaluate();
            printSuccess("Все выражения вычислены!");
        }
        else {

            engine.validate();
            printInfo("Для вычисления используйте соответствующие пункты меню.");
        }

    }
    catch (const std::exception& e) {
        printError(e.what());
    }

    waitForKey();
}

void UI::saveExpressionsToFile() {
    printHeader("СОХРАНЕНИЕ ВЫРАЖЕНИЙ В ФАЙЛ");

    auto& origExprs = engine.getOriginalExpressions();
    if (origExprs.empty()) {
        printWarning("Нет выражений для сохранения");
        waitForKey();
        return;
    }

    std::cout << "Текущее количество выражений: " << origExprs.size() << "\n\n";

    std::cout << "Введите имя файла для сохранения [expressions.txt]: ";
    std::string filename;
    std::getline(std::cin, filename);

    if (filename.empty()) {
        filename = "expressions.txt";
    }

    if (filename.find('.') == std::string::npos) {
        filename += ".txt";
    }

    std::ifstream testFile(filename);
    if (testFile.good()) {
        testFile.close();
        if (!confirmAction("Файл уже существует. Перезаписать?")) {
            printInfo("Отменено");
            waitForKey();
            return;
        }
    }
    else {
        testFile.close();
    }

    if (exportExpressionsToFile(filename)) {

        std::cout << "\nСодержимое сохраненного файла:\n";
        std::cout << std::string(40, '-') << "\n";

        std::ifstream checkFile(filename);
        std::string line;
        while (std::getline(checkFile, line)) {
            std::cout << line << "\n";
        }
        checkFile.close();

        std::cout << std::string(40, '-') << "\n";
    }

    waitForKey();
}



void UI::addExpression() {
    printHeader("ДОБАВЛЕНИЕ НОВОЙ ПЕРЕМЕННОЙ");

    std::cout << "Формат: <переменная> = <выражение>\n";
    std::cout << "Примеры:\n";
    std::cout << "  x = 5\n";
    std::cout << "  y = x + 3\n";
    std::cout << "  z = y * 2\n\n";

    std::cout << "ПРИМЕЧАНИЕ: Если переменная уже существует, используйте пункт '2'\n\n";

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
        printSuccess("Новая переменная добавлена успешно!");

        // В режиме постоянных вычислений вычисляем сразу
        if (currentMode == CalculationMode::Eager) {
            std::cout << "\nВычисление...\n";
            engine.evaluate();
            printSuccess("Вычислено!");
        }
        else {
            engine.validate();
            printInfo("Переменная добавлена. Для вычисления используйте соответствующие пункты меню.");
        }

    }
    catch (const std::exception& e) {
        std::string error = e.what();

        // Если переменная уже существует, предлагаем переопределить
        if (error.find("already exists") != std::string::npos ||
            error.find("already defined") != std::string::npos) {
            printError(error);
            std::cout << "\nИспользуйте пункт меню '2' для переопределения переменной.\n";
        }
        else {
            printError(error);
        }
    }

    waitForKey();
}


void UI::updateVariable() {
    printHeader("ПЕРЕОПРЕДЕЛЕНИЕ ПЕРЕМЕННОЙ");

    std::cout << "ВНИМАНИЕ: При переопределении:\n";
    std::cout << "1. Все переменные, зависящие от этой, будут УДАЛЕНЫ\n";
    std::cout << "2. Граф зависимостей будет перестроен корректно\n\n";

    // Показываем текущие переменные
    auto& origExprs = engine.getOriginalExpressions();
    if (origExprs.empty()) {
        printWarning("Нет сохраненных выражений");
        waitForKey();
        return;
    }

    std::cout << "Текущие переменные:\n";
    for (const auto& pair : origExprs) {
        std::cout << "  " << pair.first << " = " << pair.second << "\n";
    }
    std::cout << "\n";

    std::cout << "Введите новое выражение: ";
    std::string line;
    std::getline(std::cin, line);

    if (line.empty()) {
        printInfo("Отменено");
        waitForKey();
        return;
    }

    // Извлекаем имя переменной
    auto pos = line.find('=');
    if (pos == std::string::npos) {
        printError("Неверный формат: нет знака '='");
        waitForKey();
        return;
    }

    std::string varName = line.substr(0, pos);
    varName.erase(0, varName.find_first_not_of(" \t"));
    varName.erase(varName.find_last_not_of(" \t") + 1);

    if (varName.empty()) {
        printError("Пустое имя переменной");
        waitForKey();
        return;
    }

    // Проверяем существование
    if (!engine.hasVariable(varName)) {
        std::cout << "\nПеременная '" << varName << "' не существует.\n";
        std::cout << "Создать как новую переменную? (y/n): ";

        if (confirmAction("")) {
            try {
                engine.addExpression(line);
                printSuccess("Новая переменная создана: " + varName);
            }
            catch (const std::exception& e) {
                printError(e.what());
            }
        }
        else {
            printInfo("Отменено");
        }
        waitForKey();
        return;
    }

    // Находим зависимые переменные для предупреждения
    int dependentCount = 0;
    for (const auto& pair : origExprs) {
        if (pair.first == varName) continue;

        // Здесь нужно проверить зависимости, но для простоты просто предупредим
        dependentCount++;
    }

    if (dependentCount > 0) {
        std::cout << "\nНайдено " << dependentCount << " других переменных.\n";
        std::cout << "Те, что зависят от '" << varName << "', будут удалены.\n";
    }

    std::cout << "\nВы уверены, что хотите переопределить '" << varName << "'? (y/n): ";

    if (!confirmAction("")) {
        printInfo("Отменено");
        waitForKey();
        return;
    }

    try {
        engine.updateExpression(line);
        printSuccess("Переменная успешно переопределена!");

        if (dependentCount > 0) {
            printWarning("Зависимые переменные были удалены.");
            printInfo("При необходимости добавьте их заново.");
        }

        // Обновляем вычисления
        if (currentMode == CalculationMode::Eager) {
            std::cout << "\nПеревычисление...\n";
            engine.evaluate();
            printSuccess("Все выражения перевычислены!");
        }
        else {
            printInfo("Граф зависимостей обновлен.");
        }

    }
    catch (const std::exception& e) {
        printError(e.what());
    }

    waitForKey();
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

            if (engine.isVariableComputed(varName)) {
                int value = engine.getValueLazy(varName);
                std::cout << "Значение: " << value << " [ВЫЧИСЛЕНО]\n";
            }
            else {
                std::cout << "Значение: [НЕ ВЫЧИСЛЕНО]\n";
                std::cout << "Для вычисления используйте пункт меню '4'\n";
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

    if (!confirmAction("Вы уверены, что хотите сбросить все вычисленные значения?")) {
        printInfo("Отменено");
        waitForKey();
        return;
    }

    engine.resetAllComputations();
    printSuccess("Все вычисления сброшены!");
    printInfo("Теперь все переменные будут вычисляться заново при запросе.");

    waitForKey();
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

    if (!confirmAction("Вы уверены, что хотите удалить ВСЕ выражения?")) {
        printInfo("Отменено");
        waitForKey();
        return;
    }

    engine.clear();
    printSuccess("Все данные очищены!");
    printInfo("Теперь можно начать с чистого листа.");

    waitForKey();
}



void UI::demonstrateLazySequence() {
    printHeader("ДЕМОНСТРАЦИЯ ЛЕНИВЫХ ВЫЧИСЛЕНИЙ");

    std::cout << "Добро пожаловать в вычислительный движок с поддержкой ленивых вычислений!\n\n";

    std::cout << "Основные возможности:\n";
    std::cout << "1. Ленивые вычисления с мемоизацией\n";
    std::cout << "2. Работа с файлами (загрузка/сохранение)\n";
    std::cout << "3. Визуализация графа зависимостей (SFML)\n";
    std::cout << "4. Поддержка сложных математических выражений\n";
    std::cout << "5. Обнаружение циклических зависимостей\n\n";

    std::cout << "Поддерживаемые операции:\n";
    std::cout << "  - Арифметика: +, -, *, /\n";
    std::cout << "  - Унарный минус: -x\n";
    std::cout << "  - Скобки: ( )\n";
    std::cout << "  - Переменные: латинские буквы и подчеркивания\n\n";

    std::cout << "Пример использования:\n";
    std::cout << "  1. Создайте файл example.txt\n";
    std::cout << "  2. Добавьте выражения:\n";
    std::cout << "     x = 10\n";
    std::cout << "     y = x * 2\n";
    std::cout << "     z = y + 5\n";
    std::cout << "  3. Загрузите файл через меню\n";
    std::cout << "  4. Вычисляйте только нужные переменные!\n\n";
}

