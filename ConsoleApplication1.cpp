/**
 * OceanRoute Nav: Tactical Edition (FINAL UPGRADED VERSION)
 * Role: Senior C++ Developer Integration
 * Features:
 * 1. Dynamic Docking Queue Visualization (Dashes next to ports).
 * 2. Real-time Algorithm Search Animation (Replays the search process).
 * 3. Interactive Subgraphs (Ghosting irrelevant routes).
 * 4. Multi-leg Segment Inspection (Click path segments for details).
 * 5. Layover Cost Logic (>12h wait penalization).
 */

#include <SFML/Graphics.hpp>
#include <iostream>
#include <fstream>
#include <string>
#include <cmath>
#include <iomanip>  
#include <sstream>  

using namespace std;

// ============================================================
// PART 1: CUSTOM DATA STRUCTURES (NO STL CONTAINERS)
// ============================================================

// Utility for Time
int timeToMinutes(string t) {
    int colonPos = -1;
    for (int i = 0; i < t.length(); i++) {
        if (t[i] == ':') { colonPos = i; break; }
    }
    if (colonPos == -1) return 0;
    string hrStr = t.substr(0, colonPos);
    string minStr = t.substr(colonPos + 1);
    return stoi(hrStr) * 60 + stoi(minStr);
}

string formatDuration(int totalMinutes) {
    int days = totalMinutes / 1440;
    int hours = (totalMinutes % 1440) / 60;
    int mins = totalMinutes % 60;
    string s = "";
    if (days > 0) s += to_string(days) + "d ";
    if (hours > 0) s += to_string(hours) + "h ";
    s += to_string(mins) + "m";
    return s;
}

// Custom Queue
template <typename T>
class Queue {
private:
    struct QNode { T data; QNode* next; QNode(T d) : data(d), next(nullptr) {} };
    QNode* front, * rear;
public:
    Queue() { front = rear = nullptr; }
    void enqueue(T val) {
        QNode* temp = new QNode(val);
        if (!rear) { front = rear = temp; return; }
        rear->next = temp; rear = temp;
    }
    void dequeue() {
        if (!front) return;
        QNode* temp = front; front = front->next;
        if (!front) rear = nullptr; delete temp;
    }
    bool isEmpty() { return front == nullptr; }
    T getFront() { if (!front) return T(); return front->data; }
    void clear() { while (!isEmpty()) dequeue(); }
};

// Custom Stack
template <typename T>
class Stack {
private:
    struct SNode { T data; SNode* next; SNode(T d) : data(d), next(nullptr) {} };
    SNode* top;
public:
    Stack() { top = nullptr; }
    void push(T val) { SNode* temp = new SNode(val); temp->next = top; top = temp; }
    void pop() { if (top) { SNode* temp = top; top = top->next; delete temp; } }
    T peek() { return top ? top->data : T(); }
    bool isEmpty() { return top == nullptr; }
};

// Domain Object: Route
class Route {
private:
    string destination, date, depTime, arrTime, company;
    int cost, durationMinutes, depMinutes, arrMinutes;
public:
    Route(string dest, string d, string dt, string at, int c, string comp) {
        destination = dest; date = d; depTime = dt; arrTime = at; cost = c; company = comp;
        depMinutes = timeToMinutes(depTime);
        arrMinutes = timeToMinutes(arrTime);
        if (arrMinutes < depMinutes) durationMinutes = (1440 - depMinutes) + arrMinutes;
        else durationMinutes = arrMinutes - depMinutes;
    }
    Route() : cost(0), durationMinutes(0) {}
    string getDestination() { return destination; }
    int getCost() { return cost; }
    string getCompany() { return company; }
    string getTime() { return depTime; }
    string getArrTime() { return arrTime; }
    int getDuration() { return durationMinutes; }
    int getDepMinutes() { return depMinutes; }
};

class Node {
public:
    Route data; Node* next;
    Node(Route r) { data = r; next = nullptr; }
};

class LinkedList {
private:
    Node* head;
    int _size;
public:
    LinkedList() { head = nullptr; _size = 0; }
    void addRoute(Route r) {
        Node* newNode = new Node(r);
        if (head == nullptr) head = newNode;
        else { Node* temp = head; while (temp->next != nullptr) temp = temp->next; temp->next = newNode; }
        _size++;
    }
    Node* getHead() { return head; }
    int size() { return _size; }
};

// Custom Vector
template <typename T>
class Vector {
private:
    T* arr; int capacity, currentSize;
    void resize() {
        capacity *= 2; T* newArr = new T[capacity];
        for (int i = 0; i < currentSize; i++) newArr[i] = arr[i];
        delete[] arr; arr = newArr;
    }
public:
    Vector() { capacity = 5; currentSize = 0; arr = new T[capacity]; }
    Vector(const Vector& other) { // Copy Constructor
        capacity = other.capacity; currentSize = other.currentSize;
        arr = new T[capacity];
        for (int i = 0; i < currentSize; i++) arr[i] = other.arr[i];
    }
    Vector& operator=(const Vector& other) {
        if (this != &other) {
            delete[] arr;
            capacity = other.capacity; currentSize = other.currentSize;
            arr = new T[capacity];
            for (int i = 0; i < currentSize; i++) arr[i] = other.arr[i];
        }
        return *this;
    }
    ~Vector() { delete[] arr; }
    void push_back(T data) { if (currentSize == capacity) resize(); arr[currentSize] = data; currentSize++; }
    int size() { return currentSize; }
    T& operator[](int index) { return arr[index]; }
    void clear() { currentSize = 0; }
};

