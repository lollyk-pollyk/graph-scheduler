#pragma once
#include "engin.h"
#include <string>
#include <functional>
#include <vector>


struct MenuItem {
    std::string name;
    std::function<void()> action;
    char hotkey;
};


enum class CalculationMode {
    Lazy,
    Eager,
    Undefined
};


class UI {
public:
    UI();
    void run();

private:
    Engine engine;
    CalculationMode currentMode = CalculationMode::Undefined;

    void showMainModeMenu();
    void showLazyModeMenu();
    void showEagerModeMenu();

    void addExpression();
    void addExpressionFromFile();
    void saveExpressionsToFile();
    void visualizeGraph();
    void showAllExpressions();
    void evaluateAll();
    void clearAll();
    void updateVariable();

    void evaluateVariable();
    void showVariableValue();
    void showComputationStatus();
    void resetAllComputations();


    void evaluateAndShowAll();


    void printHeader(const std::string& title);
    void printMenu(const std::vector<MenuItem>& items);
    char getChoice();
    void waitForKey();
    void clearScreen();
    bool confirmAction(const std::string& message);


    void printSuccess(const std::string& message);
    void printError(const std::string& message);
    void printInfo(const std::string& message);
    void printWarning(const std::string& message);


    void demonstrateLazySequence();


    void loadExpressionsFromFile(const std::string& filename);
    bool exportExpressionsToFile(const std::string& filename);
    void showFileFormatsHelp();
    void createExampleFile(const std::string& filename);
};