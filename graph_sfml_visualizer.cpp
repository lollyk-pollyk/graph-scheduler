#include "graph_sfml_visualizer.h"
#include "parser.h"
#include <iostream>
#include <cmath>
#include <random>
#include <sstream>
#include "engin.h"
#include <iomanip>

GraphSFMLVisualizer::GraphSFMLVisualizer(const Graph& graph,
    const std::unordered_map<std::string, int>& values,
    const std::unordered_map<std::string, std::string>& originalExpressions,
    Engine& engine)
    : graph(graph)
    , values(values)
    , originalExpressions(originalExpressions)
    , engine(engine)
{
    window.create(sf::VideoMode(1400, 900), "Expression Graph Visualizer", sf::Style::Close | sf::Style::Titlebar);
    window.setFramerateLimit(60);
    view = window.getDefaultView();

    if (!font.loadFromFile("arial.ttf")) {
        if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
            std::cerr << "Could not load font.\n";
        }
    }

    initialize();
}

void GraphSFMLVisualizer::initialize() {
    // Получаем все вершины
    auto vertices = graph.getAllVertices();

    // Добавляем переменные из выражений
    std::unordered_set<std::string> allVertices(vertices.begin(), vertices.end());
    for (const auto& pair : originalExpressions) {
        allVertices.insert(pair.first);
    }

    std::vector<std::string> allVerticesVec(allVertices.begin(), allVertices.end());
    auto graphEdges = graph.getAllEdges();

    // Создаем узлы
    for (size_t i = 0; i < allVerticesVec.size(); ++i) {
        const auto& name = allVerticesVec[i];

        bool hasExpression = (originalExpressions.find(name) != originalExpressions.end());
        bool hasValue = (values.find(name) != values.end());
        int currentValue = hasValue ? values.at(name) : 0;

        // Позиция в сетке
        int cols = static_cast<int>(std::ceil(std::sqrt(static_cast<double>(allVerticesVec.size()))));
        int row = static_cast<int>(i) / cols;
        int col = static_cast<int>(i) % cols;

        sf::Vector2f position = {
            static_cast<float>(200 + col * 250),
            static_cast<float>(150 + row * 200)
        };

        // Создаем узел
        NodeVisual node;
        node.name = name;
        node.hasValue = hasValue;
        node.value = currentValue;

        auto exprIt = originalExpressions.find(name);
        if (exprIt != originalExpressions.end()) {
            node.expression = exprIt->second;
        }
        else {
            node.expression = "?";
        }

        node.position = position;
        node.isDragging = false;

        // Основной круг узла
        node.shape.setRadius(45.0f);
        node.shape.setOrigin(45.0f, 45.0f);
        node.shape.setPosition(position);

        // Цвета
        sf::Color baseColor;
        sf::Color outlineColor;
        if (node.hasValue) {
            baseColor = sf::Color(70, 200, 70);
            outlineColor = sf::Color(40, 140, 40);
        }
        else {
            baseColor = sf::Color(70, 130, 220);
            outlineColor = sf::Color(40, 90, 160);
        }
        node.shape.setFillColor(baseColor);
        node.shape.setOutlineColor(outlineColor);
        node.shape.setOutlineThickness(3.0f);

        // Текст имени переменной
        node.nameText.setFont(font);
        node.nameText.setString(name);
        node.nameText.setCharacterSize(28);
        node.nameText.setFillColor(sf::Color::White);
        node.nameText.setStyle(sf::Text::Bold);

        sf::FloatRect nameBounds = node.nameText.getLocalBounds();
        node.nameText.setOrigin(nameBounds.width / 2, nameBounds.height / 2);
        node.nameText.setPosition(position.x, position.y - 25);

        // Текст значения (просто число)
        node.valueText.setFont(font);

        std::string valueStr;
        if (node.hasValue) {
            valueStr = std::to_string(node.value);
        }
        else {
            valueStr = "?";
        }
        node.valueText.setString(valueStr);
        node.valueText.setCharacterSize(32);
        node.valueText.setFillColor(sf::Color(255, 255, 220));

        sf::FloatRect valueBounds = node.valueText.getLocalBounds();
        node.valueText.setOrigin(valueBounds.width / 2, valueBounds.height / 2);
        node.valueText.setPosition(position.x, position.y + 20);

        // Добавляем узел
        nodes[name] = std::move(node);
    }

    // Создаем ребра
    for (const auto& edge : graphEdges) {
        if (nodes.find(edge.first) != nodes.end() &&
            nodes.find(edge.second) != nodes.end()) {

            EdgeVisual visualEdge;
            visualEdge.from = edge.first;
            visualEdge.to = edge.second;

            edges.push_back(std::move(visualEdge));
        }
    }
}

