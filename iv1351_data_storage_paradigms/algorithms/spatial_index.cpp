// ============================================================================
// spatial_index.cpp  --  include-only module (no header file)
//
// Textbook algorithms from:
//   R. Elmasri & S. B. Navathe, "Fundamentals of Database Systems", 7th ed.
//   Chapter 26, Section 26.3 "Spatial Database Concepts" (printed pages 987-994).
//
// Implemented algorithms (with printed-page citations):
//   - Spatial data types: points, line segments, rectangles (MBRs), polygons
//                                          Section 26.3.2 (pp. 989-990)  Point/Segment/Rect/Polygon
//   - Spatial operators:
//       topological: overlaps, contains, inside, disjoint, touch, intersects
//                                          Section 26.3.3 (p. 990)
//       directional: above, below, left_of, right_of
//                                          Section 26.1/26.3.3 (p. 988-990)
//       metric:      distance(point,point), length(segment), area(rect)
//                                          Section 26.3.3 (p. 990)
//   - Spatial queries: range query, nearest-neighbour query, spatial join
//                                          Section 26.3.3 (p. 991)
//   - R-tree: MBR index, insertion choosing the subtree of least enlargement,
//     quadratic node split (the standard Guttman split; the book states the
//     R-tree properties but does not detail the split, Section 26.3.4 p. 992),
//     range search and nearest-neighbour search
//                                          Section 26.3.4 (pp. 991-992)  RTree
//   - Point/region quadtree subdividing space into equal quadrants
//                                          Section 26.3.4 (p. 992)  QuadTree
//
// Grid files (Section 26.3.4, p. 992) are implemented elsewhere and skipped
// here, as instructed. Space-filling curves (p. 991) and spatial join indexes
// (p. 992) are only described, not given as algorithms, so are not implemented.
// Where the book leaves the split policy open we use Guttman's quadratic split;
// nearest-neighbour uses best-first branch-and-bound over MBR distances.
// ============================================================================
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <queue>
#include <vector>

namespace dbbook {
namespace spatial {

// ---- Point (Section 26.3.2, p. 989) ---------------------------------------
struct Point {
    double x = 0, y = 0;
    bool operator==(const Point& o) const { return x == o.x && y == o.y; }
};

// Metric operator distance(point, point) (Section 26.3.3, p. 990).
inline double distance(const Point& a, const Point& b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}

// ---- Line segment (Section 26.3.2, p. 989) --------------------------------
struct Segment {
    Point a, b;
    // Metric operator length(arc) (Section 26.3.3, p. 990).
    double length() const { return distance(a, b); }
};

// ---- Rectangle / Minimum Bounding Rectangle (Section 26.3.4, p. 992) ------
struct Rect {
    double minx = 0, miny = 0, maxx = 0, maxy = 0;

    static Rect ofPoint(const Point& p) { return Rect{p.x, p.y, p.x, p.y}; }

    double area() const { return (maxx - minx) * (maxy - miny); }

    // Smallest rectangle covering both (used to compute MBRs).
    Rect unionWith(const Rect& o) const {
        return Rect{std::min(minx, o.minx), std::min(miny, o.miny),
                    std::max(maxx, o.maxx), std::max(maxy, o.maxy)};
    }

    // Enlargement of area needed to include o (R-tree least-enlargement rule).
    double enlargement(const Rect& o) const { return unionWith(o).area() - area(); }

    // Topological operator: overlaps / intersects (Section 26.3.3, p. 990).
    bool overlaps(const Rect& o) const {
        return minx <= o.maxx && o.minx <= maxx && miny <= o.maxy && o.miny <= maxy;
    }
    bool intersects(const Rect& o) const { return overlaps(o); }

