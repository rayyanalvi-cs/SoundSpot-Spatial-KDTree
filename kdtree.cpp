#include "kdtree.hpp"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <limits>

// ─── Node ────────────────────────────────────────────────────────────────────

// Initialize node with 2D coordinates and data
Node::Node(std::pair<double,double> p, std::string v)
    : point(p), value(v), left(nullptr), right(nullptr) {}

// ─── Constructor / Destructor ─────────────────────────────────────────────────

// Start with empty tree and reset rebalance counter
KDTree::KDTree() : root(nullptr), insertCount(0) {}

// Post-order traversal to prevent memory leaks
void KDTree::destroy(Node* node) {
    // Base case: reached a null — nothing to delete
    if (!node) return;
    // Delete left subtree first
    destroy(node->left);
    // Delete right subtree second
    destroy(node->right);
    // Safely delete current node from memory
    delete node;
}

// Automatically clean up entire tree when object is destroyed
KDTree::~KDTree() { destroy(root); }

// ─── Distance (squared) ───────────────────────────────────────────────────────

// Euclidean squared distance — avoids expensive square root operations
double KDTree::distSq(std::pair<double,double> a, std::pair<double,double> b) {
    // X-axis difference
    double dx = a.first  - b.first;
    // Y-axis difference
    double dy = a.second - b.second;
    // Return squared distance
    return dx*dx + dy*dy;
}

// ─── Visualizer (Graphviz Export) ─────────────────────────────────────────────

// Recursive Graphviz generator — walks the tree and writes each node into the .dot file
void KDTree::generateDotNodes(Node* node, std::ofstream& out, int& nullCount) {
    // Stop if node is null
    if (!node) return;

    // Export node label with coordinates and concert name
    out << "    \"" << node << "\" [label=\"("
        << node->point.first << ", " << node->point.second
        << ")\\n" << node->value << "\"];\n";

    // Link current node to left child
    if (node->left) {
        out << "    \"" << node << "\" -> \"" << node->left << "\";\n";
        generateDotNodes(node->left, out, nullCount);
    } else {
        // Represent missing left child as an invisible point for visual symmetry
        out << "    null" << nullCount << " [shape=point, style=invis];\n";
        out << "    \"" << node << "\" -> null" << nullCount << " [style=invis];\n";
        nullCount++;
    }

    // Link current node to right child
    if (node->right) {
        out << "    \"" << node << "\" -> \"" << node->right << "\";\n";
        generateDotNodes(node->right, out, nullCount);
    } else {
        // Represent missing right child as an invisible point for visual symmetry
        out << "    null" << nullCount << " [shape=point, style=invis];\n";
        out << "    \"" << node << "\" -> null" << nullCount << " [style=invis];\n";
        nullCount++;
    }
}

// Main Graphviz export controller — creates the .dot file
void KDTree::generateDotFile(const std::string& filename) {
    // Open output stream for .dot file
    std::ofstream out(filename);
    if (!out.is_open()) {
        std::cout << "Error: Could not create file " << filename << "\n";
        return;
    }

    // Define directed graph format
    out << "digraph KDTree {\n";
    out << "    node [fontname=\"Arial\", shape=box, style=filled, fillcolor=lightblue];\n";

    // Handle edge case of empty tree
    if (!root) {
        out << "    empty [label=\"Empty Tree\"];\n";
    } else {
        int nullCount = 0;
        // Trigger recursive DOT generation
        generateDotNodes(root, out, nullCount);
    }

    out << "}\n";
    out.close();

    std::cout << "Tree successfully exported to '" << filename << "'.\n";
}

// ─── Balanced build ───────────────────────────────────────────────────────────

