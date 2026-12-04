#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

const double EPS = 1e-6;

bool isEqual(double a, double b) {
    return std::abs(a - b) <= EPS;
}

// 1. ИММУТАБЕЛЬНЫЕ ТИПЫ (Point2D, Vector2D, Rect)

class Vector2D {
private:
    double dx_;
    double dy_;

public:
    Vector2D(double dx, double dy) : dx_(dx), dy_(dy) {}

    double dx() const { return dx_; }св 
    double dy() const { return dy_; }

    Vector2D operator+(const Vector2D& other) const {
        return Vector2D(dx_ + other.dx_, dy_ + other.dy_);
    }

    Vector2D operator-(const Vector2D& other) const {
        return Vector2D(dx_ - other.dx_, dy_ - other.dy_);
    }

    Vector2D operator*(double scalar) const {
        return Vector2D(dx_ * scalar, dy_ * scalar);
    }

    Vector2D operator/(double scalar) const {
        if (isEqual(scalar, 0.0)) {
            throw std::invalid_argument("Division by zero");
        }
        return Vector2D(dx_ / scalar, dy_ / scalar);
    }

    bool operator==(const Vector2D& other) const {
        return isEqual(dx_, other.dx_) && isEqual(dy_, other.dy_);
    }

    bool operator!=(const Vector2D& other) const {
        return !(*this == other);
    }
};

class Point2D {
private:
    double x_;
    double y_;

public:
    Point2D(double x, double y) : x_(x), y_(y) {}

    double x() const { return x_; }
    double y() const { return y_; }

    Point2D operator+(const Vector2D& vec) const {
        return Point2D(x_ + vec.dx(), y_ + vec.dy());
    }

    Vector2D operator-(const Point2D& other) const {
        return Vector2D(x_ - other.x_, y_ - other.y_);
    }

    bool operator==(const Point2D& other) const {
        return isEqual(x_, other.x_) && isEqual(y_, other.y_);
    }

    bool operator!=(const Point2D& other) const {
        return !(*this == other);
    }
};

class Rect {
private:
    Point2D min_;
    Point2D max_;
    bool empty_;

public:
    Rect() : min_(0, 0), max_(0, 0), empty_(true) {}

    Rect(const Point2D& minPt, const Point2D& maxPt)
        : min_(minPt), max_(maxPt), empty_(false) {
        if (min_.x() > max_.x() || min_.y() > max_.y()) {
            throw std::invalid_argument("Invalid Rect coordinates");
        }
    }

    Point2D min() const { return min_; }
    Point2D max() const { return max_; }
    bool isEmpty() const { return empty_; }

    Rect operator&(const Rect& other) const {
        if (empty_ || other.empty_) {
            return Rect();
        }
        double x1 = std::max(min_.x(), other.min_.x());
        double y1 = std::max(min_.y(), other.min_.y());
        double x2 = std::min(max_.x(), other.max_.x());
        double y2 = std::min(max_.y(), other.max_.y());

        if (x1 > x2 || y1 > y2) {
            return Rect(); 
        }
        return Rect(Point2D(x1, y1), Point2D(x2, y2));
    }

    Rect unite(const Rect& other) const {
        if (empty_) return other;
        if (other.empty_) return *this;

        double x1 = std::min(min_.x(), other.min_.x());
        double y1 = std::min(min_.y(), other.min_.y());
        double x2 = std::max(max_.x(), other.max_.x());
        double y2 = std::max(max_.y(), other.max_.y());
        return Rect(Point2D(x1, y1), Point2D(x2, y2));
    }

    bool operator==(const Rect& other) const {
        if (empty_ && other.empty_) return true;
        if (empty_ != other.empty_) return false;
        return min_ == other.min_ && max_ == other.max_;
    }

    bool operator!=(const Rect& other) const {
        return !(*this == other);
    }
};