// MinHeap for Priority Queue
template <typename T>
class MinHeap {
private:
    struct HeapNode { double priority; T data; };
    HeapNode* heapArr; int capacity, heapSize;
    void heapifyUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (heapArr[index].priority < heapArr[parent].priority) {
                HeapNode temp = heapArr[index]; heapArr[index] = heapArr[parent]; heapArr[parent] = temp; index = parent;
            }
            else break;
        }
    }
    void heapifyDown(int index) {
        int smallest = index; int left = 2 * index + 1; int right = 2 * index + 2;
        if (left < heapSize && heapArr[left].priority < heapArr[smallest].priority) smallest = left;
        if (right < heapSize && heapArr[right].priority < heapArr[smallest].priority) smallest = right;
        if (smallest != index) {
            HeapNode temp = heapArr[index]; heapArr[index] = heapArr[smallest]; heapArr[smallest] = temp; heapifyDown(smallest);
        }
    }
public:
    MinHeap(int cap = 1000) { capacity = cap; heapSize = 0; heapArr = new HeapNode[capacity]; }
    bool isEmpty() { return heapSize == 0; }
    void push(T val, double p) {
        if (heapSize == capacity) return;
        heapArr[heapSize].data = val; heapArr[heapSize].priority = p; heapifyUp(heapSize); heapSize++;
    }
    T pop() {
        if (isEmpty()) return T();
        T root = heapArr[0].data; heapArr[0] = heapArr[heapSize - 1]; heapSize--; heapifyDown(0); return root;
    }
    ~MinHeap() { delete[] heapArr; }
};

// ============================================================
// PART 2: GRAPH & LOGIC
// ============================================================

class PortNode {
public:
    string name; int parkingFee; float x, y;
    LinkedList routes;
    // Innovation: Visual Queue Logic
    // We simulate congestion based on connectivity (degree)
    int congestionLevel;

    PortNode(string n = "", int fee = 0) { name = n; parkingFee = fee; x = 0; y = 0; congestionLevel = 0; }
};

class OceanGraph {
private:
    Vector<PortNode> ports;

    // Innovation: Store Search History for Animation
    Vector<int> searchHistory;

    double calculateHeuristic(int u, int target) {
        float x1 = ports[u].x; float y1 = ports[u].y; float x2 = ports[target].x; float y2 = ports[target].y;
        return std::sqrt(std::pow(x2 - x1, 2) + std::pow(y2 - y1, 2)) * 0.5; // Scale heuristic
    }

public:
    Vector<int> getSearchHistory() { return searchHistory; }
    void clearSearchHistory() { searchHistory.clear(); }

    int getPortIndex(string cityName) {
        for (int i = 0; i < ports.size(); i++) if (ports[i].name == cityName) return i;
        return -1;
    }
    int addPort(string cityName) {
        int index = getPortIndex(cityName); if (index != -1) return index;
        PortNode newPort(cityName, 0); ports.push_back(newPort); return ports.size() - 1;
    }
    void loadCharges(string filename) {
        ifstream file(filename); if (!file.is_open()) return;
        string name; int fee; while (file >> name >> fee) { int index = addPort(name); ports[index].parkingFee = fee; }
        file.close();
    }
    void loadRoutes(string filename) {
        ifstream file(filename); if (!file.is_open()) return;
        string origin, dest, date, dep, arr, company; int cost;
        while (file >> origin >> dest >> date >> dep >> arr >> cost >> company) {
            int originIdx = addPort(origin); addPort(dest);
            Route newRoute(dest, date, dep, arr, cost, company); ports[originIdx].routes.addRoute(newRoute);
            ports[originIdx].congestionLevel++; // Increase visual congestion
        }
        file.close();
    }

    void setPortPosition(string name, float x, float y) {
        int idx = getPortIndex(name); if (idx != -1) { ports[idx].x = x; ports[idx].y = y; }
    }

    void assignCoordinates() {
        // Hardcoded map coordinates for the visualizer
        setPortPosition("Vancouver", 180, 170); setPortPosition("LosAngeles", 200, 230);
        setPortPosition("Montreal", 315, 175); setPortPosition("NewYork", 310, 200);
        setPortPosition("Oslo", 600, 110); setPortPosition("Stockholm", 630, 110);
        setPortPosition("Helsinki", 660, 105); setPortPosition("Copenhagen", 600, 135);
        setPortPosition("Hamburg", 590, 145); setPortPosition("Rotterdam", 575, 150);
        setPortPosition("Antwerp", 580, 155); setPortPosition("London", 560, 150);
        setPortPosition("Dublin", 540, 145); setPortPosition("Lisbon", 530, 210);
        setPortPosition("Marseille", 590, 195); setPortPosition("Genoa", 605, 190);
        setPortPosition("Athens", 655, 215); setPortPosition("Istanbul", 680, 205);
        setPortPosition("Alexandria", 675, 240); setPortPosition("Jeddah", 710, 285);
        setPortPosition("Doha", 770, 275); setPortPosition("Dubai", 790, 270);
        setPortPosition("AbuDhabi", 785, 275); setPortPosition("Karachi", 825, 285);
        setPortPosition("Mumbai", 850, 315); setPortPosition("Colombo", 880, 360);
        setPortPosition("Chittagong", 930, 295); setPortPosition("Singapore", 980, 385);
        setPortPosition("Jakarta", 990, 425); setPortPosition("Manila", 1050, 320);
        setPortPosition("HongKong", 1020, 295); setPortPosition("Shanghai", 1060, 255);
        setPortPosition("Busan", 1100, 235); setPortPosition("Tokyo", 1145, 225);
        setPortPosition("Osaka", 1130, 235); setPortPosition("Durban", 700, 490);
        setPortPosition("CapeTown", 650, 505); setPortPosition("PortLouis", 795, 460);
        setPortPosition("Melbourne", 1070, 535); setPortPosition("Sydney", 1110, 520);
    }
    Vector<PortNode>& getPorts() { return ports; }