// Build optimized balanced tree from a sorted slice of points
Node* KDTree::buildBalanced(
    std::vector<std::pair<std::pair<double,double>, std::string>>& points,
    int lo, int hi, int depth)
{
    // Recursion base case — no points left in this slice
    if (lo > hi) return nullptr;

    // Split dimension: 0 for X, 1 for Y — alternates with each level
    int axis = depth % 2;

    // Sort this slice based on the current axis to find the median
    std::sort(points.begin() + lo, points.begin() + hi + 1,
        [axis](const auto& a, const auto& b) {
            return axis == 0 ? a.first.first  < b.first.first
                             : a.first.second < b.first.second;
        });

    // Choose the median point as root to ensure O(log n) height
    int mid = lo + (hi - lo) / 2;

    // Create the node at the median
    Node* node = new Node(points[mid].first, points[mid].second);

    // Recurse on the left half — left space partition
    node->left  = buildBalanced(points, lo,      mid - 1, depth + 1);

    // Recurse on the right half — right space partition
    node->right = buildBalanced(points, mid + 1, hi,      depth + 1);

    return node;
}

// Mass-build tree from scratch from a full list of points
void KDTree::build(std::vector<std::pair<std::pair<double,double>, std::string>> points) {
    // Clear existing tree to prevent memory leaks
    destroy(root);
    // Reset rebalance trigger counter
    insertCount = 0;
    // Handle empty input
    if (points.empty()) { root = nullptr; return; }
    // Trigger O(n log n) balanced construction
    root = buildBalanced(points, 0, (int)points.size() - 1, 0);
}

// ─── Rebalance & Collect ──────────────────────────────────────────────────────

// Flatten tree into a list — used before rebuilding
void KDTree::collectNodes(Node* node,
    std::vector<std::pair<std::pair<double,double>, std::string>>& out)
{
    if (!node) return;
    // Store current node's coordinates and name
    out.push_back({node->point, node->value});
    // Traverse left
    collectNodes(node->left,  out);
    // Traverse right
    collectNodes(node->right, out);
}

// Corrects tree skewing after many insertions
void KDTree::rebalance() {
    std::vector<std::pair<std::pair<double,double>, std::string>> all;
    // Extract all points into a flat list
    collectNodes(root, all);
    // Delete the now-skewed tree
    destroy(root);
    // Reconstruct a perfectly balanced tree
    root = buildBalanced(all, 0, (int)all.size() - 1, 0);
    // Reset counter so rebalancing does not fire immediately again
    insertCount = 0;
}

// ─── Insert ───────────────────────────────────────────────────────────────────

// Standard recursive insertion — finds the right empty slot
Node* KDTree::insertNode(Node* node, std::pair<double,double> point,
                         std::string value, int depth)
{
    // Found insertion spot — create new node here
    if (!node) return new Node(point, value);

    // Determine if we split by X or Y at this level
    int axis = depth % 2;

    // Compare based on the current axis rules
    if ((axis == 0 && point.first  < node->point.first) ||
        (axis == 1 && point.second < node->point.second)) {
        // Insert into the left/smaller partition
        node->left  = insertNode(node->left,  point, value, depth + 1);
    } else {
        // Insert into the right/larger partition
        node->right = insertNode(node->right, point, value, depth + 1);
    }
    return node;
}

// Public insert interface — also handles automatic rebalancing
void KDTree::insert(std::pair<double,double> point, std::string value) {
    // Start insertion from the root
    root = insertNode(root, point, value, 0);
    // Track insertions for dynamic rebalancing
    insertCount++;
    // Trigger rebalance if the tree has become too unbalanced
    if (insertCount >= REBALANCE_THRESHOLD) rebalance();
}

// ─── Find Min & Delete ───────────────────────────────────────────────────────

