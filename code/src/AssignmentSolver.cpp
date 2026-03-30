#include "AssignmentSolver.h"

#include <fstream>
#include <iostream>
#include <algorithm>
#include <queue>
#include <limits>

// ─────────────────────────────────────────────────────────────────────────────
//  buildFlowGraph
// ─────────────────────────────────────────────────────────────────────────────

/**
 * @brief Constructs the flow network for the review assignment problem.
 *
 * Node layout:
 *   0            → source
 *   1 .. N       → submission nodes  (submission index i  → node i+1)
 *   N+1 .. N+M   → reviewer nodes    (reviewer index j   → node N+j+1)
 *   N+M+1        → sink
 *
 * Edges:
 *   source → sub_i          capacity = MinReviewsPerSubmission
 *   sub_i  → rev_j          capacity = 1   (domain match; see mode rules below)
 *   rev_j  → sink           capacity = MaxReviewsPerReviewer
 *
 * Domain matching by GenerateAssignments mode:
 *   1 → sub.primary   == rev.primary
 *   2 → (sub.primary OR sub.secondary) == rev.primary
 *   3 → (sub.primary OR sub.secondary) == (rev.primary OR rev.secondary)
 *
 * @complexity O(N × M) to build.
 */
Graph<int>* AssignmentSolver::buildFlowGraph(
    const std::vector<Submission>&    subs,
    const std::vector<Reviewer>&      revs,
    const Parameters&                 params,
    const std::set<int>&              excluded,
    std::map<std::pair<int,int>, int>& matchMap)
{
    int N    = (int)subs.size();
    int M    = (int)revs.size();
    int src  = sourceId();
    int snk  = sinkId(N, M);
    int mode = params.generateAssignments;

    auto* g = new Graph<int>();

    // Add all nodes
    g->addVertex(src);
    for (int i = 0; i < N; i++) g->addVertex(subNode(i));
    for (int j = 0; j < M; j++) g->addVertex(revNode(j, N));
    g->addVertex(snk);

    // Source → submissions
    for (int i = 0; i < N; i++)
        g->addEdge(src, subNode(i), params.minReviewsPerSubmission);

    // Submissions → reviewers  (domain-based matching)
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < M; j++) {
            if (excluded.count(revs[j].id)) continue;

            int matchDom = -1;

            // Primary sub domain vs primary reviewer expertise (all modes)
            if (subs[i].primaryDomain == revs[j].primaryExpertise)
                matchDom = subs[i].primaryDomain;

            // Secondary sub domain vs primary reviewer expertise (modes 2 and 3)
            if (matchDom < 0 && mode >= 2
                    && subs[i].secondaryDomain > 0
                    && subs[i].secondaryDomain == revs[j].primaryExpertise)
                matchDom = subs[i].secondaryDomain;

            // Primary sub domain vs secondary reviewer expertise (mode 3 only)
            if (matchDom < 0 && mode >= 3
                    && revs[j].secondaryExpertise > 0
                    && subs[i].primaryDomain == revs[j].secondaryExpertise)
                matchDom = subs[i].primaryDomain;

            // Secondary sub vs secondary reviewer (mode 3 only)
            if (matchDom < 0 && mode >= 3
                    && subs[i].secondaryDomain > 0
                    && revs[j].secondaryExpertise > 0
                    && subs[i].secondaryDomain == revs[j].secondaryExpertise)
                matchDom = subs[i].secondaryDomain;

            if (matchDom > 0) {
                int sn = subNode(i);
                int rn = revNode(j, N);
                g->addEdge(sn, rn, 1.0);
                matchMap[{sn, rn}] = matchDom;
            }
        }
    }

    // Reviewers → sink
    for (int j = 0; j < M; j++) {
        if (!excluded.count(revs[j].id))
            g->addEdge(revNode(j, N), snk, params.maxReviewsPerReviewer);
    }

    return g;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Edmonds-Karp components
// ─────────────────────────────────────────────────────────────────────────────

/**
 * @brief BFS over the residual graph.  For each forward edge (u→v) the
 *        residual capacity is  weight − flow.  For each backward edge the
 *        residual capacity is the current flow on that edge.
 *
 *        The path is stored by writing the traversed Edge* into each
 *        vertex's `path` field.  augmentFlow/minResidualAlongPath use
 *        e->getDest()==v to distinguish forward vs backward traversal.
 *
 * @complexity O(V + E).
 */
bool AssignmentSolver::bfsAugmentingPath(Graph<int>* g,
                                          Vertex<int>* s,
                                          Vertex<int>* t)
{
    // Reset state
    for (auto v : g->getVertexSet()) {
        v->setVisited(false);
        v->setPath(nullptr);
    }

    std::queue<Vertex<int>*> q;
    s->setVisited(true);
    q.push(s);

    while (!q.empty() && !t->isVisited()) {
        auto v = q.front(); q.pop();

        // Forward edges: residual = weight - flow
        for (auto e : v->getAdj()) {
            auto u = e->getDest();
            if (!u->isVisited() && (e->getWeight() - e->getFlow()) > 1e-9) {
                u->setVisited(true);
                u->setPath(e);
                q.push(u);
            }
        }

        // Backward (reverse) edges: residual = flow already pushed
        for (auto e : v->getIncoming()) {
            auto u = e->getOrig();
            if (!u->isVisited() && e->getFlow() > 1e-9) {
                u->setVisited(true);
                u->setPath(e);
                q.push(u);
            }
        }
    }

    return t->isVisited();
}