    // DIJKSTRA: Cheapest Path
    Vector<int> findPathDijkstra(int startIdx, int endIdx, string filterCompany) {
        clearSearchHistory(); // Reset animation data
        if (startIdx == -1 || endIdx == -1) return Vector<int>();
        int n = ports.size();
        int* dist = new int[n]; int* parent = new int[n]; int* arrivalTimes = new int[n];
        bool* visited = new bool[n];
        for (int i = 0; i < n; i++) { dist[i] = 1000000000; parent[i] = -1; arrivalTimes[i] = 0; visited[i] = false; }

        dist[startIdx] = 0; MinHeap<int> pq; pq.push(startIdx, 0);

        while (!pq.isEmpty()) {
            int u = pq.pop();

            // Record history for animation
            if (!visited[u]) {
                searchHistory.push_back(u);
                visited[u] = true;
            }

            if (u == endIdx) break;

            int currentArrTime = arrivalTimes[u];
            Node* temp = ports[u].routes.getHead();
            while (temp != nullptr) {
                if (filterCompany != "ALL" && filterCompany != "" && temp->data.getCompany() != filterCompany) { temp = temp->next; continue; }

                int v = getPortIndex(temp->data.getDestination());
                int ticketCost = temp->data.getCost();
                int depTime = temp->data.getDepMinutes();
                int travelDuration = temp->data.getDuration();

                int timeOfDay = currentArrTime % 1440;
                int waitTime = (depTime >= timeOfDay) ? (depTime - timeOfDay) : ((1440 - timeOfDay) + depTime);

                // FEATURE: Layover Cost Logic (> 12 hours)
                int extraFee = (waitTime > 720) ? ports[u].parkingFee : 0;

                int totalNewCost = dist[u] + ticketCost + extraFee;

                if (v != -1 && totalNewCost < dist[v]) {
                    dist[v] = totalNewCost; parent[v] = u; arrivalTimes[v] = currentArrTime + waitTime + travelDuration;
                    pq.push(v, dist[v]);
                }
                temp = temp->next;
            }
        }
        Vector<int> path;
        if (dist[endIdx] != 1000000000) {
            int curr = endIdx; while (curr != -1) { path.push_back(curr); curr = parent[curr]; }
            // Reverse
            for (int i = 0; i < path.size() / 2; i++) { int temp = path[i]; path[i] = path[path.size() - 1 - i]; path[path.size() - 1 - i] = temp; }
        }
        delete[] dist; delete[] parent; delete[] arrivalTimes; delete[] visited;
        return path;
    }

    // A*: Fastest Path
    Vector<int> findPathAStar(int startIdx, int endIdx, string filterCompany) {
        clearSearchHistory(); // Reset animation data
        if (startIdx == -1 || endIdx == -1) return Vector<int>();
        int n = ports.size();
        int* g_score = new int[n]; int* parent = new int[n];
        bool* visited = new bool[n];
        for (int i = 0; i < n; i++) { g_score[i] = 1000000000; parent[i] = -1; visited[i] = false; }

        g_score[startIdx] = 0; MinHeap<int> openSet;
        openSet.push(startIdx, calculateHeuristic(startIdx, endIdx));

        while (!openSet.isEmpty()) {
            int u = openSet.pop();

            // Record history for animation
            if (!visited[u]) {
                searchHistory.push_back(u);
                visited[u] = true;
            }

            if (u == endIdx) break;

            Node* temp = ports[u].routes.getHead();
            while (temp != nullptr) {
                if (filterCompany != "ALL" && filterCompany != "" && temp->data.getCompany() != filterCompany) { temp = temp->next; continue; }

                int v = getPortIndex(temp->data.getDestination());
                int travelTime = temp->data.getDuration();

                if (v != -1) {
                    int tentative_g = g_score[u] + travelTime;
                    if (tentative_g < g_score[v]) {
                        parent[v] = u; g_score[v] = tentative_g;
                        openSet.push(v, tentative_g + calculateHeuristic(v, endIdx));
                    }
                }
                temp = temp->next;
            }
        }
        Vector<int> path;
        if (g_score[endIdx] != 1000000000) {
            int curr = endIdx; while (curr != -1) { path.push_back(curr); curr = parent[curr]; }
            for (int i = 0; i < path.size() / 2; i++) { int temp = path[i]; path[i] = path[path.size() - 1 - i]; path[path.size() - 1 - i] = temp; }
        }
        delete[] g_score; delete[] parent; delete[] visited;
        return path;
    }
};

// ============================================================
// PART 3: UI CLASSES
// ============================================================

class InputBox {
public:
    sf::RectangleShape box; sf::Text text; sf::Text label; string value; bool isSelected;
    InputBox(float x, float y, float w, float h, string lbl, sf::Font& font) {
        box.setPosition(x, y); box.setSize(sf::Vector2f(w, h)); box.setFillColor(sf::Color(0, 20, 40));
        box.setOutlineColor(sf::Color::Cyan); box.setOutlineThickness(1);
        label.setFont(font); label.setString(lbl); label.setCharacterSize(10);
        label.setFillColor(sf::Color::Cyan); label.setPosition(x, y - 12);
        text.setFont(font); text.setCharacterSize(14); text.setFillColor(sf::Color::White); text.setPosition(x + 5, y + 4);
        isSelected = false; value = "";
    }
    void handleEvent(sf::Event event) {
        if (!isSelected) return;
        if (event.type == sf::Event::TextEntered) {
            if (event.text.unicode == 8) { if (!value.empty()) value.pop_back(); }
            else if (event.text.unicode < 128 && event.text.unicode != 13) { value += static_cast<char>(event.text.unicode); }
        }
        text.setString(value + "_");
    }
    void updateSelection(sf::Vector2i mousePos, bool click) {
        if (click) {
            if (box.getGlobalBounds().contains(mousePos.x, mousePos.y)) { isSelected = true; box.setOutlineColor(sf::Color::Green); box.setOutlineThickness(2); }
            else { isSelected = false; box.setOutlineColor(sf::Color::Cyan); box.setOutlineThickness(1); }
        }
        text.setString(value + (isSelected ? "_" : ""));
    }
    void setValue(string val) { value = val; text.setString(value); }
    string getValue() { return value; }
    void draw(sf::RenderWindow* win) { win->draw(box); win->draw(label); win->draw(text); }
};