// 2. БАЗОВЫЙ АБСТРАКТНЫЙ КЛАСС ФИГУРЫ

class Shape {
public:
    virtual ~Shape() {}

    virtual Rect boundingBox() const = 0;
    virtual void move(const Vector2D& delta) = 0;
    virtual bool contains(const Point2D& p, double eps = 0.5) const = 0;
    virtual std::string toString() const = 0;

    virtual char drawCharAt(const Point2D& p, double eps = 0.45) const = 0;

    virtual bool hasObject(const Shape* target) const {
        return this == target;
    }
};

// 3. КОНКРЕТНЫЕ ФИГУРЫ: ОКРУЖНОСТЬ, ПРЯМОУГОЛЬНИК, ОТРЕЗОК

class Circle : public Shape {
private:
    Point2D center_;
    double radius_;

public:
    Circle(const Point2D& center, double radius)
        : center_(center), radius_(radius) {
        if (radius_ <= 0.0) {
            throw std::invalid_argument("Radius must be positive");
        }
    }

    Rect boundingBox() const override {
        return Rect(
            Point2D(center_.x() - radius_, center_.y() - radius_),
            Point2D(center_.x() + radius_, center_.y() + radius_)
        );
    }

    void move(const Vector2D& delta) override {
        center_ = center_ + delta;
    }

    bool contains(const Point2D& p, double eps = 0.5) const override {
        Vector2D d = p - center_;
        double distSq = d.dx() * d.dx() + d.dy() * d.dy();
        double maxR = radius_ + eps;
        return distSq <= maxR * maxR;
    }

    std::string toString() const override {
        return "Circle((" + std::to_string(center_.x()) + ", " +
               std::to_string(center_.y()) + "), r=" + std::to_string(radius_) + ")";
    }

    char drawCharAt(const Point2D& p, double eps = 0.45) const override {
        return contains(p, eps) ? 'O' : ' ';
    }
};

class Rectangle : public Shape {
private:
    Point2D min_;
    double width_;
    double height_;

public:
    Rectangle(const Point2D& bottomLeft, double width, double height)
        : min_(bottomLeft), width_(width), height_(height) {
        if (width_ <= 0.0 || height_ <= 0.0) {
            throw std::invalid_argument("Rectangle size must be positive");
        }
    }

    Rect boundingBox() const override {
        return Rect(min_, Point2D(min_.x() + width_, min_.y() + height_));
    }

    void move(const Vector2D& delta) override {
        min_ = min_ + delta;
    }

    bool contains(const Point2D& p, double eps = 0.5) const override {
        return p.x() >= min_.x() - eps && p.x() <= min_.x() + width_ + eps &&
               p.y() >= min_.y() - eps && p.y() <= min_.y() + height_ + eps;
    }

    std::string toString() const override {
        return "Rectangle((" + std::to_string(min_.x()) + ", " +
               std::to_string(min_.y()) + "), w=" + std::to_string(width_) +
               ", h=" + std::to_string(height_) + ")";
    }

    char drawCharAt(const Point2D& p, double eps = 0.45) const override {
        return contains(p, eps) ? 'R' : ' ';
    }
};

class Segment : public Shape {
private:
    Point2D a_;
    Point2D b_;

public:
    Segment(const Point2D& a, const Point2D& b) : a_(a), b_(b) {}

    Rect boundingBox() const override {
        return Rect(
            Point2D(std::min(a_.x(), b_.x()), std::min(a_.y(), b_.y())),
            Point2D(std::max(a_.x(), b_.x()), std::max(a_.y(), b_.y()))
        );
    }

    void move(const Vector2D& delta) override {
        a_ = a_ + delta;
        b_ = b_ + delta;
    }

