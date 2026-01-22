#include "ui.h"
#include <iostream>

int main() {
    std::cout << std::unitbuf;
    std::cin.tie(&std::cout);

    try {
        UI ui;
        ui.run();
        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
}