class Button {
public:
    sf::RectangleShape box; sf::Text text; bool state;
    Button(float x, float y, float w, float h, string initialText, sf::Font& font, sf::Color baseColor) {
        box.setPosition(x, y); box.setSize(sf::Vector2f(w, h)); box.setFillColor(baseColor);
        box.setOutlineColor(sf::Color::White); box.setOutlineThickness(1);
        text.setFont(font); text.setString(initialText); text.setCharacterSize(12); text.setFillColor(sf::Color::White);
        sf::FloatRect bounds = text.getLocalBounds();
        text.setPosition(x + (w - bounds.width) / 2, y + (h - bounds.height) / 2 - 2); state = true;
    }
    bool isClicked(sf::Vector2i mousePos) { return box.getGlobalBounds().contains(mousePos.x, mousePos.y); }
    void toggle(string textA, string textB) {
        state = !state;
        if (state) { box.setFillColor(sf::Color(200, 150, 0)); text.setString(textA); text.setFillColor(sf::Color::Black); }
        else { box.setFillColor(sf::Color(100, 0, 200)); text.setString(textB); text.setFillColor(sf::Color::White); }
        sf::FloatRect bounds = text.getLocalBounds();
        text.setPosition(box.getPosition().x + (box.getSize().x - bounds.width) / 2, box.getPosition().y + (box.getSize().y - bounds.height) / 2 - 2);
    }
    void draw(sf::RenderWindow* win) { win->draw(box); win->draw(text); }
};

// ============================================================
// PART 4: SHIP AGENT FOR SIMULATION
// ============================================================

class ShipAgent {
public:
    Vector<int> path;
    int currentLeg;
    float currentT;
    bool isWaiting;
    float waitTimer;
    float moveSpeed;
    bool finished;
    string companyName;

    ShipAgent() { finished = true; }

    void start(Vector<int>& newPath, float speed, string comp) {
        path = newPath;
        currentLeg = 0;
        currentT = 0.0f;
        moveSpeed = speed;
        isWaiting = false;
        waitTimer = 0;
        companyName = comp;
        finished = (path.size() < 2);
    }

    void update(float dt) {
        if (finished) return;
        if (isWaiting) {
            waitTimer -= dt;
            if (waitTimer <= 0) isWaiting = false;
            return;
        }
        currentT += moveSpeed * dt;
        if (currentT >= 1.0f) {
            currentT = 0.0f;
            isWaiting = true;
            waitTimer = 1.0f; // Visual wait
            currentLeg++;
            if (currentLeg >= path.size() - 1) {
                finished = true;
            }
        }
    }

    void draw(sf::RenderWindow* window, Vector<PortNode>& ports, sf::Font& font) {
        if (finished) return;
        int u = path[currentLeg]; int v = path[currentLeg + 1];
        float x1 = ports[u].x; float y1 = ports[u].y;
        float x2 = ports[v].x; float y2 = ports[v].y;
        float curX = x1 + (x2 - x1) * currentT;
        float curY = y1 + (y2 - y1) * currentT;

        sf::ConvexShape ship;
        ship.setPointCount(3);
        ship.setPoint(0, sf::Vector2f(0, 0));
        ship.setPoint(1, sf::Vector2f(-12, -6));
        ship.setPoint(2, sf::Vector2f(-12, 6));
        ship.setPosition(curX, curY);

        if (isWaiting) ship.setFillColor(sf::Color::Red);
        else ship.setFillColor(sf::Color::Cyan);

        ship.setOutlineColor(sf::Color::White);
        ship.setOutlineThickness(1);
        float angle = atan2(y2 - y1, x2 - x1) * 180 / 3.14159;
        ship.setRotation(angle);
        window->draw(ship);

        sf::Text tag; tag.setFont(font);
        tag.setString(companyName);
        tag.setCharacterSize(10);
        tag.setFillColor(sf::Color::Yellow);
        tag.setPosition(curX - 20, curY - 20);
        window->draw(tag);
    }
};

// ============================================================
// PART 5: MAP RENDERER & VISUALIZATION LOGIC
// ============================================================

class MapRenderer {
private:
    sf::RenderWindow* window; sf::Texture worldMapTexture; sf::Sprite mapSprite; sf::Font font; sf::Clock animationClock;

    // Animation Logic
    float animationProgress;
    bool isAnimating;

    // Helper: Draw Arrow Head for Multi-Leg Visualization
    void drawArrow(float x1, float y1, float x2, float y2, sf::Color c) {
        float angle = atan2(y2 - y1, x2 - x1);
        float arrowLen = 10.0f;
        float arrowAngle = 0.5f; // Radians

        // Midpoint
        float mx = (x1 + x2) / 2; float my = (y1 + y2) / 2;

        sf::Vertex line[] = { sf::Vertex(sf::Vector2f(x1, y1), c), sf::Vertex(sf::Vector2f(x2, y2), c) };
        window->draw(line, 2, sf::Lines);

        // Arrowhead
        sf::Vertex head[] = {
            sf::Vertex(sf::Vector2f(mx, my), c),
            sf::Vertex(sf::Vector2f(mx - arrowLen * cos(angle - arrowAngle), my - arrowLen * sin(angle - arrowAngle)), c),
            sf::Vertex(sf::Vector2f(mx, my), c),
            sf::Vertex(sf::Vector2f(mx - arrowLen * cos(angle + arrowAngle), my - arrowLen * sin(angle + arrowAngle)), c)
        };
        window->draw(head, 4, sf::Lines);
    }