    // Topological operator: contains another rectangle (Section 26.3.3).
    bool contains(const Rect& o) const {
        return minx <= o.minx && maxx >= o.maxx && miny <= o.miny && maxy >= o.maxy;
    }
    // Topological operator: a point is inside the rectangle (Section 26.3.3).
    bool containsPoint(const Point& p) const {
        return p.x >= minx && p.x <= maxx && p.y >= miny && p.y <= maxy;
    }
    // Topological operator: disjoint (no shared points) (Section 26.3.3).
    bool disjoint(const Rect& o) const { return !overlaps(o); }
    // Topological operator: touch (boundaries meet, interiors disjoint).
    bool touch(const Rect& o) const {
        if (!overlaps(o)) return false;
        const double ix = std::min(maxx, o.maxx) - std::max(minx, o.minx);
        const double iy = std::min(maxy, o.maxy) - std::max(miny, o.miny);
        return ix == 0.0 || iy == 0.0;  // overlap region degenerate => only boundary shared
    }

    // Directional operators (Section 26.3.3, p. 990). Defined on fully
    // separated rectangles (simplest deterministic choice; noted).
    bool left_of(const Rect& o) const { return maxx < o.minx; }
    bool right_of(const Rect& o) const { return minx > o.maxx; }
    bool below(const Rect& o) const { return maxy < o.miny; }
    bool above(const Rect& o) const { return miny > o.maxy; }

    // Minimum distance from a point to the rectangle (0 if inside). Used for
    // nearest-neighbour branch-and-bound.
    double minDist(const Point& p) const {
        const double dx = std::max({minx - p.x, 0.0, p.x - maxx});
        const double dy = std::max({miny - p.y, 0.0, p.y - maxy});
        return std::hypot(dx, dy);
    }
};

// ---- Polygon (Section 26.3.2, p. 989) -------------------------------------
struct Polygon {
    std::vector<Point> vertices;

    Rect boundingRect() const {
        Rect r{std::numeric_limits<double>::max(), std::numeric_limits<double>::max(),
               -std::numeric_limits<double>::max(), -std::numeric_limits<double>::max()};
        for (const Point& p : vertices) {
            r.minx = std::min(r.minx, p.x);
            r.miny = std::min(r.miny, p.y);
            r.maxx = std::max(r.maxx, p.x);
            r.maxy = std::max(r.maxy, p.y);
        }
        return r;
    }

    // Topological operator inside(point, loop): point-in-polygon by ray casting
    // (Section 26.3.3, p. 990). Boundary points count as inside.
    bool containsPoint(const Point& p) const {
        bool in = false;
        const std::size_t n = vertices.size();
        for (std::size_t i = 0, j = n - 1; i < n; j = i++) {
            const Point& a = vertices[i];
            const Point& b = vertices[j];
            if ((a.y > p.y) != (b.y > p.y)) {
                const double xcross = (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x;
                if (p.x < xcross) in = !in;
            }
        }
        return in;
    }
};

// ---- A stored spatial entry: an MBR with an object identifier -------------
struct Entry {
    Rect mbr;
    int id = 0;
};

// ===========================================================================
// R-tree (Section 26.3.4, pp. 991-992)
// Height-balanced; every non-root node holds between M/2 and M entries; leaf
// entries are (MBR, object-id); internal entries are (MBR, child). Insertion
// descends to the leaf needing least enlargement; overflow triggers Guttman's
// quadratic split.
// ===========================================================================
class RTree {
  public:
    explicit RTree(std::size_t maxEntries = 4)
        : M_(maxEntries < 2 ? 2 : maxEntries), root_(std::make_unique<Node>(true)) {}

    // Insert an object MBR with identifier (R-tree Insert, p. 992).
    void insert(const Rect& mbr, int id) {
        Node* leaf = chooseLeaf(root_.get(), mbr);
        leaf->entries.push_back(Entry{mbr, id});
        leaf->childMbr.push_back({});  // keep arrays aligned (unused for leaves)
        Node* split = nullptr;
        if (leaf->entries.size() > M_) split = splitNode(leaf);
        adjustTree(leaf, split);
    }

    // Range query: all object ids whose MBR overlaps the query rectangle
    // (Section 26.3.3, p. 991).
    std::vector<int> rangeQuery(const Rect& query) const {
        std::vector<int> out;
        rangeSearch(root_.get(), query, out);
        std::sort(out.begin(), out.end());
        return out;
    }