std::string GraphSFMLVisualizer::getExpressionText(const std::string& varName) const {
    auto it = originalExpressions.find(varName);
    if (it != originalExpressions.end()) {
        return varName + " = " + it->second;
    }
    return varName + " = ?";
}

void GraphSFMLVisualizer::layoutNodes() {
    std::vector<std::string> allNodeNames;
    for (const auto& pair : nodes) {
        allNodeNames.push_back(pair.first);
    }

    int cols = static_cast<int>(std::ceil(std::sqrt(static_cast<double>(allNodeNames.size()))));
    for (size_t i = 0; i < allNodeNames.size(); ++i) {
        const auto& name = allNodeNames[i];
        auto& node = nodes[name];

        int row = static_cast<int>(i) / cols;
        int col = static_cast<int>(i) % cols;

        node.position = {
            static_cast<float>(200 + col * 250),
            static_cast<float>(150 + row * 200)
        };
    }
}

void GraphSFMLVisualizer::createArrow(EdgeVisual& edge, const sf::Vector2f& from, const sf::Vector2f& to) {
    sf::Vector2f direction = to - from;
    float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);

    if (length < 1.0f) return;

    direction /= length;
    sf::Vector2f perpendicular(-direction.y, direction.x);

    float offset = 45.0f;
    sf::Vector2f start = from + direction * offset;
    sf::Vector2f end = to - direction * offset;

    edge.line[0] = sf::Vertex(start, sf::Color(140, 140, 140, 200));
    edge.line[1] = sf::Vertex(end, sf::Color(140, 140, 140, 200));

    edge.arrow.setPointCount(3);
    sf::Vector2f arrowBase = end - direction * 12.0f;

    edge.arrow.setPoint(0, end);
    edge.arrow.setPoint(1, arrowBase + perpendicular * 8.0f);
    edge.arrow.setPoint(2, arrowBase - perpendicular * 8.0f);

    edge.arrow.setFillColor(sf::Color(140, 140, 140, 200));
}

bool GraphSFMLVisualizer::isMouseOverNode(const sf::Vector2f& mousePos, std::string& outNodeName) const {
    for (const auto& pair : nodes) {
        float distance = std::sqrt(
            std::pow(mousePos.x - pair.second.position.x, 2) +
            std::pow(mousePos.y - pair.second.position.y, 2)
        );

        if (distance <= 45.0f) {
            outNodeName = pair.first;
            return true;
        }
    }
    return false;
}

void GraphSFMLVisualizer::showNodeInfo(const std::string& nodeName) {
    if (nodes.find(nodeName) == nodes.end()) return;

    const auto& node = nodes.at(nodeName);

    float x = node.position.x + 70.0f;
    float y = node.position.y - 120.0f;

    if (x + 420.0f > window.getSize().x) x = node.position.x - 490.0f;
    if (y + 160.0f > window.getSize().y) y = window.getSize().y - 180.0f;
    if (x < 20.0f) x = 20.0f;
    if (y < 20.0f) y = 20.0f;

    // Окно информации
    sf::RectangleShape infoBox(sf::Vector2f(460, 140));
    infoBox.setPosition(x, y);
    infoBox.setFillColor(sf::Color(30, 30, 45, 250));
    infoBox.setOutlineColor(sf::Color(120, 120, 170));
    infoBox.setOutlineThickness(2);
    window.draw(infoBox);

    // Заголовок
    sf::Text titleText;
    titleText.setFont(font);
    titleText.setString("Variable Info");
    titleText.setCharacterSize(20);
    titleText.setFillColor(sf::Color(200, 220, 255));
    titleText.setStyle(sf::Text::Bold);
    titleText.setPosition(x + 15, y + 10);
    window.draw(titleText);

    // Разделительная линия
    sf::RectangleShape divider(sf::Vector2f(430, 1));
    divider.setPosition(x + 15, y + 40);
    divider.setFillColor(sf::Color(100, 100, 140, 180));
    window.draw(divider);

    // Информация
    sf::Text infoText;
    infoText.setFont(font);
    infoText.setCharacterSize(18);
    infoText.setFillColor(sf::Color::White);
    infoText.setPosition(x + 15, y + 50);

    std::string info = "Name:     " + node.name + "\n";
    info += "Expr:     " + node.expression + "\n";
    if (node.hasValue) {
        info += "Value:    " + std::to_string(node.value);
    }
    else {
        info += "Value:    not computed";
    }

    infoText.setString(info);
    window.draw(infoText);

    // Статус бар
    sf::RectangleShape statusBar(sf::Vector2f(460, 25));
    statusBar.setPosition(x, y + 115);
    if (node.hasValue) {
        statusBar.setFillColor(sf::Color(60, 180, 60, 200));
    }
    else {
        statusBar.setFillColor(sf::Color(180, 120, 60, 200));
    }
    window.draw(statusBar);

    sf::Text statusText;
    statusText.setFont(font);
    statusText.setCharacterSize(14);
    statusText.setFillColor(sf::Color::White);
    statusText.setPosition(x + 15, y + 118);
    statusText.setString(node.hasValue ? "? Computed" : "? Pending");
    window.draw(statusText);
}