    void drawLayoverRing(float x, float y, float time, sf::Color c) {
        int segments = 8; float radius = 18.0f; float rotationSpeed = time * 50.0f;
        for (int i = 0; i < segments; i++) {
            float angle = (i * 360.0f / segments) + rotationSpeed;
            float rad = angle * 3.14159f / 180.0f;
            sf::CircleShape dot(2); dot.setPosition(x + radius * cos(rad), y + radius * sin(rad));
            dot.setOrigin(1.5f, 1.5f); dot.setFillColor(c); window->draw(dot);
        }
    }

public:
    MapRenderer(sf::RenderWindow* win) {
        window = win;
        if (!worldMapTexture.loadFromFile("world_map.jpg")) cout << "Error: world_map.jpg not found! Ensure it is in the directory." << endl;
        mapSprite.setTexture(worldMapTexture); float scaleFactor = 1240.0f / worldMapTexture.getSize().x;
        mapSprite.setScale(scaleFactor, scaleFactor); mapSprite.setColor(sf::Color(80, 80, 80));
        if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) cout << "Warning: Font not found." << endl;
        animationProgress = 0; isAnimating = false;
    }
    sf::Font& getFont() { return font; }

    void startAnimation() { isAnimating = true; animationProgress = 0; animationClock.restart(); }
    void stopAnimation() { isAnimating = false; }

    // --- MAIN DRAWING LOOP ---
    void drawNavMode(OceanGraph& model, sf::Vector2i mousePos, int startIdx, int endIdx, Vector<int>& costPath, Vector<int>& timePath, string filterCompany, string visualFilter, bool bottomPrioritizeCost, Vector<int>& searchHistory) {
        window->draw(mapSprite);
        Vector<PortNode>& ports = model.getPorts();
        float time = animationClock.getElapsedTime().asSeconds();

        // 1. Draw Subgraph (Background Routes)
        sf::Color netColor(0, 255, 0, 70);
        sf::Color ghostColor(255, 255, 255, 10); // Ghost mode for filtered graph

        for (int i = 0; i < ports.size(); i++) {
            Node* temp = ports[i].routes.getHead();
            while (temp != nullptr) {
                // FEATURE: Interactive Subgraph (Ghosting)
                bool isVisible = (visualFilter == "ALL" || temp->data.getCompany() == visualFilter);

                int destIdx = model.getPortIndex(temp->data.getDestination());
                if (destIdx != -1) {
                    sf::Color c = isVisible ? netColor : ghostColor;
                    if (isVisible || visualFilter == "ALL") {
                        sf::Vertex line[] = { sf::Vertex(sf::Vector2f(ports[i].x, ports[i].y), c), sf::Vertex(sf::Vector2f(ports[destIdx].x, ports[destIdx].y), c) };
                        window->draw(line, 2, sf::Lines);
                    }
                }
                temp = temp->next;
            }
        }

        // 2. Algorithm Animation (Real-time Node Evaluation)
        if (isAnimating && searchHistory.size() > 0) {
            animationProgress += 0.5f; // Speed of animation
            int limit = (int)animationProgress;
            if (limit >= searchHistory.size()) limit = searchHistory.size();

            for (int i = 0; i < limit; i++) {
                int pIdx = searchHistory[i];
                sf::CircleShape scan(6);
                scan.setOrigin(6, 6); scan.setPosition(ports[pIdx].x, ports[pIdx].y);
                scan.setFillColor(bottomPrioritizeCost ? sf::Color(255, 215, 0, 150) : sf::Color(180, 50, 255, 150));
                window->draw(scan);
            }
            if (limit == searchHistory.size()) isAnimating = false; // Stop when done
        }

        // 3. Draw Active Path (Arrow Chains)
        Vector<int>& activePath = bottomPrioritizeCost ? costPath : timePath;
        sf::Color activeColor = bottomPrioritizeCost ? sf::Color(255, 215, 0) : sf::Color(180, 50, 255);

        // Draw path ONLY if animation is done or not running
        if (!isAnimating && activePath.size() > 1) {
            for (int i = 0; i < activePath.size() - 1; i++) {
                drawArrow(ports[activePath[i]].x, ports[activePath[i]].y, ports[activePath[i + 1]].x, ports[activePath[i + 1]].y, activeColor);
            }

            // Path Details Logic (Hover/Click Segments)
            int currentArr = 0;
            string comp = (filterCompany == "" || filterCompany == "ALL") ? "ALL" : filterCompany;

            for (int i = 0; i < activePath.size() - 1; i++) {
                int u = activePath[i]; int v = activePath[i + 1];
                Node* temp = ports[u].routes.getHead(); Route best; int val = 1e9;

                // Find best route for this segment
                while (temp) {
                    if ((comp == "ALL" || temp->data.getCompany() == comp) && model.getPortIndex(temp->data.getDestination()) == v) {
                        int metric = bottomPrioritizeCost ? temp->data.getCost() : temp->data.getDuration();
                        if (metric < val) { val = metric; best = temp->data; }
                    }
                    temp = temp->next;
                }

                int dep = best.getDepMinutes(); int tod = currentArr % 1440;
                int wait = (i == 0) ? 0 : ((dep >= tod) ? (dep - tod) : ((1440 - tod) + dep));

                // Draw Wait Indicator
                if (wait > 0) {
                    drawLayoverRing(ports[u].x, ports[u].y, time, activeColor);
                    if (wait > 720) { // High wait warning
                        sf::Text wTag; wTag.setFont(font); wTag.setString("LONG WAIT"); wTag.setCharacterSize(8); wTag.setPosition(ports[u].x - 20, ports[u].y - 20); wTag.setFillColor(sf::Color::Red); window->draw(wTag);
                    }
                }

                // FEATURE: Segment Click Interaction
                float mx = (ports[u].x + ports[v].x) / 2; float my = (ports[u].y + ports[v].y) / 2;
                if (abs(mousePos.x - mx) < 15 && abs(mousePos.y - my) < 15) {
                    sf::RectangleShape tip(sf::Vector2f(140, 50)); tip.setPosition(mousePos.x + 10, mousePos.y); tip.setFillColor(sf::Color(0, 0, 0, 220)); tip.setOutlineColor(activeColor); tip.setOutlineThickness(1);
                    window->draw(tip);
                    sf::Text tipT; tipT.setFont(font); tipT.setCharacterSize(10); tipT.setPosition(mousePos.x + 15, mousePos.y + 5); tipT.setFillColor(sf::Color::White);
                    tipT.setString(best.getCompany() + "\nCost: $" + to_string(best.getCost()) + "\nTime: " + to_string(best.getDuration()) + "m");
                    window->draw(tipT);
                }

                currentArr += wait + best.getDuration();
            }
        }

        // 4. Draw Ports & Docking Queues
        for (int i = 0; i < ports.size(); i++) {
            if (ports[i].x == 0) continue;

            // Draw Node
            sf::CircleShape dot(4); dot.setOrigin(4, 4); dot.setPosition(ports[i].x, ports[i].y);
            float dx = mousePos.x - ports[i].x; float dy = mousePos.y - ports[i].y;
            bool isHovered = (sqrt(dx * dx + dy * dy) < 15);

            if (i == startIdx) { dot.setFillColor(sf::Color::Green); dot.setRadius(6); }
            else if (i == endIdx) { dot.setFillColor(sf::Color::Cyan); dot.setRadius(6); }
            else if (isHovered) { dot.setFillColor(sf::Color::White); dot.setRadius(6); }
            else dot.setFillColor(sf::Color(150, 150, 150));
            window->draw(dot);

            // FEATURE: Visual Docking Queue (Dashes next to port)
            // Represents "Congestion" based on route count
            int qSize = ports[i].congestionLevel / 2; // Scale down
            if (qSize > 5) qSize = 5; // Cap visual
            for (int k = 0; k < qSize; k++) {
                sf::RectangleShape dash(sf::Vector2f(2, 6));
                dash.setFillColor(sf::Color(255, 100, 100)); // Red dashes
                dash.setPosition(ports[i].x + 8 + (k * 4), ports[i].y - 3);
                window->draw(dash);
            }

            // Name Tag
            if (i == startIdx || i == endIdx || isHovered) {
                sf::Text nameTag; nameTag.setFont(font); nameTag.setString(ports[i].name);
                nameTag.setCharacterSize(12); nameTag.setFillColor(sf::Color::White);
                nameTag.setPosition(ports[i].x + 10, ports[i].y - 15);
                sf::RectangleShape bg(sf::Vector2f(nameTag.getLocalBounds().width + 4, 16));
                bg.setPosition(ports[i].x + 8, ports[i].y - 15); bg.setFillColor(sf::Color(0, 0, 0, 150));
                window->draw(bg); window->draw(nameTag);
            }
        }

        // UI Panel
        sf::RectangleShape bar(sf::Vector2f(1240, 50)); bar.setPosition(0, 550); bar.setFillColor(sf::Color(0, 0, 0, 200)); bar.setOutlineColor(sf::Color::Cyan); bar.setOutlineThickness(2);
        window->draw(bar);

        sf::Text status; status.setFont(font); status.setCharacterSize(18); status.setFillColor(sf::Color::Cyan);
        string msg = "FILTER: " + visualFilter + " | KEYS: [1-4] CO. [R] RESET | CLICK PATH SEGMENT FOR DETAILS";
        status.setString(msg); status.setPosition(20, 562);
        window->draw(status);
    }

    // --- SIMULATION MODE ---
    void drawSimMode(OceanGraph& model, ShipAgent& ship, int startIdx, int endIdx, string filter) {
        window->draw(mapSprite);
        Vector<PortNode>& ports = model.getPorts();
        // Just draw active lines faint
        sf::Color netColor(0, 255, 0, 20);
        for (int i = 0; i < ports.size(); i++) {
            Node* temp = ports[i].routes.getHead();
            while (temp != nullptr) {
                if (filter == "ALL" || temp->data.getCompany() == filter) {
                    int destIdx = model.getPortIndex(temp->data.getDestination());
                    sf::Vertex line[] = { sf::Vertex(sf::Vector2f(ports[i].x, ports[i].y), netColor), sf::Vertex(sf::Vector2f(ports[destIdx].x, ports[destIdx].y), netColor) };
                    window->draw(line, 2, sf::Lines);
                }
                temp = temp->next;
            }
        }
        for (int i = 0; i < ports.size(); i++) {
            if (ports[i].x == 0) continue;
            sf::CircleShape dot(3); dot.setPosition(ports[i].x, ports[i].y); dot.setOrigin(3, 3); dot.setFillColor(sf::Color(100, 100, 100));
            window->draw(dot);
        }
        ship.draw(window, ports, font);
    }

    void drawOverlay(string reportText, bool isError, Button& closeBtn) {
        sf::RectangleShape dimmer(sf::Vector2f(1240, 600)); dimmer.setFillColor(sf::Color(0, 0, 0, 150)); window->draw(dimmer);
        sf::RectangleShape termBox(sf::Vector2f(600, 400)); termBox.setOrigin(300, 200); termBox.setPosition(620, 300);
        termBox.setFillColor(sf::Color(10, 15, 25, 240)); termBox.setOutlineColor(isError ? sf::Color::Red : sf::Color::Green); termBox.setOutlineThickness(2); window->draw(termBox);
        sf::Text content; content.setFont(font); content.setString(reportText); content.setCharacterSize(14); content.setFillColor(sf::Color::White);
        content.setPosition(340, 150); window->draw(content);
        closeBtn.draw(window);
    }
};

