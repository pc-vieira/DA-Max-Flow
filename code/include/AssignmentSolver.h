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
     * @complexity O(V²E) dominated by Edmonds-Karp; V = N+M+2, E = N + N×M + M.
     */
    static std::vector<Assignment> generateAssignments(const std::vector<Submission>& subs, const std::vector<Reviewer>& revs, const Parameters& params, std::vector<MissingReview>& missing, const std::set<int>& excluded = {}, bool verbose = false);

    /**
     * @brief Risk analysis: finds reviewers whose removal makes the assignment infeasible.
     *
     * For k=1: iterates over every reviewer, excludes them, re-runs max-flow.
     *          @complexity O(M × V²E).
     *
     * For k>1: combinatorial — outline only (not fully implemented).
     *          Brute-force: iterate over all C(M,k) subsets, each costing O(V²E).
     *          @complexity O(C(M,k) × V²E).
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
        const std::string&                filename,
        const std::vector<Assignment>&    assignments,
        const std::vector<MissingReview>& missing,
        const Parameters&                 params,
        const std::vector<int>&           riskyReviewers
    );

    // ── Edmonds-Karp sub-routines (public for Doxygen documentation) ──────

    /** @brief Full Edmonds-Karp loop. @complexity O(V×E²). */
    static void edmondsKarp(Graph<int>* g, int source, int sink, const std::vector<Submission>& subs, const std::vector<Reviewer>& revs, bool verbose = false);

    /** @brief BFS to find a shortest augmenting path. @complexity O(V+E). */
    static bool   bfsAugmentingPath(Graph<int>* g, Vertex<int>* s, Vertex<int>* t);

    /** @brief Bottleneck residual capacity along the BFS path. @complexity O(V). */
    static double minResidualAlongPath(Vertex<int>* s, Vertex<int>* t);

    /** @brief Pushes f units of flow along the BFS path. @complexity O(V). */
    static void   augmentFlow(Vertex<int>* s, Vertex<int>* t, double f);

private:
    /**
     * @brief Builds the flow graph for the given parameters and exclusion set.
     *        Populates matchDomainMap so assignments can record which domain matched.
     * @complexity O(N×M).
     */
    static Graph<int>* buildFlowGraph(
        const std::vector<Submission>&     submissions,
        const std::vector<Reviewer>&       reviewers,
        const Parameters&                  params,
        const std::set<int>&               excluded,
        std::map<std::pair<int,int>, int>& matchDomainMap
    );

    // ── Node-ID helpers (single place for the arithmetic) ─────────────────
    static int sourceId()                       { return 0; }
    static int subNode(int i)                   { return i + 1; }
    static int revNode(int j, int numSubs)      { return numSubs + j + 1; }
    static int sinkId(int numSubs, int numRevs) { return numSubs + numRevs + 1; }
};

#endif // ASSIGNMENT_SOLVER_H