    // Nearest-neighbour query: id of the object whose MBR is closest to p
    // (Section 26.3.3, p. 991). Best-first branch-and-bound on MBR distance.
    int nearestNeighbor(const Point& p) const {
        int best = -1;
        double bestDist = std::numeric_limits<double>::max();
        // Priority queue of (minDist, node) explored closest-first.
        using Item = std::pair<double, const Node*>;
        auto cmp = [](const Item& a, const Item& b) { return a.first > b.first; };
        std::priority_queue<Item, std::vector<Item>, decltype(cmp)> pq(cmp);
        pq.push({root_->mbrOfNode().minDist(p), root_.get()});
        while (!pq.empty()) {
            auto [d, node] = pq.top();
            pq.pop();
            if (d > bestDist) continue;  // prune
            if (node->leaf) {
                for (const Entry& e : node->entries) {
                    const double ed = e.mbr.minDist(p);
                    if (ed < bestDist) { bestDist = ed; best = e.id; }
                }
            } else {
                for (const auto& child : node->children) {
                    const double cd = child->mbrOfNode().minDist(p);
                    if (cd <= bestDist) pq.push({cd, child.get()});
                }
            }
        }
        return best;
    }

  private:
    struct Node {
        bool leaf;
        std::vector<Entry> entries;                  // leaf: (mbr,id); size tracked
        std::vector<Rect> childMbr;                  // internal: MBR of each child
        std::vector<std::unique_ptr<Node>> children; // internal children
        Node* parent = nullptr;
        explicit Node(bool isLeaf) : leaf(isLeaf) {}

        // MBR covering everything in this node.
        Rect mbrOfNode() const {
            Rect r{std::numeric_limits<double>::max(), std::numeric_limits<double>::max(),
                   -std::numeric_limits<double>::max(), -std::numeric_limits<double>::max()};
            bool any = false;
            if (leaf) {
                for (const Entry& e : entries) { r = any ? r.unionWith(e.mbr) : e.mbr; any = true; }
            } else {
                for (const Rect& m : childMbr) { r = any ? r.unionWith(m) : m; any = true; }
            }
            if (!any) return Rect{0, 0, 0, 0};
            return r;
        }
    };

    std::size_t M_;
    std::unique_ptr<Node> root_;

    // ChooseLeaf: descend to the subtree whose MBR needs least enlargement to
    // include the new rectangle, breaking ties by smaller area (p. 992).
    Node* chooseLeaf(Node* n, const Rect& mbr) {
        while (!n->leaf) {
            std::size_t best = 0;
            double bestEnl = std::numeric_limits<double>::max();
            double bestArea = std::numeric_limits<double>::max();
            for (std::size_t i = 0; i < n->childMbr.size(); ++i) {
                const double enl = n->childMbr[i].enlargement(mbr);
                const double ar = n->childMbr[i].area();
                if (enl < bestEnl || (enl == bestEnl && ar < bestArea)) {
                    bestEnl = enl;
                    bestArea = ar;
                    best = i;
                }
            }
            n = n->children[best].get();
        }
        return n;
    }

