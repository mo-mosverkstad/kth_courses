// Tests for spatial_index.cpp. Operators are checked on small cases from
// Section 26.3.3 (Elmasri & Navathe, 7th ed., p. 990); the R-tree range and
// nearest-neighbour results are checked against brute force on random points
// and rectangles with a fixed seed (Section 26.3.4, pp. 991-992).
#include "../spatial_index.cpp"

#include "testing.cpp"

#include <random>

using namespace dbbook::spatial;

int main() {
    // ---- metric operators (Section 26.3.3, p. 990) -----------------------
    const double d34 = distance(Point{0, 0}, Point{3, 4});
    CHECK_NEAR(d34, 5.0, 1e-9);
    Segment seg{{0, 0}, {0, 7}};
    CHECK_NEAR(seg.length(), 7.0, 1e-9);
    Rect ar{0, 0, 2, 3};
    CHECK_NEAR(ar.area(), 6.0, 1e-9);

    // ---- topological operators (Section 26.3.3, p. 990) ------------------
    Rect a{0, 0, 4, 4};
    Rect b{2, 2, 6, 6};
    Rect inside{1, 1, 2, 2};
    Rect apart{10, 10, 12, 12};
    Rect touching{4, 0, 8, 4};
    CHECK(a.overlaps(b));
    CHECK(a.intersects(b));
    CHECK(a.contains(inside));
    CHECK(!a.contains(b));
    CHECK(a.disjoint(apart));
    CHECK(a.touch(touching));       // share the edge x = 4 only
    CHECK(!a.touch(b));             // genuine area overlap, not a touch
    CHECK(a.containsPoint(Point{2, 2}));
    CHECK(!a.containsPoint(Point{5, 5}));

    // ---- directional operators (Section 26.3.3, p. 990) ------------------
    CHECK(a.left_of(apart));
    CHECK(apart.right_of(a));
    CHECK(a.below(apart));
    CHECK(apart.above(a));

    // ---- polygon inside(point, loop) by ray casting (p. 990) -------------
    Polygon tri{{{0, 0}, {4, 0}, {0, 4}}};
    CHECK(tri.containsPoint(Point{1, 1}));
    CHECK(!tri.containsPoint(Point{3, 3}));
    CHECK_NEAR(tri.boundingRect().area(), 16.0, 1e-9);

    // ---- R-tree vs brute force on random points (Section 26.3.4) ---------
    std::mt19937 rng(12345);  // deterministic fixed seed
    std::uniform_real_distribution<double> coord(0.0, 1000.0);

    std::vector<Entry> objs;
    RTree rtree(4);
    const int N = 400;
    for (int i = 0; i < N; ++i) {
        Point p{coord(rng), coord(rng)};
        Rect mbr = Rect::ofPoint(p);
        objs.push_back(Entry{mbr, i});
        rtree.insert(mbr, i);
    }

    // Range queries: results must equal brute force for every random window.
    int rangeChecks = 0;
    for (int q = 0; q < 30; ++q) {
        double x1 = coord(rng), x2 = coord(rng), y1 = coord(rng), y2 = coord(rng);
        Rect query{std::min(x1, x2), std::min(y1, y2), std::max(x1, x2), std::max(y1, y2)};
        std::vector<int> got = rtree.rangeQuery(query);
        std::vector<int> want = bruteRangeQuery(objs, query);
        if (got == want) ++rangeChecks;
    }
    CHECK_EQ(rangeChecks, 30);

    // Nearest-neighbour queries: same object (by distance) as brute force.
    int nnChecks = 0;
    for (int q = 0; q < 30; ++q) {
        Point p{coord(rng), coord(rng)};
        int got = rtree.nearestNeighbor(p);
        int want = bruteNearestNeighbor(objs, p);
        // Compare by distance to be robust to ties.
        if (got >= 0 && want >= 0 &&
            std::abs(objs[got].mbr.minDist(p) - objs[want].mbr.minDist(p)) < 1e-9)
            ++nnChecks;
    }
    CHECK_EQ(nnChecks, 30);

    // ---- spatial join equals brute force (Section 26.3.3, p. 991) --------
    std::vector<Entry> setR, setS;
    for (int i = 0; i < 20; ++i) {
        double x = coord(rng), y = coord(rng);
        setR.push_back(Entry{Rect{x, y, x + 50, y + 50}, i});
    }
    for (int i = 0; i < 20; ++i) {
        double x = coord(rng), y = coord(rng);
        setS.push_back(Entry{Rect{x, y, x + 50, y + 50}, 100 + i});
    }
    auto joined = spatialJoin(setR, setS);
    // Re-derive by brute force independently and compare.
    std::vector<std::pair<int, int>> ref;
    for (const Entry& ea : setR)
        for (const Entry& eb : setS)
            if (ea.mbr.overlaps(eb.mbr)) ref.emplace_back(ea.id, eb.id);
    std::sort(ref.begin(), ref.end());
    CHECK(joined == ref);

    // ---- quadtree point lookup (Section 26.3.4, p. 992) ------------------
    QuadTree qt(Rect{0, 0, 1000, 1000});
    std::vector<Point> inserted;
    std::mt19937 rng2(999);
    for (int i = 0; i < 200; ++i) {
        Point p{coord(rng2), coord(rng2)};
        qt.insert(p);
        inserted.push_back(p);
    }
    int found = 0;
    for (const Point& p : inserted)
        if (qt.contains(p)) ++found;
    CHECK_EQ(found, 200);                              // every inserted point found
    CHECK(!qt.contains(Point{-5, -5}));                 // outside bounds
    CHECK(!qt.contains(Point{1234, 1}));                // outside bounds

    // Quadtree range query matches brute force on the inserted points.
    Rect win{200, 200, 600, 600};
    std::vector<Point> qrange = qt.rangeQuery(win);
    std::size_t bruteCount = 0;
    for (const Point& p : inserted)
        if (win.containsPoint(p)) ++bruteCount;
    CHECK_EQ(qrange.size(), bruteCount);

    return testing::summary("spatial_index");
}
