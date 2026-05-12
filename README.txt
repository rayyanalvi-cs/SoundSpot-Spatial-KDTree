SOUNDSPOT: SPATIAL KD-TREE DATABASE
OVERVIEW
SoundSpot is a high-performance C++ spatial database built to optimize live music discovery across Karachi. By implementing k-Dimensional indexing, it eliminates the scalability bottlenecks of standard O(n) linear searches through hierarchical space partitioning. The system executes sub-millisecond geographic queries, efficiently handling fixed-radius mapping and dynamic K-nearest neighbor searches in real-time.

------THE PROBLEM------
As the local music scene expands, standard array-based databases face exponential latency in spatial queries. Comparing user coordinates against thousands of venues in real-time is unsustainable due to:

Linear Decay: Proximity checks scale poorly as the number of events grows.

CPU Overhead: Frequent square root calculations drain system resources.

Static Maps: Standard structures lack dynamic re-indexing for new events.

------THE SOLUTION: DUAL-LAYERED K-D TREES------
SoundSpot solves this bottleneck by constructing balanced k-D Trees using a recursive median-splitting strategy. Because standard Binary Search Trees only handle 1D data, this system partitions multi-dimensional space (X, Y) by cycling axes to create geographic quadrants.

The architecture is divided into two layers:

AREA FORESTS: Specific k-D Trees for high-density zones like Clifton, DHA, and Saddar. This allows for localized maintenance and rapid area-specific queries.

GLOBAL DIRECTORY: A master index tracking every event in the system, facilitating cross-city "Find Closest Anywhere" functionality with zero geographic silos.

CORE FEATURES & OPTIMIZATIONS
SUB-MILLISECOND PRUNING: Implements an Overlap Test protocol. If the perpendicular distance to a boundary fence is greater than the search radius, the system aggressively ignores irrelevant branches, pruning up to 60% of search operations.

SQUARED DISTANCE HACK: Skips expensive square root operations during tree traversal to save thousands of CPU cycles, only converting back to standard kilometers for the final user display.

DYNAMIC REBALANCING: Tracks insertions and automatically triggers a tree rebuild when the insertCount hits 10. It flattens the tree and reconstructs it from scratch using median-sort to restore the logarithmic O(log n) speed limit.

MAX-HEAP KNN: Finds the top K closest spots using a priority queue. The Max-Heap leaderboard keeps the furthest candidate at the top. As closer venues enter, the worst is popped, causing the pruning radius to shrink dynamically during the search.

GRAPHVIZ VISUALIZER: Includes a diagnostic tool to export the tree structure as a .dot file for real-time memory dumping and health monitoring.

TRAVEL ESTIMATIONS: Calculates real-world impact by outputting estimated travel times based on a 30 km/h average speed.

------TIME COMPLEXITY------
Insert / Delete: O(log n) - Binary Traversal

K-Nearest Neighbor: O(log n) - Subtree Pruning

Range Search: O(root(n) + k) - Boundary Clipping

Rebalance: O(n log n) - Median Build

------CLI DASHBOARD / USAGE------
Upon compiling and running the main application, the console provides a 7-option menu:

Insert Concert into Area

Browse Concerts by Area

Location-Based Range Search (e.g., all events within 5km)

Global Search (Nearest Anywhere)

Delete Concert (Automatically handles complex successor node promotion across axes)

Export Graphviz Tree (.dot file)

Exit

AUTHOR
Rayyan Aamir Alvi
Batch of 2028
Data Structures and Algorithms 2