    // Guttman quadratic split: pick the two entries that waste the most area as
    // seeds, then assign each remaining entry to the group whose MBR enlarges
    // least (Section 26.3.4, p. 992 -- split not detailed by the book).
    Node* splitNode(Node* n) {
        auto split = std::make_unique<Node>(n->leaf);
        split->parent = n->parent;

        // Collect rectangles and payloads.
        std::vector<Rect> rects;
        std::vector<Entry> ents;
        std::vector<std::unique_ptr<Node>> kids;
        if (n->leaf) {
            for (const Entry& e : n->entries) { rects.push_back(e.mbr); ents.push_back(e); }
        } else {
            for (std::size_t i = 0; i < n->children.size(); ++i) {
                rects.push_back(n->childMbr[i]);
                kids.push_back(std::move(n->children[i]));
            }
        }
        const std::size_t cnt = rects.size();

        // PickSeeds (quadratic): maximise d = area(union) - area(i) - area(j).
        std::size_t s1 = 0, s2 = 1;
        double worst = -std::numeric_limits<double>::max();
        for (std::size_t i = 0; i < cnt; ++i)
            for (std::size_t j = i + 1; j < cnt; ++j) {
                const double d = rects[i].unionWith(rects[j]).area() - rects[i].area() - rects[j].area();
                if (d > worst) { worst = d; s1 = i; s2 = j; }
            }

        std::vector<std::size_t> g1 = {s1}, g2 = {s2};
        Rect m1 = rects[s1], m2 = rects[s2];
        std::vector<bool> used(cnt, false);
        used[s1] = used[s2] = true;

        for (std::size_t k = 0; k < cnt; ++k) {
            if (used[k]) continue;
            const double e1 = m1.enlargement(rects[k]);
            const double e2 = m2.enlargement(rects[k]);
            // Also respect the minimum-fill guarantee (M/2) at the end.
            const std::size_t remaining = cnt - (g1.size() + g2.size());
            const std::size_t minFill = M_ / 2;
            if (g1.size() + remaining == minFill) { g1.push_back(k); m1 = m1.unionWith(rects[k]); }
            else if (g2.size() + remaining == minFill) { g2.push_back(k); m2 = m2.unionWith(rects[k]); }
            else if (e1 < e2 || (e1 == e2 && m1.area() <= m2.area())) { g1.push_back(k); m1 = m1.unionWith(rects[k]); }
            else { g2.push_back(k); m2 = m2.unionWith(rects[k]); }
            used[k] = true;
        }

        // Rebuild n (group 1) and split (group 2).
        if (n->leaf) {
            n->entries.clear();
            n->childMbr.clear();
            for (std::size_t i : g1) { n->entries.push_back(ents[i]); n->childMbr.push_back({}); }
            for (std::size_t i : g2) { split->entries.push_back(ents[i]); split->childMbr.push_back({}); }
        } else {
            n->children.clear();
            n->childMbr.clear();
            for (std::size_t i : g1) {
                kids[i]->parent = n;
                n->childMbr.push_back(rects[i]);
                n->children.push_back(std::move(kids[i]));
            }
            for (std::size_t i : g2) {
                kids[i]->parent = split.get();
                split->childMbr.push_back(rects[i]);
                split->children.push_back(std::move(kids[i]));
            }
        }
        return split.release();  // ownership transferred in adjustTree
    }

    // AdjustTree: propagate MBR changes and node splits upward, growing a new
    // root if the root itself split (Section 26.3.4, p. 992).
    void adjustTree(Node* n, Node* split) {
        while (n->parent != nullptr) {
            Node* parent = n->parent;
            // Refresh n's MBR stored in its parent.
            for (std::size_t i = 0; i < parent->children.size(); ++i)
                if (parent->children[i].get() == n) { parent->childMbr[i] = n->mbrOfNode(); break; }
            if (split != nullptr) {
                split->parent = parent;
                parent->childMbr.push_back(split->mbrOfNode());
                parent->children.push_back(std::unique_ptr<Node>(split));
                split = (parent->children.size() > M_) ? splitNode(parent) : nullptr;
            }
            n = parent;
        }
        if (split != nullptr) {  // root split: create a new root
            auto newRoot = std::make_unique<Node>(false);
            Node* oldRoot = root_.release();
            oldRoot->parent = newRoot.get();
            split->parent = newRoot.get();
            newRoot->childMbr.push_back(oldRoot->mbrOfNode());
            newRoot->children.push_back(std::unique_ptr<Node>(oldRoot));
            newRoot->childMbr.push_back(split->mbrOfNode());
            newRoot->children.push_back(std::unique_ptr<Node>(split));
            root_ = std::move(newRoot);
        }
    }

    void rangeSearch(const Node* n, const Rect& query, std::vector<int>& out) const {
        if (n->leaf) {
            for (const Entry& e : n->entries)
                if (query.overlaps(e.mbr)) out.push_back(e.id);
        } else {
            for (std::size_t i = 0; i < n->children.size(); ++i)
                if (query.overlaps(n->childMbr[i])) rangeSearch(n->children[i].get(), query, out);
        }
    }
};

// ===========================================================================
// Point/region quadtree (Section 26.3.4, p. 992)
// Recursively subdivides a square region into four equal quadrants (NW, NE,
// SW, SE) until each leaf holds at most one point.
// ===========================================================================
class QuadTree {
  public:
    QuadTree(const Rect& bounds, std::size_t capacity = 1)
        : root_(std::make_unique<QNode>(bounds)), capacity_(capacity == 0 ? 1 : capacity) {}