// Essential helper for deletion — finds the minimum node along a specific dimension
Node* KDTree::findMin(Node* node, int dim, int depth) {
    if (!node) return nullptr;

    // Check if the current split matches the target search dimension
    int axis = depth % 2;

    // If the split axis matches dim, the minimum is guaranteed on the left
    if (axis == dim) {
        if (!node->left) return node;
        return findMin(node->left, dim, depth + 1);
    }

    // Split axis does not match — must search both sides (unlucky path)
    Node* leftMin  = findMin(node->left,  dim, depth + 1);
    // Search the other branch as well
    Node* rightMin = findMin(node->right, dim, depth + 1);

    // Start a 3-way comparison with the current node
    Node* minNode = node;

    // Lambda for comparing two nodes along the target dimension
    auto isSmaller = [dim](Node* a, Node* b) {
        return dim == 0 ? a->point.first  < b->point.first
                        : a->point.second < b->point.second;
    };

    // Compare current node with the left subtree winner
    if (leftMin  && isSmaller(leftMin,  minNode)) minNode = leftMin;

    // Compare current winner with the right subtree winner
    if (rightMin && isSmaller(rightMin, minNode)) minNode = rightMin;

    // Return the absolute minimum found for the specified dimension
    return minNode;
}

// Handles node removal while maintaining spatial correctness
Node* KDTree::deleteNode(Node* node, std::pair<double,double> point, int depth) {
    if (!node) return nullptr;
    int axis = depth % 2;

    // Found the target node to delete
    if (node->point == point) {

        // Right child exists — find its minimum to use as a replacement
        if (node->right) {
            // Find successor that maintains axis sorting
            Node* min = findMin(node->right, axis, depth + 1);
            // Identity swap: copy successor's coordinates into this node
            node->point = min->point;
            // Identity swap: copy successor's name into this node
            node->value = min->value;
            // Recursively delete the original successor from the right subtree
            node->right = deleteNode(node->right, min->point, depth + 1);

        } else if (node->left) {
            // Only left child exists — pull the replacement from the left subtree
            Node* min = findMin(node->left, axis, depth + 1);
            node->point = min->point;
            node->value = min->value;
            node->left  = deleteNode(node->left, min->point, depth + 1);

        } else {
            // Leaf node case — simply delete with no replacement needed
            delete node;
            return nullptr;
        }
        return node;
    }

    // Normal binary search to locate the target node
    if ((axis == 0 && point.first  < node->point.first) ||
        (axis == 1 && point.second < node->point.second)) {
        node->left  = deleteNode(node->left,  point, depth + 1);
    } else {
        node->right = deleteNode(node->right, point, depth + 1);
    }
    return node;
}

// Public interface to remove a point from the tree
void KDTree::remove(std::pair<double,double> point) {
    root = deleteNode(root, point, 0);
}

// ─── Nearest neighbour (single) ───────────────────────────────────────────────

// 1-NN search — finds the single closest node to the target
void KDTree::nearestNeighbor(Node* node, std::pair<double,double> target,
                              int depth, Node*& best, double& bestDistSq)
{
    if (!node) return;

    // Calculate squared distance from this node to the target
    double d = distSq(node->point, target);

    // Update the best record if this node is closer
    if (d < bestDistSq) {
        bestDistSq = d;
        best = node;
    }

    // Determine the splitting axis at this level
    int axis = depth % 2;

    // Signed distance from the target to the splitting line
    double diff = (axis == 0) ? target.first  - node->point.first
                               : target.second - node->point.second;

    // Near side: same side of the line as the target
    Node* near = diff < 0 ? node->left  : node->right;
    // Far side: opposite side of the splitting line
    Node* far  = diff < 0 ? node->right : node->left;

    // Search the near side thoroughly first (greedy path)
    nearestNeighbor(near, target, depth + 1, best, bestDistSq);

    // Fence check: only cross to the far side if a closer point could possibly be there
    if (diff * diff < bestDistSq)
        nearestNeighbor(far, target, depth + 1, best, bestDistSq);
}

// Public-facing manager for the nearest neighbour search
std::string KDTree::nearest(std::pair<double,double> target) {
    Node*  best       = nullptr;
    // Start with infinite distance so any real node beats it
    double bestDistSq = std::numeric_limits<double>::max();
    // Trigger the recursive optimized search
    nearestNeighbor(root, target, 0, best, bestDistSq);
    return best ? best->value : "Not found";
}

// ─── Range search (Updated for real distance) ─────────────────────────────────

