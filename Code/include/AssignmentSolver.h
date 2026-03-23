#ifndef ASSIGNMENT_SOLVER_H
#define ASSIGNMENT_SOLVER_H

#include <vector>
#include <string>
#include <set>
#include <map>
#include <utility>
#include "DataTypes.h"
#include "Graph.h"

/**
 * @brief Represents a single review assignment (one reviewer → one submission).
 */
struct Assignment {
    int submissionId;
    int reviewerId;
    int matchDomain;   ///< The topic domain on which they were matched
};

/**
 * @brief Describes a submission that did not receive enough reviewers.
 */
struct MissingReview {
    int submissionId;
    int domain;        ///< The primary domain of the submission
    int count;         ///< How many reviews are still missing
};

/**
 * @brief Builds the flow network, runs Edmonds-Karp, and produces output.
 *
 * Flow network layout (all nodes are integers):
 *
 *   Source (0)
 *     └─► Submission_i  [capacity = MinReviewsPerSubmission]
 *           └─► Reviewer_j  [capacity = 1, only if domains match]
 *                 └─► Sink (N+M+1)  [capacity = MaxReviewsPerReviewer]
 *
 * Node IDs:
 *   Source        = 0
 *   Submission i  = i + 1             (i ∈ [0, N-1])
 *   Reviewer j    = N + j + 1         (j ∈ [0, M-1])
 *   Sink          = N + M + 1
 *
 * The assignment is fully feasible iff maxFlow = N × MinReviewsPerSubmission.
 */
class AssignmentSolver {
public:
    /**
     * @brief Generates review assignments using max-flow (Edmonds-Karp).
     *
     * @param submissions  List of paper submissions.
     * @param reviewers    List of reviewers.
     * @param params       Problem parameters (mode, min/max, etc.).
     * @param missing      [out] Submissions that could not be fully assigned.
     * @param excluded     Set of reviewer IDs to ignore (used in risk analysis).
     * @return             Sorted list of assignments.
     *
     * Time complexity: O(R × (V + E)) per Edmonds-Karp BFS iteration,
     *                  with at most O(V × E) iterations → O(V² × E) overall.
     *                  In practice much faster for this sparse graph.
     */
    static std::vector<Assignment> generateAssignments(
        const std::vector<Submission>& submissions,
        const std::vector<Reviewer>&   reviewers,
        const Parameters&              params,
        std::vector<MissingReview>&    missing,
        const std::set<int>&           excluded = {}
    );

    /**
     * @brief Risk analysis: finds reviewers whose removal makes the assignment infeasible.
     *
     * For k=1: iterates over every reviewer, excludes them, re-runs max-flow.
     *          O(M × EdmondsKarp) = O(M × V² × E).
     *
     * For k>1: combinatorial — outline only (not fully implemented).
     *          Approach: iterate over all C(M,k) subsets or use repeated
     *          augmentation with flow bounds, combined with min-cut analysis.
     *
     * @param k  Number of reviewers whose simultaneous absence is tested.
     * @return   Sorted list of risky reviewer IDs.
     */
    static std::vector<int> riskAnalysis(
        const std::vector<Submission>& submissions,
        const std::vector<Reviewer>&   reviewers,
        const Parameters&              params,
        int                            k
    );

    /**
     * @brief Writes the assignment and/or risk analysis results to a CSV file.
     */
    static void writeOutput(
        const std::string&              filename,
        const std::vector<Assignment>&  assignments,
        const std::vector<MissingReview>& missing,
        const Parameters&              params,
        const std::vector<int>&        riskyReviewers
    );

    // ── Edmonds-Karp components (public so they can be tested/documented) ──

    /**
     * @brief Runs Edmonds-Karp max-flow on g from source to sink.
     * @complexity O(V × E²) worst case.
     */
    static void edmondsKarp(Graph<int>* g, int source, int sink);

    /**
     * @brief BFS to find an augmenting path in the residual graph.
     *        Sets each vertex's `path` edge pointer on the discovered path.
     * @return true if the sink was reached.
     * @complexity O(V + E).
     */
    static bool bfsAugmentingPath(Graph<int>* g, Vertex<int>* s, Vertex<int>* t);

    /**
     * @brief Traces back from t to s and returns the bottleneck residual capacity.
     * @complexity O(V).
     */
    static double minResidualAlongPath(Vertex<int>* s, Vertex<int>* t);

    /**
     * @brief Augments flow along the path found by bfsAugmentingPath by value f.
     * @complexity O(V).
     */
    static void augmentFlow(Vertex<int>* s, Vertex<int>* t, double f);

private:
    /**
     * @brief Builds the flow graph for the given parameters and exclusion set.
     *        Populates matchDomainMap so that assignments can record which domain matched.
     */
    static Graph<int>* buildFlowGraph(
        const std::vector<Submission>& submissions,
        const std::vector<Reviewer>&   reviewers,
        const Parameters&              params,
        const std::set<int>&           excluded,
        std::map<std::pair<int,int>, int>& matchDomainMap
    );

    // ── Node-ID helpers (keep arithmetic in one place) ──
    static int sourceId()                          { return 0; }
    static int subNode(int i)                      { return i + 1; }
    static int revNode(int j, int numSubs)         { return numSubs + j + 1; }
    static int sinkId(int numSubs, int numRevs)    { return numSubs + numRevs + 1; }
};

#endif // ASSIGNMENT_SOLVER_H