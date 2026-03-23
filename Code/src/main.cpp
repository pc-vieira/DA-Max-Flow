#include <iostream>
#include <string>
#include <cstring>
#include <sstream>
#include <vector>

#include "../include/Graph.h"
#include "../include/DataTypes.h"
#include "../include/Parser.h"

// Constants to prevent ID collisions in the Graph
const int SOURCE_NODE = 0;
const int SINK_NODE = 999999;
const int REVIEWER_OFFSET = 10000; // E.g., Reviewer 1 becomes node 10001

// Function prototype
void buildNetworkFlowGraph(Graph<int>& g, const std::vector<Submission>& subs,
                           const std::vector<Reviewer>& revs, const Parameters& params);

void runInteractiveMenu();
void runBatchMode(const std::string& inputFile, const std::string& riskFile);

template <class T> void edmondsKarp(Graph<T> *g, int source, int target);
template <class T> void augmentFlowAlongPath(Vertex<T> *s, Vertex<T> *t, double f);
template <class T> double findMinResidualAlongPath(Vertex<T> *s, Vertex<T> *t);
template <class T> bool findAugmentingPath(Graph<T> *g, Vertex<T> *s, Vertex<T> *t);

int main(int argc, char* argv[]) {
    if (argc >= 3 && std::strcmp(argv[1], "-b") == 0) {
        std::string inputFile = argv[2];
        std::string riskFile = "";

        if (argc >= 4) {
            riskFile = argv[3];
        }

        std::cout << "Starting in Batch Mode...\n";
        runBatchMode(inputFile, riskFile);
    }
    else if (argc == 1) {
        std::cout << "Starting Interactive Mode...\n";
        runInteractiveMenu();
    }
    else {
        std::cerr << "Error: Invalid command line arguments.\n";
        std::cerr << "Usage for batch mode: " << argv[0] << " -b <input.csv> [risk.csv]\n";
        std::cerr << "Usage for interactive mode: " << argv[0] << "\n";
        return 1;
    }

    return 0;
}