void GraphSFMLVisualizer::handleEvents() {
    sf::Event event;
    while (window.pollEvent(event)) {
        sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

        switch (event.type) {
        case sf::Event::Closed:
            window.close();
            break;

        case sf::Event::MouseButtonPressed:
            if (event.mouseButton.button == sf::Mouse::Left) {
                std::string nodeName;
                if (isMouseOverNode(mousePos, nodeName)) {
                    isDraggingNode = true;
                    draggedNode = nodeName;
                    dragOffset = nodes[nodeName].position - mousePos;
                    nodes[nodeName].isDragging = true;

                    showInfo = true;
                    selectedNode = nodeName;
                }
                else {
                    isDraggingView = true;
                    lastMousePos = mousePos;
                    showInfo = false;
                }
            }
            break;

        case sf::Event::MouseButtonReleased:
            if (event.mouseButton.button == sf::Mouse::Left) {
                isDraggingView = false;
                isDraggingNode = false;
                if (!draggedNode.empty()) {
                    nodes[draggedNode].isDragging = false;
                }
            }
            break;

        case sf::Event::MouseMoved:
            if (isDraggingNode && !draggedNode.empty()) {
                NodeVisual& node = nodes[draggedNode];
                sf::Vector2f targetPos = mousePos + dragOffset;

                float smoothness = 0.3f;
                node.position.x = node.position.x * (1 - smoothness) + targetPos.x * smoothness;
                node.position.y = node.position.y * (1 - smoothness) + targetPos.y * smoothness;

            }
            else if (isDraggingView) {
                sf::Vector2f delta = lastMousePos - mousePos;
                delta *= 0.5f;
                view.move(delta);
                window.setView(view);
                lastMousePos = mousePos;
            }
            break;

        case sf::Event::MouseWheelScrolled:
            if (event.mouseWheelScroll.delta > 0) {
                zoom *= 0.9f;
            }
            else {
                zoom *= 1.1f;
            }
            view.setSize(window.getDefaultView().getSize().x * zoom,
                window.getDefaultView().getSize().y * zoom);
            window.setView(view);
            break;

        case sf::Event::KeyPressed:
            if (event.key.code == sf::Keyboard::R) {
                view = window.getDefaultView();
                zoom = 1.0f;
                window.setView(view);
                layoutNodes();
            }
            else if (event.key.code == sf::Keyboard::Space) {
                layoutNodes();
            }
            else if (event.key.code == sf::Keyboard::Escape) {
                window.close();
            }
            else if (event.key.code == sf::Keyboard::I) {
                showInfo = false;
            }
            else if (event.key.code == sf::Keyboard::C) {
                if (!selectedNode.empty() && nodes.find(selectedNode) != nodes.end()) {
                    view.setCenter(nodes[selectedNode].position);
                    window.setView(view);
                }
            }
            break;
        }
    }
}