/**
 * @brief Traces the path from t back to s and returns the bottleneck residual.
 * @complexity O(V).
 */
double AssignmentSolver::minResidualAlongPath(Vertex<int>* s, Vertex<int>* t)
{
    double f = std::numeric_limits<double>::max();
    auto   v = t;

    while (v != s) {
        auto e = v->getPath();
        double r = (e->getDest() == v)
                   ? (e->getWeight() - e->getFlow())   // forward
                   : e->getFlow();                      // backward
        if (r < f) f = r;
        v = (e->getDest() == v) ? e->getOrig() : e->getDest();
    }
    return f;
}

/**
 * @brief Pushes f units of flow along the path encoded in `path` pointers.
 * @complexity O(V).
 */
void AssignmentSolver::augmentFlow(Vertex<int>* s, Vertex<int>* t, double f)
{
    auto v = t;
    while (v != s) {
        auto e = v->getPath();
        if (e->getDest() == v) {
            e->setFlow(e->getFlow() + f);   // forward edge
            v = e->getOrig();
        } else {
            e->setFlow(e->getFlow() - f);   // backward edge
            v = e->getDest();
        }
    }
}

/**
 * @brief Full Edmonds-Karp: repeatedly find shortest augmenting paths (BFS)
 *        until no augmenting path exists.
 *
 * @complexity O(V × E²) worst case.
 *             For this graph: V = N + M + 2,  E = N + N×M + M (sparse).
 */