void runInteractiveMenu() {
    bool running = true;
    int choice;

    std::vector<Submission> submissions;
    std::vector<Reviewer> reviewers;
    Parameters params;

    while (running) {
        std::cout << "\n=== Scientific Conference Organization Tool ===\n";
        std::cout << "1. Load Data (CSV)\n";
        std::cout << "2. View Data\n";
        std::cout << "3. Run Review Assignment\n";
        std::cout << "4. Run Risk Analysis\n";
        std::cout << "0. Exit\n";
        std::cout << "Enter your choice: ";

        std::cin >> choice;

        if (std::cin.fail()) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cerr << "Invalid input. Please enter a number.\n";
            continue;
        }

        switch (choice) {
            case 1: {
                std::string filename;
                std::cout << "Enter the path to your dataset (e.g., ../data/input/dataset1.csv): ";
                std::cin >> filename;

                // Clear previous data if loading a new file
                submissions.clear();
                reviewers.clear();

                if (Parser::parseFile(filename, submissions, reviewers, params)) {
                    std::cout << "-> Successfully loaded data from " << filename << "!\n";
                    std::cout << "   Found " << submissions.size() << " submissions and " << reviewers.size() << " reviewers.\n";
                } else {
                    std::cerr << "-> ERROR: Could not open or read file " << filename << ".\n";
                    std::cerr << "   Make sure the path is correct relative to the executable.\n";
                }
                break;
            }
            case 2:
                std::cout << "\n--- Viewing Loaded Data ---\n";
                if (submissions.empty() && reviewers.empty()) {
                    std::cout << "No data loaded yet. Please use option 1 first.\n";
                } else {
                    std::cout << "[Parameters]\n";
                    std::cout << "Min Reviews per Submission: " << params.minReviewsPerSubmission << "\n";
                    std::cout << "Max Reviews per Reviewer: " << params.maxReviewsPerReviewer << "\n\n";

                    std::cout << "[Submissions (" << submissions.size() << ")]\n";
                    for (const auto& sub : submissions) {
                        std::cout << " - ID: " << sub.id << " | Title: " << sub.title << " | Primary Domain: " << sub.primaryDomain << "\n";
                    }

                    std::cout << "\n[Reviewers (" << reviewers.size() << ")]\n";
                    for (const auto& rev : reviewers) {
                        std::cout << " - ID: " << rev.id << " | Name: " << rev.name << " | Primary Expertise: " << rev.primaryExpertise << "\n";
                    }
                }
                break;
            case 3: {
                std::cout << "\n--- Running Review Assignment (Max-Flow) ---\n";
                if (submissions.empty() || reviewers.empty()) {
                    std::cout << "Error: No data loaded. Please use Option 1 first.\n";
                    break;
                }

                // 1. Create the empty graph
                Graph<int> reviewGraph;

                // 2. Build the network using the parsed data
                std::cout << "Building Network Flow Graph...\n";
                buildNetworkFlowGraph(reviewGraph, submissions, reviewers, params);

                // 3. Run Edmonds-Karp Max-Flow algorithm
                std::cout << "Running Edmonds-Karp algorithm...\n";
                edmondsKarp(&reviewGraph, SOURCE_NODE, SINK_NODE);

                // 4. Extract and print the results
                std::cout << "\n=== Final Review Assignments ===\n";
                int totalAssignments = 0;

                // Loop through all submissions
                for (const auto& sub : submissions) {
                    Vertex<int>* subNode = reviewGraph.findVertex(sub.id);
                    if (subNode != nullptr) {
                        std::cout << "Submission " << sub.id << " ('" << sub.title << "') assigned to:\n";
                        int reviewsForThisPaper = 0;

                        // Check all edges going out from this submission
                        for (auto edge : subNode->getAdj()) {
                            // If the flow is 1, the algorithm assigned this reviewer!
                            if (edge->getFlow() == 1) {
                                // Subtract the offset to get the real Reviewer ID back
                                int realRevId = edge->getDest()->getInfo() - REVIEWER_OFFSET;
                                std::cout << "  -> Reviewer " << realRevId << "\n";
                                totalAssignments++;
                                reviewsForThisPaper++;
                            }
                        }

                        if (reviewsForThisPaper == 0) {
                            std::cout << "  -> [WARNING: No reviewers assigned!]\n";
                        }
                    }
                }

                std::cout << "\nTotal reviews assigned across all papers: " << totalAssignments << "\n";
                break;
            }
            case 4:
                std::cout << "-> (Placeholder) Running risk analysis...\n";
                break;
            case 0:
                std::cout << "Exiting program. Goodbye!\n";
                running = false;
                break;
            default:
                std::cerr << "Invalid option. Please try again.\n";
                break;
        }
    }
}

void runBatchMode(const std::string& inputFile, const std::string& riskFile) {
    std::vector<Submission> submissions;
    std::vector<Reviewer> reviewers;
    Parameters params;

    std::cout << "Reading input file: " << inputFile << "\n";

    if (Parser::parseFile(inputFile, submissions, reviewers, params)) {
        std::cout << "-> Data loaded successfully in batch mode!\n";
        std::cout << "   Submissions: " << submissions.size() << " | Reviewers: " << reviewers.size() << "\n";

        // Output file name from parameters
        std::cout << "   Target output file: " << params.outputFileName << "\n";
    } else {
        std::cerr << "-> FATAL ERROR: Failed to load batch file.\n";
    }

    if (!riskFile.empty()) {
        std::cout << "Risk analysis output will go to: " << riskFile << "\n";
    }
}