void GraphSFMLVisualizer::update() {
    for (auto& pair : nodes) {
        auto& node = pair.second;

        node.shape.setPosition(node.position);
        node.nameText.setPosition(node.position.x, node.position.y - 25);
        node.valueText.setPosition(node.position.x, node.position.y + 20);

        auto valueIt = values.find(node.name);
        bool nowHasValue = (valueIt != values.end());
        if (nowHasValue != node.hasValue || (nowHasValue && node.value != valueIt->second)) {
            node.hasValue = nowHasValue;
            if (nowHasValue) {
                node.value = valueIt->second;
                node.valueText.setString(std::to_string(node.value));
                node.shape.setFillColor(sf::Color(70, 200, 70));
                node.shape.setOutlineColor(sf::Color(40, 140, 40));
            }
            else {
                node.valueText.setString("?");
                node.shape.setFillColor(sf::Color(70, 130, 220));
                node.shape.setOutlineColor(sf::Color(40, 90, 160));
            }

            sf::FloatRect bounds = node.valueText.getLocalBounds();
            node.valueText.setOrigin(bounds.width / 2, bounds.height / 2);
        }
    }

    for (auto& edge : edges) {
        auto fromIt = nodes.find(edge.from);
        auto toIt = nodes.find(edge.to);

        if (fromIt != nodes.end() && toIt != nodes.end()) {
            createArrow(edge, fromIt->second.position, toIt->second.position);
        }
    }
}

void GraphSFMLVisualizer::render() {
    window.clear(sf::Color(20, 20, 30));

    // Рисуем ребра
    for (const auto& edge : edges) {
        window.draw(edge.line, 2, sf::Lines);
        window.draw(edge.arrow);
    }

    // Рисуем узлы
    for (const auto& pair : nodes) {
        const auto& node = pair.second;
        window.draw(node.shape);
    }

    for (const auto& pair : nodes) {
        const auto& node = pair.second;
        window.draw(node.nameText);
        window.draw(node.valueText);
    }

    if (showInfo && !selectedNode.empty() && nodes.find(selectedNode) != nodes.end()) {
        showNodeInfo(selectedNode);
    }

    // Панель управления
    sf::RectangleShape controlPanel(sf::Vector2f(300, 140));
    controlPanel.setPosition(15, 15);
    controlPanel.setFillColor(sf::Color(40, 40, 55, 220));
    controlPanel.setOutlineColor(sf::Color(80, 80, 110));
    controlPanel.setOutlineThickness(1);
    window.draw(controlPanel);

    sf::Text panelTitle;
    panelTitle.setFont(font);
    panelTitle.setString("Controls");
    panelTitle.setCharacterSize(18);
    panelTitle.setFillColor(sf::Color(200, 220, 255));
    panelTitle.setStyle(sf::Text::Bold);
    panelTitle.setPosition(25, 20);
    window.draw(panelTitle);

    sf::Text instruction;
    instruction.setFont(font);
    instruction.setString(
        "LMB + drag: Move camera\n"
        "Wheel: Zoom in/out\n"
        "R: Reset view\n"
        "Click node: Show info\n"
        "C: Center on node\n"
        "Space: Auto-layout\n"
        "ESC: Exit"
    );
    instruction.setCharacterSize(14);
    instruction.setFillColor(sf::Color(180, 200, 220));
    instruction.setPosition(25, 45);
    window.draw(instruction);

    // Статус бар
    sf::RectangleShape statusPanel(sf::Vector2f(window.getSize().x - 30, 30));
    statusPanel.setPosition(15, window.getSize().y - 45);
    statusPanel.setFillColor(sf::Color(40, 40, 55, 220));
    statusPanel.setOutlineColor(sf::Color(80, 80, 110));
    statusPanel.setOutlineThickness(1);
    window.draw(statusPanel);

    sf::Text statusText;
    statusText.setFont(font);
    statusText.setCharacterSize(14);
    statusText.setFillColor(sf::Color(180, 200, 220));
    statusText.setPosition(25, window.getSize().y - 40);

    std::string status = "Nodes: " + std::to_string(nodes.size()) +
        " | Edges: " + std::to_string(edges.size()) +
        " | Zoom: " + std::to_string(static_cast<int>(1.0f / zoom * 100)) + "%";

    if (!selectedNode.empty()) {
        status += " | Selected: " + selectedNode;
    }

    statusText.setString(status);
    window.draw(statusText);

    if (isDraggingNode && !draggedNode.empty()) {
        sf::Text dragText;
        dragText.setFont(font);
        dragText.setString("Dragging: " + draggedNode);
        dragText.setCharacterSize(16);
        dragText.setFillColor(sf::Color(255, 220, 100));
        dragText.setStyle(sf::Text::Bold);
        dragText.setPosition(25, window.getSize().y - 80);
        window.draw(dragText);
    }

    window.display();
}

void GraphSFMLVisualizer::run() {
    layoutNodes();

    while (window.isOpen()) {
        handleEvents();
        update();
        render();
    }
}