// ============================================================
// PART 6: MAIN CONTROLLER & REPORT GENERATOR
// ============================================================

string generateReport(OceanGraph& model, Vector<int>& path, string type, int totalCost, int totalTime, string filter) {
    if (path.size() == 0) return "";
    stringstream ss;
    ss << "\n >>> " << type << " ROUTE DETAILS <<<\n";
    ss << " -----------------------------------------------------\n";
    Vector<PortNode>& pList = model.getPorts();
    int currentArr = 0;
    int sumTickets = 0;
    int sumFees = 0;

    for (int i = 0; i < path.size() - 1; i++) {
        int u = path[i]; int v = path[i + 1];
        Node* temp = pList[u].routes.getHead(); Route best; int val = 1e9;
        while (temp) {
            if ((filter == "ALL" || temp->data.getCompany() == filter) && model.getPortIndex(temp->data.getDestination()) == v) {
                int metric = (type == "CHEAPEST") ? temp->data.getCost() : temp->data.getDuration();
                if (metric < val) { val = metric; best = temp->data; }
            }
            temp = temp->next;
        }
        int dep = best.getDepMinutes(); int dur = best.getDuration(); int tod = currentArr % 1440;
        int wait = (i == 0) ? 0 : ((dep >= tod) ? (dep - tod) : ((1440 - tod) + dep));

        // LOGIC: Layover Cost Calculation for Report
        int fee = (wait > 720) ? pList[u].parkingFee : 0;

        sumTickets += best.getCost();
        sumFees += fee;

        ss << " " << left << setw(12) << pList[u].name << " -> " << setw(12) << pList[v].name << " [" << best.getCompany() << "]\n";
        ss << "   Voyage: " << formatDuration(dur) << " | Ticket: $" << best.getCost();
        if (wait > 0) ss << " | Wait: " << formatDuration(wait);
        if (fee > 0) ss << " | DOCK FEE (>12h): $" << fee; // Highlight Fee
        ss << "\n\n";
        currentArr += wait + dur;
    }
    ss << " -----------------------------------------------------\n";
    ss << " TICKET COST: $" << sumTickets << "\n";
    ss << " PORT FEES:   $" << sumFees << "\n";
    ss << " TOTAL COST:  $" << totalCost << "\n";
    ss << " TOTAL TIME:  " << formatDuration(totalTime) << "\n";
    return ss.str();
}