void AssignmentSolver::edmondsKarp(Graph<int>* g, int source, int sink)
{
    auto s = g->findVertex(source);
    auto t = g->findVertex(sink);
    if (!s || !t || s == t) return;

    while (bfsAugmentingPath(g, s, t)) {
        double r = minResidualAlongPath(s, t);
        augmentFlow(s, t, r);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  generateAssignments
// ─────────────────────────────────────────────────────────────────────────────

/**
 * @brief Builds the flow graph, runs Edmonds-Karp, and extracts assignments.
 *
 * After the algorithm, a submission-reviewer pair (i, j) is assigned iff
 * the edge subNode(i) → revNode(j, N) carries flow == 1.
 *
 * If total flow < N × MinReviewsPerSubmission the assignment is incomplete;
 * the `missing` vector describes the deficit per submission.
 *
 * @complexity O(V²E) dominated by Edmonds-Karp.
 */
std::vector<Assignment> AssignmentSolver::generateAssignments(
    const std::vector<Submission>&  subs,
    const std::vector<Reviewer>&    revs,
    const Parameters&               params,
    std::vector<MissingReview>&     missing,
    const std::set<int>&            excluded)
{
    missing.clear();

    int N = (int)subs.size();
    int M = (int)revs.size();

    std::map<std::pair<int,int>, int> matchMap;
    Graph<int>* g = buildFlowGraph(subs, revs, params, excluded, matchMap);

    edmondsKarp(g, sourceId(), sinkId(N, M));

    std::vector<Assignment> assignments;

    for (int i = 0; i < N; i++) {
        int sn = subNode(i);
        auto* v = g->findVertex(sn);
        if (!v) continue;

        int assigned = 0;
        for (auto e : v->getAdj()) {
            if (e->getFlow() < 0.5) continue;   // flow is 0 or 1

            int rn = e->getDest()->getInfo();
            int j  = rn - N - 1;                // reviewer index
            if (j < 0 || j >= M) continue;      // skip edge to sink (shouldn't happen)

            Assignment a;
            a.submissionId = subs[i].id;
            a.reviewerId   = revs[j].id;
            a.matchDomain  = matchMap.count({sn, rn}) ? matchMap.at({sn, rn})
                                                       : subs[i].primaryDomain;
            assignments.push_back(a);
            assigned++;
        }

        int deficit = params.minReviewsPerSubmission - assigned;
        if (deficit > 0) {
            MissingReview mr;
            mr.submissionId = subs[i].id;
            mr.domain       = subs[i].primaryDomain;
            mr.count        = deficit;
            missing.push_back(mr);
        }
    }

    delete g;

    // Sort by submissionId, then reviewerId
    std::sort(assignments.begin(), assignments.end(),
        [](const Assignment& a, const Assignment& b) {
            if (a.submissionId != b.submissionId)
                return a.submissionId < b.submissionId;
            return a.reviewerId < b.reviewerId;
        });

    std::sort(missing.begin(), missing.end(),
        [](const MissingReview& a, const MissingReview& b) {
            return a.submissionId < b.submissionId;
        });

    return assignments;
}

// ─────────────────────────────────────────────────────────────────────────────
//  riskAnalysis
// ─────────────────────────────────────────────────────────────────────────────

/**
 * @brief For k=1: iterates over every reviewer, excludes them one at a time,
 *        re-runs the assignment, and flags reviewers whose removal causes
 *        at least one submission to fall below MinReviewsPerSubmission.
 *
 *        For k>1 (outline only, not fully implemented):
 *          - Iterate over all C(M, k) subsets of reviewers.
 *          - For each subset, rebuild the graph excluding those reviewers,
 *            run Edmonds-Karp, and check feasibility.
 *          - Alternatively, combine min-cut analysis with ILP or greedy
 *            heuristics to avoid exponential enumeration.
 *          - Complexity: O(C(M,k) × V²E) in the brute-force case.
 *
 * @complexity (k=1) O(M × V²E).
 */
std::vector<int> AssignmentSolver::riskAnalysis(
    const std::vector<Submission>& subs,
    const std::vector<Reviewer>&   revs,
    const Parameters&              params,
    int                            k)
{
    std::vector<int> risky;

    if (k == 1) {
        for (const auto& rev : revs) {
            std::set<int>            excluded = {rev.id};
            std::vector<MissingReview> missing;
            auto assignments = generateAssignments(subs, revs, params, missing, excluded);

            // Risky if any submission is under-reviewed
            if (!missing.empty()) {
                risky.push_back(rev.id);
            }
        }
    }
    // k > 1: not fully implemented (see complexity outline above)

    std::sort(risky.begin(), risky.end());
    return risky;
}

// ─────────────────────────────────────────────────────────────────────────────
//  writeOutput
// ─────────────────────────────────────────────────────────────────────────────

/**
 * @brief Writes the full output (assignments or missing-review report, plus
 *        optional risk analysis) to filename.
 *
 * Output sections (order immaterial per spec, here we write assignments first):
 *
 *   If assignment succeeded:
 *     #SubmissionId,ReviewerId,Match
 *     ...
 *     #ReviewerId,SubmissionId,Match
 *     ...
 *     #Total: N
 *
 *   If assignment failed:
 *     #SubmissionId,Domain,MissingReviews
 *     ...
 *
 *   If risk analysis enabled:
 *     #Risk Analysis: K
 *     id1, id2, ...
 */
void AssignmentSolver::writeOutput(
    const std::string&               filename,
    const std::vector<Assignment>&   assignments,
    const std::vector<MissingReview>& missing,
    const Parameters&                params,
    const std::vector<int>&          riskyReviewers)
{
    // Fix 1: Ensure it saves in data/output/
    // If the filename doesn't already have a path, we prepend the relative path
    // assuming you are running the executable from the 'build' folder.
    std::string outPath = filename;
    if (outPath.find("/") == std::string::npos && outPath.find("\\") == std::string::npos) {
        outPath = "../data/output/" + filename;
    }

    std::ofstream out(outPath);
    if (!out.is_open()) {
        std::cerr << "ERROR: Cannot open output file '" << outPath << "'\n";
        std::cerr << "Make sure the 'data/output' directory actually exists!\n";
        return;
    }

    if (params.generateAssignments > 0) {
        // Fix 2: Always print the assignments that were successfully made
        out << "#SubmissionId,ReviewerId,Match\n";
        for (const auto& a : assignments)
            out << a.submissionId << ", " << a.reviewerId << ", " << a.matchDomain << "\n";

        // By reviewer (re-sort)
        std::vector<Assignment> byReviewer = assignments;
        std::sort(byReviewer.begin(), byReviewer.end(),
            [](const Assignment& a, const Assignment& b) {
                if (a.reviewerId != b.reviewerId) return a.reviewerId < b.reviewerId;
                return a.submissionId < b.submissionId;
            });

        out << "#ReviewerId,SubmissionId,Match\n";
        for (const auto& a : byReviewer)
            out << a.reviewerId << ", " << a.submissionId << ", " << a.matchDomain << "\n";

        out << "#Total: " << assignments.size() << "\n";

        // Print the missing reviews section only if there's a deficit
        if (!missing.empty()) {
            out << "#SubmissionId,Domain,MissingReviews\n";
            for (const auto& mr : missing)
                out << mr.submissionId << ", " << mr.domain << ", " << mr.count << "\n";
        }
    }

    // ── Risk analysis section ──────────────────────────────────────────────
    if (params.riskAnalysis > 0) {
        out << "#Risk Analysis: " << params.riskAnalysis << "\n";
        for (size_t i = 0; i < riskyReviewers.size(); i++) {
            if (i > 0) out << ", ";
            out << riskyReviewers[i];
        }
        if (!riskyReviewers.empty()) out << "\n";
    }

    out.close();
    std::cout << "Output written to '" << outPath << "'\n";
}