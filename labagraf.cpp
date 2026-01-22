#include <iostream>
#include "engin.h"

int main(){
    Engine engine;

    try {
        engine.addExpression("a = 5");
        engine.addExpression("b = 10");
        engine.addExpression("c = a + b");
        engine.addExpression("d = c * 2");

        engine.validate();

        std::cout << "No cycles detected\n";
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
    }

}