enum ScreenState { NAVIGATION, SIMULATION };

int main() {
    sf::ContextSettings settings; settings.antialiasingLevel = 8;
    sf::RenderWindow window(sf::VideoMode(1240, 600), "OceanRoute Nav: TACTICAL MODE", sf::Style::Default, settings);
    window.setFramerateLimit(60);

    OceanGraph model;
    model.loadCharges("PortCharges.txt");
    model.loadRoutes("Routes.txt");
    model.assignCoordinates();

    MapRenderer view(&window);
    ShipAgent activeShip;
    sf::Clock simClock;

    // UI Setup
    sf::RectangleShape topBar(sf::Vector2f(1240, 60)); topBar.setFillColor(sf::Color(0, 10, 20, 230));
    topBar.setOutlineColor(sf::Color::Cyan); topBar.setOutlineThickness(1);

    sf::Font& font = view.getFont();
    InputBox sourceInput(20, 20, 140, 25, "SOURCE", font);
    InputBox destInput(170, 20, 140, 25, "DESTINATION", font);
    InputBox companyInput(320, 20, 140, 25, "COMPANY (Opt)", font);

    Button prefToggle(480, 20, 160, 25, "REPORT: [CHEAPEST]", font, sf::Color(50, 50, 50));
    prefToggle.toggle("REPORT: [CHEAPEST]", "REPORT: [FASTEST]");
    Button enterBtn(660, 20, 80, 25, "CALCULATE", font, sf::Color(0, 100, 0));
    Button backBtn(1100, 550, 100, 40, "STOP SIM", font, sf::Color(100, 0, 0));
    Button closeOverlayBtn(570, 450, 100, 30, "CLOSE", font, sf::Color(100, 0, 0));

    Button bottomToggle(620, 560, 180, 30, "MAP: [CHEAPEST]", font, sf::Color(30, 30, 30));
    bottomToggle.toggle("MAP: [CHEAPEST]", "MAP: [FASTEST]");

    ScreenState currentScreen = NAVIGATION;
    int startIdx = -1, endIdx = -1;
    Vector<int> costPath, timePath;
    string visualFilter = "ALL"; string inputFilter = "ALL";
    int cheapCost = 0, cheapTime = 0, fastCost = 0, fastTime = 0;
    bool reportPrioritizeCost = true; bool mapPrioritizeCost = true;
    string terminalLog = "";
    bool isOverlayOpen = false; bool overlayIsError = false;

    // Lambda to recalculate paths
    auto updatePaths = [&]() {
        if (startIdx != -1 && endIdx != -1) {
            string activeFilter = (visualFilter != "ALL") ? visualFilter : companyInput.getValue();
            if (activeFilter == "") activeFilter = "ALL";

            // Run Algorithms (This also populates searchHistory for animation)
            costPath = model.findPathDijkstra(startIdx, endIdx, activeFilter);
            timePath = model.findPathAStar(startIdx, endIdx, activeFilter); // Overwrites history, usually fine for demo or could store separately

            // Trigger Animation
            view.startAnimation();

            // Calculate Totals for Map View
            Vector<PortNode>& pList = model.getPorts();
            cheapCost = 0; cheapTime = 0; int cur = 0;
            for (int i = 0; i < costPath.size() - 1; i++) {
                int u = costPath[i], v = costPath[i + 1]; Node* t = pList[u].routes.getHead(); int minC = 1e9; Route b;
                while (t) { if ((activeFilter == "ALL" || t->data.getCompany() == activeFilter) && model.getPortIndex(t->data.getDestination()) == v && t->data.getCost() < minC) { minC = t->data.getCost(); b = t->data; } t = t->next; }
                int wait = (i == 0) ? 0 : ((b.getDepMinutes() >= (cur % 1440)) ? (b.getDepMinutes() - (cur % 1440)) : (1440 - (cur % 1440) + b.getDepMinutes()));
                int fee = (wait > 720) ? pList[u].parkingFee : 0; cheapCost += b.getCost() + fee; cheapTime += wait + b.getDuration(); cur += wait + b.getDuration();
            }
            fastCost = 0; fastTime = 0; cur = 0;
            for (int i = 0; i < timePath.size() - 1; i++) {
                int u = timePath[i], v = timePath[i + 1]; Node* t = pList[u].routes.getHead(); int minD = 1e9; Route b;
                while (t) { if ((activeFilter == "ALL" || t->data.getCompany() == activeFilter) && model.getPortIndex(t->data.getDestination()) == v && t->data.getDuration() < minD) { minD = t->data.getDuration(); b = t->data; } t = t->next; }
                int wait = (i == 0) ? 0 : ((b.getDepMinutes() >= (cur % 1440)) ? (b.getDepMinutes() - (cur % 1440)) : (1440 - (cur % 1440) + b.getDepMinutes()));
                int fee = (wait > 720) ? pList[u].parkingFee : 0; fastCost += b.getCost() + fee; fastTime += wait + b.getDuration(); cur += wait + b.getDuration();
            }
        }
        };

    while (window.isOpen()) {
        float dt = simClock.restart().asSeconds();
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();

            if (isOverlayOpen) {
                if (event.type == sf::Event::MouseButtonPressed) {
                    sf::Vector2i mPos = sf::Mouse::getPosition(window);
                    if (closeOverlayBtn.isClicked(mPos)) isOverlayOpen = false;
                }
                continue;
            }

            if (event.type == sf::Event::TextEntered) {
                sourceInput.handleEvent(event); destInput.handleEvent(event); companyInput.handleEvent(event);
            }

            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2i mPos = sf::Mouse::getPosition(window);
                if (currentScreen == NAVIGATION) {
                    sourceInput.updateSelection(mPos, true); destInput.updateSelection(mPos, true); companyInput.updateSelection(mPos, true);

                    if (prefToggle.isClicked(mPos)) { prefToggle.toggle("REPORT: [CHEAPEST]", "REPORT: [FASTEST]"); reportPrioritizeCost = prefToggle.state; }
                    if (bottomToggle.isClicked(mPos)) { bottomToggle.toggle("MAP: [CHEAPEST]", "MAP: [FASTEST]"); mapPrioritizeCost = bottomToggle.state; view.startAnimation(); }

                    if (enterBtn.isClicked(mPos)) {
                        if (startIdx != -1 && endIdx != -1) {
                            inputFilter = companyInput.getValue(); if (inputFilter == "") inputFilter = "ALL";
                            visualFilter = inputFilter;
                            updatePaths(); // Triggers logic and animation

                            if (costPath.size() == 0 && timePath.size() == 0) {
                                overlayIsError = true;
                                terminalLog = "\n\n  ERROR: NO CONNECTION AVAILABLE.\n  [!] No valid path found with this carrier.";
                                isOverlayOpen = true;
                            }
                            else {
                                string report = (reportPrioritizeCost) ?
                                    generateReport(model, costPath, "CHEAPEST", cheapCost, cheapTime, inputFilter) :
                                    generateReport(model, timePath, "FASTEST", fastCost, fastTime, inputFilter);
                                cout << report << endl;
                                activeShip.start(reportPrioritizeCost ? costPath : timePath, 0.5f, inputFilter);
                                currentScreen = SIMULATION;
                            }
                        }
                    }
                    // Port Clicking
                    if (mPos.y > 60 && mPos.y < 550) {
                        Vector<PortNode>& p = model.getPorts();
                        for (int i = 0; i < p.size(); i++) {
                            if (p[i].x == 0) continue;
                            if (sqrt(pow(mPos.x - p[i].x, 2) + pow(mPos.y - p[i].y, 2)) < 20) {
                                startIdx = i; sourceInput.setValue(p[i].name); updatePaths(); break;
                            }
                        }
                    }
                }
                else if (currentScreen == SIMULATION) {
                    if (backBtn.isClicked(mPos)) { currentScreen = NAVIGATION; view.stopAnimation(); }
                }
            }
            // Right Click for Destination
            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Right) {
                sf::Vector2i mPos = sf::Mouse::getPosition(window);
                if (mPos.y > 60 && mPos.y < 550) {
                    Vector<PortNode>& p = model.getPorts();
                    for (int i = 0; i < p.size(); i++) {
                        if (p[i].x == 0) continue;
                        if (sqrt(pow(mPos.x - p[i].x, 2) + pow(mPos.y - p[i].y, 2)) < 20) {
                            endIdx = i; destInput.setValue(p[i].name); updatePaths(); break;
                        }
                    }
                }
            }
            if (event.type == sf::Event::KeyPressed) {
                if (!companyInput.isSelected) {
                    bool reset = false;
                    if (event.key.code == sf::Keyboard::Num1) { visualFilter = "MaerskLine"; reset = true; }
                    if (event.key.code == sf::Keyboard::Num2) { visualFilter = "MSC"; reset = true; }
                    if (event.key.code == sf::Keyboard::Num3) { visualFilter = "CMA_CGM"; reset = true; }
                    if (event.key.code == sf::Keyboard::Num4) { visualFilter = "Evergreen"; reset = true; }
                    if (event.key.code == sf::Keyboard::Num0 || event.key.code == sf::Keyboard::R) { visualFilter = "ALL"; reset = true; }
                    if (reset) {
                        startIdx = -1; endIdx = -1; costPath.clear(); timePath.clear(); sourceInput.setValue(""); destInput.setValue(""); inputFilter = "ALL";
                    }
                }
            }
        }

        if (currentScreen == SIMULATION) activeShip.update(dt);

        window.clear(sf::Color(5, 5, 10));

        if (currentScreen == NAVIGATION) {
            sf::Vector2i mPos = sf::Mouse::getPosition(window);
            Vector<int> hist = model.getSearchHistory();
            view.drawNavMode(model, mPos, startIdx, endIdx, costPath, timePath, companyInput.getValue(), visualFilter, mapPrioritizeCost, hist);
            window.draw(topBar); sourceInput.draw(&window); destInput.draw(&window); companyInput.draw(&window); prefToggle.draw(&window); enterBtn.draw(&window); bottomToggle.draw(&window);
            if (isOverlayOpen) view.drawOverlay(terminalLog, overlayIsError, closeOverlayBtn);
        }
        else {
            view.drawSimMode(model, activeShip, startIdx, endIdx, inputFilter);
            backBtn.draw(&window);
        }

        window.display();
    }
    return 0;
}