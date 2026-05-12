#include <iostream>
#include <limits>
#include <sstream>
#include <vector>
#include <string>
#include <unordered_map>
#include <map>
#include <iomanip>
#include <algorithm>
#include "kdtree.hpp"

using namespace std;

// ─── Concert coordinate registry ─────────────────────────────────────────────
// Stores every concert's (x, y) so we can display them during delete
// Key = concert name, Value = its coordinates
map<string, pair<double,double>> concertCoords;

// ─── Menu ─────────────────────────────────────────────────────────────────────
void showMenu() {
    cout << "\n===== SoundSpot Directory =====\n";
    cout << "1. Insert Concert into Area\n";
    cout << "2. Browse Concerts by Area\n";
    cout << "3. Location-Based Range Search\n";
    cout << "4. Global Search (Nearest Anywhere)\n";
    cout << "5. Delete Concert\n";
    cout << "6. Export Graphviz Tree (.dot file)\n";
    cout << "7. Exit\n";
    cout << "Choose option: ";
}

void clearInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// ─── Area helpers ─────────────────────────────────────────────────────────────

// Prints a numbered list of all available areas
void showAreaOptions(const unordered_map<string, KDTree>& cityMap) {
    cout << "\n  Available Areas:\n";
    int i = 1;
    // Collect into a sorted vector so the order is consistent every time
    vector<string> areas;
    for (auto& kv : cityMap) areas.push_back(kv.first);
    sort(areas.begin(), areas.end());
    for (const auto& a : areas)
        cout << "  " << i++ << ". " << a << "\n";
    cout << "\n";
}

// Finds the real stored key that matches the user's input case-insensitively
// Returns the matched key, or the original input (trimmed) if not found
string normalizeArea(const string& input, const unordered_map<string, KDTree>& cityMap) {
    // Trim leading and trailing whitespace
    size_t start = input.find_first_not_of(" \t\r\n");
    size_t end   = input.find_last_not_of(" \t\r\n");
    string trimmed = (start == string::npos) ? "" : input.substr(start, end - start + 1);

    // Case-insensitive match against all stored keys
    string lower = trimmed;
    transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    for (auto& kv : cityMap) {
        string keyLower = kv.first;
        transform(keyLower.begin(), keyLower.end(), keyLower.begin(), ::tolower);
        // Return the real stored key (preserving original casing)
        if (keyLower == lower) return kv.first;
    }
    // Not found — return trimmed original so the error message is clean
    return trimmed;
}

// ─── Coordinate parser ────────────────────────────────────────────────────────
// Accepts: "2 3"  "2,3"  "(2,3)"  "(2 3)"  "2, 3"  etc.
// Returns true on success and sets x, y
bool parseCoords(double& x, double& y) {
    string line;
    cin >> ws;
    getline(cin, line);

    // Strip parentheses and replace commas with spaces
    string cleaned;
    for (char c : line) {
        if (c == '(' || c == ')') continue;
        cleaned += (c == ',') ? ' ' : c;
    }

    istringstream iss(cleaned);
    if (!(iss >> x >> y)) {
        cout << "  Invalid coordinates. Please enter two numbers (e.g. 2 3 or 2,3).\n";
        return false;
    }
    return true;
}

// ─── Display helpers ──────────────────────────────────────────────────────────

// Prints search results in a table with distance and travel time columns
void printSearchResults(const vector<SearchResult>& res) {
    if (res.empty()) {
        cout << "  No concerts found.\n";
        return;
    }
    cout << "\n  " << left << setw(38) << "Concert Name"
         << setw(14) << "Distance"
         << "Est. Travel Time\n";
    cout << "  " << string(68, '-') << "\n";
    for (const auto& r : res) {
        cout << "  " << left << setw(38) << r.name
             << fixed << setprecision(2) << r.distanceKm << " km      "
             << fixed << setprecision(0) << r.estimatedMinutes << " mins\n";
    }
}

// Shows all concerts in a given area with their stored coordinates
// Used before delete so the user knows exactly what is at each point
void showConcertsWithCoords(const string& area,
                            unordered_map<string, KDTree>& cityMap) {
    // Check the area exists and has data
    if (cityMap.find(area) == cityMap.end() || cityMap.at(area).isEmpty()) {
        cout << "  No concerts currently stored in " << area << ".\n";
        return;
    }

    // Pull all concerts from this area tree (sorted by distance from origin)
    vector<SearchResult> all = cityMap.at(area).nearestK({0, 0}, 999);

    cout << "\n  Concerts in " << area << ":\n";
    cout << "  " << string(60, '-') << "\n";
    cout << "  " << left << setw(5) << "#"
         << setw(38) << "Concert Name"
         << "Coordinates\n";
    cout << "  " << string(60, '-') << "\n";

    for (int i = 0; i < (int)all.size(); i++) {
        cout << "  " << left << setw(5) << (i + 1)
             << setw(38) << all[i].name;

        // Look up stored coordinates for this concert
        if (concertCoords.count(all[i].name)) {
            auto [cx, cy] = concertCoords.at(all[i].name);
            cout << fixed << setprecision(1)
                 << "x=" << cx << ", y=" << cy;
        } else {
            cout << "(coords not on record)";
        }
        cout << "\n";
    }
    cout << "  " << string(60, '-') << "\n";
}