    bool contains(const Point2D& p, double eps = 0.5) const override {
        Vector2D ab = b_ - a_;
        Vector2D ap = p - a_;
        double lenSq = ab.dx() * ab.dx() + ab.dy() * ab.dy();

        if (isEqual(lenSq, 0.0)) {
            return std::hypot(ap.dx(), ap.dy()) <= eps;
        }

        double t = (ap.dx() * ab.dx() + ap.dy() * ab.dy()) / lenSq;
        if (t < 0.0) t = 0.0;
        if (t > 1.0) t = 1.0;

        Point2D closest = a_ + (ab * t);
        Vector2D diff = p - closest;
        return std::hypot(diff.dx(), diff.dy()) <= eps;
    }

    std::string toString() const override {
        return "Segment((" + std::to_string(a_.x()) + ", " + std::to_string(a_.y()) +
               ") -> (" + std::to_string(b_.x()) + ", " + std::to_string(b_.y()) + "))";
    }

    char drawCharAt(const Point2D& p, double eps = 0.45) const override {
        return contains(p, eps) ? '*' : ' ';
    }
};

// 4. ГРУППА ФИГУР (Составной объект)

class Group : public Shape {
private:
    std::vector<std::unique_ptr<Shape>> children_;

public:
    void add(std::unique_ptr<Shape> shape) {
        if (!shape) {
            throw std::invalid_argument("Null shape");
        }
        if (shape->hasObject(this)) {
            throw std::logic_error("Cycle in group is forbidden");
        }
        children_.push_back(std::move(shape));
    }

    bool hasObject(const Shape* target) const override {
        if (this == target) return true;
        for (size_t i = 0; i < children_.size(); ++i) {
            if (children_[i]->hasObject(target)) {
                return true;
            }
        }
        return false;
    }

    Rect boundingBox() const override {
        Rect box; 
        for (size_t i = 0; i < children_.size(); ++i) {
            box = box.unite(children_[i]->boundingBox());
        }
        return box;
    }

    void move(const Vector2D& delta) override {
        for (size_t i = 0; i < children_.size(); ++i) {
            children_[i]->move(delta);
        }
    }

    bool contains(const Point2D& p, double eps = 0.5) const override {
        for (size_t i = 0; i < children_.size(); ++i) {
            if (children_[i]->contains(p, eps)) {
                return true;
            }
        }
        return false;
    }

    std::string toString() const override {
        std::string res = "Group[";
        for (size_t i = 0; i < children_.size(); ++i) {
            if (i > 0) res += ", ";
            res += children_[i]->toString();
        }
        return res + "]";
    }

    char drawCharAt(const Point2D& p, double eps = 0.45) const override {
        for (int i = static_cast<int>(children_.size()) - 1; i >= 0; --i) {
            char ch = children_[i]->drawCharAt(p, eps);
            if (ch != ' ') {
                return ch;
            }
        }
        return ' ';
    }
};

// 5. РЕДАКТОР

class Editor {
private:
    std::vector<std::unique_ptr<Shape>> shapes_;

public:
    Shape* addShape(std::unique_ptr<Shape> shape) {
        if (!shape) {
            throw std::invalid_argument("Null shape");
        }
        Shape* raw = shape.get();
        shapes_.push_back(std::move(shape));
        return raw;
    }

    bool removeShape(const Shape* target) {
        for (size_t i = 0; i < shapes_.size(); ++i) {
            if (shapes_[i].get() == target) {
                shapes_.erase(shapes_.begin() + i);
                return true;
            }
        }
        return false;
    }

    void moveShape(Shape* target, const Vector2D& delta) {
        if (target) {
            target->move(delta);
        }
    }

    Shape* findTopAt(const Point2D& p, double eps = 0.5) const {
        for (int i = static_cast<int>(shapes_.size()) - 1; i >= 0; --i) {
            if (shapes_[i]->contains(p, eps)) {
                return shapes_[i].get();
            }
        }
        return nullptr;
    }