void buildNetworkFlowGraph(Graph<int>& g, const std::vector<Submission>& subs,
                           const std::vector<Reviewer>& revs, const Parameters& params) {

    // 1. Create the Super-Source and Super-Sink nodes
    g.addVertex(SOURCE_NODE);
    g.addVertex(SINK_NODE);

    // 2. Add Submissions and connect: Source -> Submission
    for (const auto& sub : subs) {
        g.addVertex(sub.id);
        // Capacity = Minimum reviews required per submission
        g.addEdge(SOURCE_NODE, sub.id, params.minReviewsPerSubmission);
    }

    // 3. Add Reviewers and connect: Reviewer -> Sink
    for (const auto& rev : revs) {
        int graphRevId = rev.id + REVIEWER_OFFSET;
        g.addVertex(graphRevId);
        // Capacity = Maximum reviews allowed per reviewer
        g.addEdge(graphRevId, SINK_NODE, params.maxReviewsPerReviewer);
    }

    // 4. Connect Submissions -> Reviewers (Task 2.1 only uses Primary Domains)
    for (const auto& sub : subs) {
        for (const auto& rev : revs) {
            // If the paper's domain matches the reviewer's expertise
            if (sub.primaryDomain == rev.primaryExpertise) {
                // Add an edge with a capacity of 1
                g.addEdge(sub.id, rev.id + REVIEWER_OFFSET, 1);
            }
        }
    }
}

// Main function implementing the Edmonds-Karp algorithm
template <class T>
void edmondsKarp(Graph<T> *g, int source, int target) {
    // Find source and target vertices in the graph
    Vertex<T>* s = g->findVertex(source);
    Vertex<T>* t = g->findVertex(target);

    if (s == nullptr || t == nullptr || s == t) return;

    for (auto v : g->getVertexSet()) {
        for (auto e : v->getAdj()) {
            e->setFlow(0);
        }
    }

    while (findAugmentingPath(g, s, t)) {
        double r = findMinResidualAlongPath(s, t);
        augmentFlowAlongPath(s, t, r);
    }

}

// Function to augment flow along the augmenting path with the given flow value
template <class T>
void augmentFlowAlongPath(Vertex<T> *s, Vertex<T> *t, double f) {
    // Traverse the augmenting path and update the flow values accordingly

    auto v = t;

    while (v != s) {
        auto e = v->getPath();
        if (e->getDest() == v) {
            e->setFlow(e->getFlow() + f);
            v = e->getOrig();
        } else {
            e->setFlow(e->getFlow() - f);
            v = e->getDest();
        }
    }
}

// Function to find the minimum residual capacity along the augmenting path
template <class T>
double findMinResidualAlongPath(Vertex<T> *s, Vertex<T> *t) {
    double f = INF;

    auto v = t;
    double r;

    while (v != s) {
        auto e = v->getPath();
        if (e->getDest() == v) {
            r = e->getWeight() - e->getFlow();
            v = e->getOrig();
        } else {
            r = e->getFlow();
            v = e->getDest();
        }
        if (r < f) f = r;
    }

    return f;
}

// Function to find an augmenting path using Breadth-First Search
template <class T>
bool findAugmentingPath(Graph<T> *g, Vertex<T> *s, Vertex<T> *t) {
    // Mark all vertices as not visited
    for(auto v : g->getVertexSet()) {
        v->setVisited(false);
        v->setPath(nullptr);
    }

    std::queue<Vertex<T>*> q;
    q.push(s);
    s->setVisited(true);

    while (!q.empty() && !t->isVisited()) {
        auto v = q.front();
        q.pop();
        for (auto e : v->getAdj()) {
            auto u = e->getDest();
            double residual = e->getWeight() - e->getFlow();
            if (!u->isVisited() && residual > 0) {
                u->setVisited(true);
                u->setPath(e);
                if (u == t) break;
                q.push(u);
            }
        }
        for (auto e : v->getIncoming()) {
            auto u = e->getOrig();
            double residual = e->getFlow();
            if (!u->isVisited() && residual > 0) {
                u->setVisited(true);
                u->setPath(e);
                if (u == t) break;
                q.push(u);
            }
        }
    }

    // Return true if a path to the target is found, false otherwise
    return t->isVisited();
}