// ─── Main ─────────────────────────────────────────────────────────────────────
int main() {
    // Dual architecture: one KDTree per area + one global tree for cross-area search
    unordered_map<string, KDTree> cityMap;
    // Global tree tracks every concert regardless of area
    KDTree globalTree;

    // Pre-load data — using build() for a perfectly balanced start
    vector<pair<pair<double,double>, string>> cliftonData = {
        {{2, 3}, "Clifton Beach Sunset Qawwali"},
        {{2, 1}, "Neo-Soul Night Clifton"}
    };
    vector<pair<pair<double,double>, string>> dhaData = {
        {{5, 4}, "Defence Night Music Festival"},
        {{7, 7}, "Fusion Fiesta DHA"},
        {{1, 4}, "Seaview Midnight Music Fest"}
    };
    vector<pair<pair<double,double>, string>> saddarData = {
        {{6, 8}, "Sufi Mehfil at Arts Council"},
        {{5, 9}, "Live Lounge Saddar Sessions"},
        {{6, 5}, "Burns Road Beats & Bites"}
    };
    vector<pair<pair<double,double>, string>> bahadurabadData = {
        {{9, 6}, "Coke Studio Live Recording"},
        {{8, 5}, "Karachi Jazz Under Stars"}
    };

    // Build individual area trees
    cityMap["Clifton"].build(cliftonData);
    cityMap["DHA"].build(dhaData);
    cityMap["Saddar"].build(saddarData);
    cityMap["Bahadurabad"].build(bahadurabadData);

    // Merge all concerts into the global tree and the coordinate registry
    vector<pair<pair<double,double>, string>> allData;
    auto registerAll = [&](const vector<pair<pair<double,double>, string>>& v) {
        for (auto& item : v) {
            // Record coordinates so delete can display them
            concertCoords[item.second] = item.first;
            allData.push_back(item);
        }
    };
    registerAll(cliftonData);
    registerAll(dhaData);
    registerAll(saddarData);
    registerAll(bahadurabadData);

    globalTree.build(allData);

    int choice;

    while (true) {
        showMenu();

        if (!(cin >> choice)) {
            cout << "  Invalid input — please enter a number.\n";
            clearInput();
            continue;
        }

        // ── 1. Insert ──────────────────────────────────────────────────────
        if (choice == 1) {
            string area, name;
            double x, y;

            // Show available areas so the user does not have to guess
            showAreaOptions(cityMap);
            cout << "  Enter area name: ";
            cin >> ws;
            getline(cin, area);
            area = normalizeArea(area, cityMap);

            cout << "  Enter coordinates (x y): ";
            if (!parseCoords(x, y)) continue;

            cout << "  Enter concert name: ";
            getline(cin, name);

            if (name.empty()) {
                cout << "  Concert name cannot be empty.\n";
                continue;
            }

            // Insert into the matching area tree
            cityMap[area].insert({x, y}, name);
            // Insert into the global tree for cross-area searches
            globalTree.insert({x, y}, name);
            // Register coordinates so delete can display them later
            concertCoords[name] = {x, y};

            cout << "  Added \"" << name << "\" to " << area
                 << " at (" << fixed << setprecision(1) << x << ", " << y << ").\n";
        }

        // ── 2. Browse by area ──────────────────────────────────────────────
        else if (choice == 2) {
            // Show numbered area list so the user picks by name
            showAreaOptions(cityMap);
            cout << "  Enter area name: ";
            string area;
            cin >> ws;
            getline(cin, area);
            area = normalizeArea(area, cityMap);

            if (cityMap.find(area) == cityMap.end() || cityMap[area].isEmpty()) {
                cout << "  No active events in " << area << ".\n";
                continue;
            }

            // Return all concerts sorted by distance from origin (0,0)
            vector<SearchResult> res = cityMap[area].nearestK({0, 0}, 999);
            cout << "\n  [ All Concerts in " << area << " ]\n";
            printSearchResults(res);
        }

        // ── 3. Range search within an area ────────────────────────────────
        else if (choice == 3) {
            // Show numbered area list
            showAreaOptions(cityMap);
            cout << "  Enter area name: ";
            string area;
            cin >> ws;
            getline(cin, area);
            area = normalizeArea(area, cityMap);

            if (cityMap.find(area) == cityMap.end() || cityMap[area].isEmpty()) {
                cout << "  No active events in " << area << ".\n";
                continue;
            }

            double x, y, r;
            cout << "  Enter your location in " << area << " (x y): ";
            if (!parseCoords(x, y)) continue;

            cout << "  Enter search radius (km): ";
            if (!(cin >> r) || r < 0) { clearInput(); continue; }

            vector<SearchResult> res = cityMap[area].rangeSearch({x, y}, r);
            cout << "\n  [ Concerts within " << fixed << setprecision(1)
                 << r << " km in " << area << " ]\n";
            printSearchResults(res);
        }

        // ── 4. Global nearest search ───────────────────────────────────────
        else if (choice == 4) {
            double x, y;
            int k;

            cout << "  Enter your exact coordinates (x y): ";
            if (!parseCoords(x, y)) continue;

            cout << "  How many nearest concerts to show? ";
            if (!(cin >> k) || k <= 0) { clearInput(); continue; }

            if (globalTree.isEmpty()) {
                cout << "  No concerts found anywhere in the database.\n";
                continue;
            }

            vector<SearchResult> res = globalTree.nearestK({x, y}, k);
            cout << "\n  [ Global Cross-Area Search ]\n";
            printSearchResults(res);
        }

        // ── 5. Delete ──────────────────────────────────────────────────────
        else if (choice == 5) {
            // Show numbered area list so the user picks the right one
            showAreaOptions(cityMap);
            cout << "  Enter area name: ";
            string area;
            cin >> ws;
            getline(cin, area);
            area = normalizeArea(area, cityMap);

            if (cityMap.find(area) == cityMap.end()) {
                cout << "  Area \"" << area << "\" not found in the database.\n";
                continue;
            }

            if (cityMap[area].isEmpty()) {
                cout << "  No concerts in " << area << " to delete.\n";
                continue;
            }

            // Show all concerts in this area WITH their coordinates
            // so the user knows exactly which coordinates to type
            showConcertsWithCoords(area, cityMap);

            double x, y;
            cout << "  Enter coordinates of the concert to delete (x y): ";
            if (!parseCoords(x, y)) continue;

            // Check if a concert actually exists at those coordinates
            // by finding the nearest and seeing if its distance is essentially 0
            vector<SearchResult> check = cityMap[area].nearestK({x, y}, 1);

            if (!check.empty() && check[0].distanceKm < 0.001) {
                // A concert is at those coordinates — record its name before removing
                string deletedName = check[0].name;

                // Remove from the area tree
                cityMap[area].remove({x, y});
                // Remove from the global tree as well
                globalTree.remove({x, y});
                // Remove from the coordinate registry
                concertCoords.erase(deletedName);

                cout << "  Deleted: \"" << deletedName << "\" from "
                     << area << " at (" << fixed << setprecision(1)
                     << x << ", " << y << ").\n";
            } else {
                // Nothing found at those exact coordinates
                cout << "  No concert exists at (" << fixed << setprecision(1)
                     << x << ", " << y << ") in " << area << ".\n";
                cout << "  Tip: check the list above and use the exact coordinates shown.\n";
            }
        }

        // ── 6. Export Graphviz .dot file ───────────────────────────────────
        else if (choice == 6) {
            cout << "\n  --- Export Tree as Graphviz (.dot) ---\n";

            // Show areas plus a global option
            showAreaOptions(cityMap);
            cout << "  Enter area name or type 'global' for the master tree: ";
            cin >> ws;
            string visInput;
            getline(cin, visInput);

            // Trim whitespace
            visInput.erase(0, visInput.find_first_not_of(" \t\r\n"));
            visInput.erase(visInput.find_last_not_of(" \t\r\n") + 1);

            // Check if the user wants the global tree
            string visLower = visInput;
            transform(visLower.begin(), visLower.end(), visLower.begin(), ::tolower);

            if (visLower == "global") {
                if (!globalTree.isEmpty()) {
                    string filename = "global_all_coordinates_tree.dot";
                    globalTree.generateDotFile(filename);
                    cout << "  Paste the file contents into: https://dreampuf.github.io/GraphvizOnline/\n";
                } else {
                    cout << "  The global database is empty.\n";
                }
            } else {
                string area = normalizeArea(visInput, cityMap);
                if (cityMap.find(area) != cityMap.end() && !cityMap[area].isEmpty()) {
                    string filename = area + "_tree.dot";
                    cityMap[area].generateDotFile(filename);
                    cout << "  Paste the file contents into: https://dreampuf.github.io/GraphvizOnline/\n";
                } else {
                    cout << "  No data found for \"" << visInput << "\".\n";
                    cout << "  Try one of the listed areas or 'global'.\n";
                }
            }
        }

        // ── 7. Exit ────────────────────────────────────────────────────────
        else if (choice == 7) {
            cout << "\n  Exiting SoundSpot. Goodbye!\n\n";
            break;
        }

        else {
            cout << "  Invalid option — please choose 1 to 7.\n";
        }
    }
    return 0;
}