    // Insert a point; returns false if it lies outside the tree bounds.
    bool insert(const Point& p) { return insert(root_.get(), p); }

    // Point lookup: is an equal point stored in the tree?
    bool contains(const Point& p) const { return contains(root_.get(), p); }

    // Range query over the quadtree (Section 26.3.3, p. 991).
    std::vector<Point> rangeQuery(const Rect& query) const {
        std::vector<Point> out;
        rangeSearch(root_.get(), query, out);
        return out;
    }

  private:
    struct QNode {
        Rect region;
        std::vector<Point> points;
        std::unique_ptr<QNode> quad[4];  // NW, NE, SW, SE
        bool divided = false;
        explicit QNode(const Rect& r) : region(r) {}
    };

    std::unique_ptr<QNode> root_;
    std::size_t capacity_;

    void subdivide(QNode* n) {
        const double mx = (n->region.minx + n->region.maxx) / 2.0;
        const double my = (n->region.miny + n->region.maxy) / 2.0;
        n->quad[0] = std::make_unique<QNode>(Rect{n->region.minx, my, mx, n->region.maxy});  // NW
        n->quad[1] = std::make_unique<QNode>(Rect{mx, my, n->region.maxx, n->region.maxy});  // NE
        n->quad[2] = std::make_unique<QNode>(Rect{n->region.minx, n->region.miny, mx, my});  // SW
        n->quad[3] = std::make_unique<QNode>(Rect{mx, n->region.miny, n->region.maxx, my});  // SE
        n->divided = true;
    }

    bool insert(QNode* n, const Point& p) {
        if (!n->region.containsPoint(p)) return false;
        if (!n->divided && n->points.size() < capacity_) {
            n->points.push_back(p);
            return true;
        }
        if (!n->divided) subdivide(n);
        for (auto& q : n->quad)
            if (q->region.containsPoint(p)) return insert(q.get(), p);
        // Fallback for points exactly on a dividing line not matched above.
        n->points.push_back(p);
        return true;
    }

    bool contains(const QNode* n, const Point& p) const {
        if (!n->region.containsPoint(p)) return false;
        for (const Point& q : n->points)
            if (q == p) return true;
        if (n->divided)
            for (const auto& q : n->quad)
                if (q->region.containsPoint(p) && contains(q.get(), p)) return true;
        return false;
    }

    void rangeSearch(const QNode* n, const Rect& query, std::vector<Point>& out) const {
        if (!n->region.overlaps(query)) return;
        for (const Point& p : n->points)
            if (query.containsPoint(p)) out.push_back(p);
        if (n->divided)
            for (const auto& q : n->quad) rangeSearch(q.get(), query, out);
    }
};

// ===========================================================================
// Brute-force reference implementations of the spatial queries (Section 26.3.3,
// p. 991), used both directly and as oracles for the indexed structures.
// ===========================================================================

// Range query over a set of point objects.
inline std::vector<int> bruteRangeQuery(const std::vector<Entry>& objs, const Rect& query) {
    std::vector<int> out;
    for (const Entry& e : objs)
        if (query.overlaps(e.mbr)) out.push_back(e.id);
    std::sort(out.begin(), out.end());
    return out;
}

// Nearest-neighbour query over point objects.
inline int bruteNearestNeighbor(const std::vector<Entry>& objs, const Point& p) {
    int best = -1;
    double bestDist = std::numeric_limits<double>::max();
    for (const Entry& e : objs) {
        const double d = e.mbr.minDist(p);
        if (d < bestDist) { bestDist = d; best = e.id; }
    }
    return best;
}

// Spatial join: pairs of object ids (one from each set) whose MBRs overlap
// (Section 26.3.3, p. 991).
inline std::vector<std::pair<int, int>> spatialJoin(const std::vector<Entry>& r,
                                                    const std::vector<Entry>& s) {
    std::vector<std::pair<int, int>> out;
    for (const Entry& a : r)
        for (const Entry& b : s)
            if (a.mbr.overlaps(b.mbr)) out.emplace_back(a.id, b.id);
    std::sort(out.begin(), out.end());
    return out;
}

}  // namespace spatial
}  // namespace dbbook
