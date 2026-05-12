// Start the header guard to prevent multiple inclusions
#ifndef KDTREE_HPP
// Define the header guard symbol
#define KDTREE_HPP

// Include vector for storing lists of data
#include <vector>
// Include string for text/names
#include <string>
// Include utility for pair (two values grouped together)
#include <utility>
// Include queue for priority queue used in KNN search
#include <queue>
// Include fstream for file input/output (Graphviz visualization)
#include <fstream>

// Start the Node struct definition
struct Node {
    // Store the point's coordinates as (x, y)
    std::pair<double, double> point;
    // Store the name/value associated with this location
    std::string value;
    // Pointer to the left child node
    Node* left;
    // Pointer to the right child node
    Node* right;

    // Constructor to initialize a node with coordinates and a name
    Node(std::pair<double,double> p, std::string v);
// End the Node struct
};

// Start the SearchResult struct to hold detailed query results
struct SearchResult {
    // The concert name
    std::string name;
    // Distance in kilometers to the user's location
    double distanceKm;
    // Estimated travel time in minutes (at 30 km/h average speed)
    double estimatedMinutes;
// End the SearchResult struct
};

// Start the KDTree class definition
class KDTree {
// Begin private section (hidden implementation details)
private:
    // Pointer to the root node of the tree
    Node* root;

    // Recursive helper: insert a node at the right position
    Node* insertNode(Node* node, std::pair<double,double> point, std::string value, int depth);
    // Recursive helper: delete a node and maintain tree structure
    Node* deleteNode(Node* node, std::pair<double,double> point, int depth);
    // Recursive helper: find the node with minimum value in a specific dimension
    Node* findMin(Node* node, int dim, int depth);
    // Recursive helper: free all memory used by the tree
    void destroy(Node* node);

    // Recursive helper: find the single closest node to a target location
    void nearestNeighbor(Node* node, std::pair<double,double> target, int depth, Node*& best, double& bestDistSq);
    // Recursive helper: find all nodes within a certain distance of a target location
    void rangeSearch(Node* node, std::pair<double,double> target, double radius, int depth, std::vector<std::pair<double, std::string>>& result);
    // Recursive helper: find the k nearest nodes using a max-heap for pruning
    void knnSearch(Node* node, std::pair<double,double> target, int k, int depth, std::priority_queue<std::pair<double,std::string>>& heap);

    // Calculate squared distance between two points (avoids expensive sqrt)
    double distSq(std::pair<double,double> a, std::pair<double,double> b);
    // Recursive helper: build a balanced tree from a sorted slice of points
    Node* buildBalanced(std::vector<std::pair<std::pair<double,double>, std::string>>& points, int lo, int hi, int depth);
    // Recursive helper: collect all nodes from the tree into a flat list
    void collectNodes(Node* node, std::vector<std::pair<std::pair<double,double>, std::string>>& out);
    // Rebuild the tree to restore balance after many insertions
    void rebalance();
    
    // Recursive helper: generate nodes in Graphviz dot format for visualization
    void generateDotNodes(Node* node, std::ofstream& out, int& nullCount);

    // Number of inserts allowed before triggering an automatic rebalance
    static const int REBALANCE_THRESHOLD = 10;
    // Track how many inserts have happened since the last build/rebalance
    int insertCount;  

// Begin public section (interface for users)
public:
    // Constructor: initialize an empty tree
    KDTree();
    // Destructor: clean up all allocated memory
    ~KDTree();

    // Build a perfectly balanced tree from a list of points all at once
    void build(std::vector<std::pair<std::pair<double,double>, std::string>> points);
    // Insert a new concert location into the tree
    void insert(std::pair<double,double> point, std::string value);
    // Remove a concert location from the tree
    void remove(std::pair<double,double> point);
    
    // Export the tree structure to a Graphviz .dot file for visualization
    void generateDotFile(const std::string& filename);

    // Find the single closest concert to a given location
    std::string nearest(std::pair<double,double> target);
    // Find the k closest concerts with distance and travel time information
    std::vector<SearchResult> nearestK(std::pair<double,double> target, int k);
    // Find all concerts within a certain distance with distance and travel time information
    std::vector<SearchResult> rangeSearch(std::pair<double,double> target, double radius);
    
    // Check if the tree is empty (no concerts loaded)
    bool isEmpty() const { return root == nullptr; }
// End the KDTree class
};

// End the header guard
#endif