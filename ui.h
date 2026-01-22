#pragma once
#include "engin.h"
#include <string>
#include <functional>
#include <vector>

// Структура для команд меню
struct MenuItem {
    std::string name;
    std::function<void()> action;
    char hotkey;
};

// Режимы вычислений
enum class CalculationMode {
    Lazy,
    Eager,
    Undefined
};

// Основной класс UI
class UI {
public:
    UI();
    void run();

private:
    Engine engine;
    CalculationMode currentMode = CalculationMode::Undefined;

    // Главные меню
    void showMainModeMenu();
    void showLazyModeMenu();
    void showEagerModeMenu();

    // Общие функции
    void addExpression();
    void visualizeGraph();
    void showAllExpressions();
    void evaluateAll();
    void clearAll();

    // Ленивые вычисления
    void evaluateVariable();
    void showVariableValue();
    void showComputationStatus();  // Новый метод
    void resetAllComputations();   // Новый метод

    // Постоянные вычисления
    void evaluateAndShowAll();

    // Вспомогательные функции
    void printHeader(const std::string& title);
    void printMenu(const std::vector<MenuItem>& items);
    char getChoice();
    void waitForKey();
    void clearScreen();

    // Утилиты отображения
    void printSuccess(const std::string& message);
    void printError(const std::string& message);
    void printInfo(const std::string& message);
    void printWarning(const std::string& message);

    // Демонстрационные функции
    void demonstrateLazySequence();  // Новый метод для демонстрации LazySequence
};