// Multi-point radius search — collects all concerts within a circle
void KDTree::rangeSearch(Node* node, std::pair<double,double> target,
                         double radius, int depth,
                         std::vector<std::pair<double, std::string>>& result)
{
    if (!node) return;

    // Check squared distance to the current node
    double dSq = distSq(node->point, target);

    // Collect this point if it falls within the search circle
    if (dSq <= radius * radius) {
        result.push_back({dSq, node->value});
    }

    int axis = depth % 2;

    // Signed distance from the target to the partitioning line
    double diff = (axis == 0) ? target.first  - node->point.first
                               : target.second - node->point.second;

    // Near side: same partition as the target
    Node* near = diff < 0 ? node->left  : node->right;
    // Far side: the opposite partition
    Node* far  = diff < 0 ? node->right : node->left;

    // Always search the near side first
    rangeSearch(near, target, radius, depth + 1, result);

    // Fence check: cross to the far side only if the search circle reaches the line
    if (std::fabs(diff) <= radius)
        rangeSearch(far, target, radius, depth + 1, result);
}

// Public wrapper — converts raw range results into readable SearchResult objects
std::vector<SearchResult> KDTree::rangeSearch(std::pair<double,double> target,
                                               double radius)
{
    std::vector<std::pair<double, std::string>> tempResults;
    // Execute the recursive collection
    rangeSearch(root, target, radius, 0, tempResults);

    std::vector<SearchResult> finalResults;
    for (auto& res : tempResults) {
        // Convert squared distance to real km for user display
        double actualDist = std::sqrt(res.first);
        // Estimate travel time based on 30 km/h average city speed
        double travelTime = (actualDist / 30.0) * 60.0;
        // Package results for the caller
        finalResults.push_back({res.second, actualDist, travelTime});
    }
    return finalResults;
}

// ─── K-nearest neighbours (Updated for real distance) ─────────────────────────

// Top-K search using a max-heap for efficient pruning
void KDTree::knnSearch(Node* node, std::pair<double,double> target,
                       int k, int depth,
                       std::priority_queue<std::pair<double,std::string>>& heap)
{
    if (!node) return;

    double d = distSq(node->point, target);

    // Maintain a leaderboard of the top K closest candidates
    if ((int)heap.size() < k || d < heap.top().first) {
        // Add new candidate to the leaderboard
        heap.push({d, node->value});
        // Evict the farthest candidate if the leaderboard exceeds K
        if ((int)heap.size() > k) heap.pop();
    }

    int axis = depth % 2;
    double diff = (axis == 0) ? target.first  - node->point.first
                               : target.second - node->point.second;

    Node* near = diff < 0 ? node->left  : node->right;
    Node* far  = diff < 0 ? node->right : node->left;

    // Greedy path: search the near side first
    knnSearch(near, target, k, depth + 1, heap);

    // Dynamic fence check: use the worst-best distance as the pruning radius
    if ((int)heap.size() < k || diff * diff < heap.top().first)
        knnSearch(far, target, k, depth + 1, heap);
}

// Public-facing manager for Top-K processing
std::vector<SearchResult> KDTree::nearestK(std::pair<double,double> target, int k) {
    // Priority queue ensures the farthest item among the top-K stays on top
    std::priority_queue<std::pair<double,std::string>> heap;
    // Execute the K-NN recursive logic
    knnSearch(root, target, k, 0, heap);

    std::vector<SearchResult> result(heap.size());
    int i = static_cast<int>(heap.size()) - 1;

    // Empty the max-heap backwards so closest ends up first in the result
    while (!heap.empty()) {
        // Convert squared distance to user-readable km
        double actualDist = std::sqrt(heap.top().first);
        // Estimate travel time at 30 km/h
        double travelTime = (actualDist / 30.0) * 60.0;
        // Fill result vector from closest to furthest
        result[i--] = {heap.top().second, actualDist, travelTime};
        heap.pop();
    }
    return result;
}