    std::vector<Shape*> findInArea(const Rect& area) const {
        std::vector<Shape*> result;
        for (size_t i = 0; i < shapes_.size(); ++i) {
            Rect inter = shapes_[i]->boundingBox() & area;
            if (!inter.isEmpty()) {
                result.push_back(shapes_[i].get());
            }
        }
        return result;
    }

    void moveInArea(const Rect& area, const Vector2D& delta) {
        std::vector<Shape*> list = findInArea(area);
        for (size_t i = 0; i < list.size(); ++i) {
            list[i]->move(delta);
        }
    }


    void renderConsole(int width, int height) const {
        for (int y = height - 1; y >= 0; --y) {
            for (int x = 0; x < width; ++x) {
                Point2D pt(x, y);
                Shape* top = findTopAt(pt, 0.45);
                if (top) {
                    std::cout << top->drawCharAt(pt, 0.45);
                } else {
                    std::cout << ' ';
                }
            }
            std::cout << '\n';
        }
    }
};

// 6. АВТОТЕСТЫ И ДЕМОНСТРАЦИЯ

void runTests() {
    // 1. Векторы и точки
    Point2D p1(1, 2);
    Point2D p2(4, 6);
    Vector2D v = p2 - p1;
    assert(v == Vector2D(3, 4));
    assert((p1 + v) == p2);
    assert((v * 2) == Vector2D(6, 8));
    assert((v / 2) == Vector2D(1.5, 2));

    // 2. Пересечение Rect
    Rect r1(Point2D(0, 0), Point2D(4, 4));
    Rect r2(Point2D(2, 2), Point2D(6, 6));
    Rect r3(Point2D(10, 10), Point2D(12, 12));
    assert((r1 & r2) == Rect(Point2D(2, 2), Point2D(4, 4)));
    assert((r1 & r3).isEmpty());

    // 3. Фигуры и погрешность отрезка
    Circle c(Point2D(5, 5), 3);
    assert(c.contains(Point2D(5, 8), 0.0));
    assert(!c.contains(Point2D(5, 8.1), 0.0));

    Segment seg(Point2D(0, 0), Point2D(10, 0));
    assert(seg.contains(Point2D(5, 0.2), 0.25));
    assert(!seg.contains(Point2D(5, 0.4), 0.25));

    // 4. Редактор, Z-порядок и область
    Editor ed;
    Shape* sCircle = ed.addShape(std::make_unique<Circle>(Point2D(5, 5), 3));
    Shape* sRect = ed.addShape(std::make_unique<Rectangle>(Point2D(4, 4), 4, 4));

    assert(ed.findTopAt(Point2D(5, 5), 0.0) == sRect);   
    assert(ed.findTopAt(Point2D(2.5, 5), 0.0) == sCircle);

    assert(ed.findInArea(Rect(Point2D(3, 3), Point2D(6, 6))).size() == 2);
    ed.moveInArea(Rect(Point2D(3, 3), Point2D(6, 6)), Vector2D(10, 0));
    assert(ed.findTopAt(Point2D(15, 5), 0.0) == sRect);

    // 5. Группа и проверка на цикл
    auto g1 = std::make_unique<Group>();
    auto g2 = std::make_unique<Group>();
    g2->add(std::make_unique<Circle>(Point2D(1, 1), 1));
    assert(g2->boundingBox() == Rect(Point2D(0, 0), Point2D(2, 2)));

    Group* g1Raw = g1.get();
    Group* g2Raw = g2.get();
    g1->add(std::move(g2));
    assert(g1Raw->hasObject(g2Raw)); 

    std::cout << "[OK] All tests passed!\n\n";
}

int main() {
    runTests();

    Editor scene;
    scene.addShape(std::make_unique<Circle>(Point2D(12, 8), 6));
    scene.addShape(std::make_unique<Rectangle>(Point2D(2, 2), 11, 6));
    scene.addShape(std::make_unique<Segment>(Point2D(0, 14), Point2D(22, 14)));

    scene.renderConsole(25, 16);
    return 0;
}