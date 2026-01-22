#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include <unordered_map>
#include "grahh.h"

class Engine;

class GraphSFMLVisualizer {
public:
    GraphSFMLVisualizer(const Graph& graph,
        const std::unordered_map<std::string, int>& values,
        const std::unordered_map<std::string, std::string>& originalExpressions,
        Engine& engine);

    void run();

private:
    const Graph& graph;
    const std::unordered_map<std::string, int>& values;
    const std::unordered_map<std::string, std::string>& originalExpressions;
    Engine& engine;

    sf::RenderWindow window;
    sf::Font font;
    sf::View view;

    float zoom = 1.0f;
    bool isDraggingView = false;
    bool isDraggingNode = false;
    std::string draggedNode;
    sf::Vector2f lastMousePos;
    sf::Vector2f dragOffset;
    sf::Vector2f viewOffset = { 0, 0 };

    bool showInfo = false;
    std::string selectedNode;
    sf::Vector2f infoWindowPos;

    // Структура для узла
    struct NodeVisual {
        std::string name;
        sf::Vector2f position;
        bool isDragging = false;

        // Графические элементы
        sf::CircleShape shape;
        sf::Text nameText;
        sf::Text valueText;

        // Данные
        bool hasValue = false;
        int value = 0;
        std::string expression;

        NodeVisual() = default;
        NodeVisual(const NodeVisual&) = delete;
        NodeVisual& operator=(const NodeVisual&) = delete;
        NodeVisual(NodeVisual&&) = default;
        NodeVisual& operator=(NodeVisual&&) = default;
    };

    // Структура для ребра
    struct EdgeVisual {
        std::string from;
        std::string to;
        sf::Vertex line[2];
        sf::ConvexShape arrow;

        EdgeVisual() = default;
        EdgeVisual(const EdgeVisual&) = delete;
        EdgeVisual& operator=(const EdgeVisual&) = delete;
        EdgeVisual(EdgeVisual&&) = default;
        EdgeVisual& operator=(EdgeVisual&&) = default;
    };

    std::unordered_map<std::string, NodeVisual> nodes;
    std::vector<EdgeVisual> edges;

    void initialize();
    void handleEvents();
    void update();
    void render();

    void layoutNodes();
    void createArrow(EdgeVisual& edge, const sf::Vector2f& from, const sf::Vector2f& to);
    void showNodeInfo(const std::string& nodeName);
    std::string getExpressionText(const std::string& varName) const;

    bool isMouseOverNode(const sf::Vector2f& mousePos, std::string& outNodeName) const;
};