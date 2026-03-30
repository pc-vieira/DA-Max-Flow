#include "AssignmentSolver.h"

#include <fstream>
#include <iostream>
#include <algorithm>
#include <queue>
#include <limits>

/**
 * @brief Constructs the flow network for the review assignment problem.
 *
 * Node layout:
 *   0          → source
 *   1 .. N     → submission nodes  (index i → node i+1)
 *   N+1 .. N+M → reviewer nodes    (index j → node N+j+1)
 *   N+M+1      → sink
 *
 * Edges:
 *   source → sub_i   capacity = MinReviewsPerSubmission
 *   sub_i  → rev_j   capacity = 1  (only when domains match, see mode below)
 *   rev_j  → sink    capacity = MaxReviewsPerReviewer
 *
 * Domain matching by GenerateAssignments mode:
 *   1 → sub.primary == rev.primary
 *   2 → (sub.primary OR sub.secondary) == rev.primary
 *   3 → (sub.primary OR sub.secondary) == (rev.primary OR rev.secondary)
 *
 * @complexity O(N × M).
 */
Graph<int>* AssignmentSolver::buildFlowGraph(
    const std::vector<Submission>&     subs,
    const std::vector<Reviewer>&       revs,
    const Parameters&                  params,
    const std::set<int>&               excluded,
    std::map<std::pair<int,int>, int>& matchMap)
{
    int N    = (int)subs.size();
    int M    = (int)revs.size();
    int src  = sourceId();
    int snk  = sinkId(N, M);
    int mode = params.generateAssignments;

    auto* g = new Graph<int>();

    g->addVertex(src);
    for (int i = 0; i < N; i++) g->addVertex(subNode(i));
    for (int j = 0; j < M; j++) g->addVertex(revNode(j, N));
    g->addVertex(snk);

    for (int i = 0; i < N; i++)
        g->addEdge(src, subNode(i), params.minReviewsPerSubmission);

    for (int i = 0; i < N; i++) {
        for (int j = 0; j < M; j++) {
            if (excluded.count(revs[j].id)) continue;

            int matchDom = -1;

            if (subs[i].primaryDomain == revs[j].primaryExpertise)
                matchDom = subs[i].primaryDomain;

            if (matchDom < 0 && mode >= 2
                    && subs[i].secondaryDomain > 0
                    && subs[i].secondaryDomain == revs[j].primaryExpertise)
                matchDom = subs[i].secondaryDomain;

            if (matchDom < 0 && mode >= 3
                    && revs[j].secondaryExpertise > 0
                    && subs[i].primaryDomain == revs[j].secondaryExpertise)
                matchDom = subs[i].primaryDomain;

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

    for (int j = 0; j < M; j++) {
        if (!excluded.count(revs[j].id))
            g->addEdge(revNode(j, N), snk, params.maxReviewsPerReviewer);
    }

    return g;
}

/**
 * @brief BFS over the residual graph to find a shortest augmenting path.
 *
 * Forward edges have residual capacity weight − flow.
 * Backward edges have residual capacity equal to their current flow.
 * The path is recorded in each vertex's `path` field; getDest()==v
 * distinguishes forward from backward traversal in the trace-back functions.
 *
 * @complexity O(V + E).
 */
bool AssignmentSolver::bfsAugmentingPath(Graph<int>* g, Vertex<int>* s, Vertex<int>* t)
{
    for (auto v : g->getVertexSet()) {
        v->setVisited(false);
        v->setPath(nullptr);
    }

    std::queue<Vertex<int>*> q;
    s->setVisited(true);
    q.push(s);

    while (!q.empty() && !t->isVisited()) {
        auto v = q.front(); q.pop();

        for (auto e : v->getAdj()) {
            auto u = e->getDest();
            if (!u->isVisited() && (e->getWeight() - e->getFlow()) > 1e-9) {
                u->setVisited(true);
                u->setPath(e);
                q.push(u);
            }
        }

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
 * @brief Traces the augmenting path from t to s and returns the bottleneck residual capacity.
 * @complexity O(V).
 */
double AssignmentSolver::minResidualAlongPath(Vertex<int>* s, Vertex<int>* t)
{
    double f = std::numeric_limits<double>::max();
    auto   v = t;

    while (v != s) {
        auto e = v->getPath();
        double r = (e->getDest() == v)
                   ? (e->getWeight() - e->getFlow())
                   : e->getFlow();
        if (r < f) f = r;
        v = (e->getDest() == v) ? e->getOrig() : e->getDest();
    }
    return f;
}

/**
 * @brief Pushes f units of flow along the augmenting path recorded in `path` pointers.
 * @complexity O(V).
 */
void AssignmentSolver::augmentFlow(Vertex<int>* s, Vertex<int>* t, double f)
{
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

/**
 * @brief Runs Edmonds-Karp (BFS-based max-flow) on g from source to sink.
 *
 * Repeatedly finds shortest augmenting paths until none remain.
 * Prints the augmenting paths if verbose mode is enabled.
 *
 * @complexity O(V × E²) worst case.
 */
void AssignmentSolver::edmondsKarp(Graph<int>* g, int source, int sink,
                                   const std::vector<Submission>& subs,
                                   const std::vector<Reviewer>& revs,
                                   bool verbose)
{
    auto s = g->findVertex(source);
    auto t = g->findVertex(sink);
    if (!s || !t || s == t) return;

    int N = (int)subs.size();

    while (bfsAugmentingPath(g, s, t)) {
        double r = minResidualAlongPath(s, t);

        if (verbose) {
            std::vector<int> pathNodes;
            auto v = t;
            while (v != s) {
                pathNodes.push_back(v->getInfo());
                auto e = v->getPath();
                v = (e->getDest() == v) ? e->getOrig() : e->getDest();
            }
            pathNodes.push_back(s->getInfo());
            std::reverse(pathNodes.begin(), pathNodes.end());

            std::cout << "  [Flow Path] Capacity: " << r << " | ";
            for (size_t i = 0; i < pathNodes.size(); ++i) {
                int id = pathNodes[i];
                if (id == source) std::cout << "Source";
                else if (id == sink) std::cout << "Sink";
                else if (id >= 1 && id <= N) std::cout << "Sub " << subs[id - 1].id;
                else std::cout << "Rev " << revs[id - N - 1].id;

                if (i + 1 < pathNodes.size()) std::cout << " -> ";
            }
            std::cout << "\n";
        }

        augmentFlow(s, t, r);
    }
}

/**
 * @brief Builds the flow graph, runs Edmonds-Karp, and extracts assignments.
 */
std::vector<Assignment> AssignmentSolver::generateAssignments(
    const std::vector<Submission>&  subs,
    const std::vector<Reviewer>&    revs,
    const Parameters&               params,
    std::vector<MissingReview>&     missing,
    const std::set<int>&            excluded,
    bool                            verbose)
{
    missing.clear();

    int N = (int)subs.size();
    int M = (int)revs.size();

    std::map<std::pair<int,int>, int> matchMap;
    Graph<int>* g = buildFlowGraph(subs, revs, params, excluded, matchMap);

    edmondsKarp(g, sourceId(), sinkId(N, M), subs, revs, verbose);

    std::vector<Assignment> assignments;

    for (int i = 0; i < N; i++) {
        int sn    = subNode(i);
        auto* v   = g->findVertex(sn);
        if (!v) continue;

        int assigned = 0;
        for (auto e : v->getAdj()) {
            if (e->getFlow() < 0.5) continue;

            int rn = e->getDest()->getInfo();
            int j  = rn - N - 1;
            if (j < 0 || j >= M) continue;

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

/**
 * @brief Finds reviewers whose removal makes a full assignment impossible.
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
            std::set<int>          excluded = {rev.id};
            std::vector<MissingReview> missing;
            // IMPORTANT: Pass false for verbose so it doesn't spam paths during risk analysis
            generateAssignments(subs, revs, params, missing, excluded, false);

            if (!missing.empty())
                risky.push_back(rev.id);
        }
    }

    std::sort(risky.begin(), risky.end());
    return risky;
}

/**
 * @brief Writes assignment results and risk analysis to a CSV file.
 *
 * The assignment section is always written when GenerateAssignments > 0,
 * even if the assignment is incomplete. If incomplete, a missing-review
 * section is appended after the totals.
 *
 * Output format:
 * @code
 * #SubmissionId,ReviewerId,Match
 * ...
 * #ReviewerId,SubmissionId,Match
 * ...
 * #Total: N
 * [#SubmissionId,Domain,MissingReviews   ← only if incomplete]
 * [#Risk Analysis: K                     ← only if RiskAnalysis > 0]
 * @endcode
 */
void AssignmentSolver::writeOutput(
    const std::string&                filename,
    const std::vector<Assignment>&    assignments,
    const std::vector<MissingReview>& missing,
    const Parameters&                 params,
    const std::vector<int>&           riskyReviewers)
{
    std::string outPath = filename;
    if (outPath.find('/') == std::string::npos && outPath.find('\\') == std::string::npos)
        outPath = "../data/output/" + filename;

    std::ofstream out(outPath);
    if (!out.is_open()) {
        std::cerr << "ERROR: Cannot open output file '" << outPath << "'\n";
        return;
    }

    if (params.generateAssignments > 0) {
        out << "#SubmissionId,ReviewerId,Match\n";
        for (const auto& a : assignments)
            out << a.submissionId << ", " << a.reviewerId << ", " << a.matchDomain << "\n";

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

        if (!missing.empty()) {
            out << "#SubmissionId,Domain,MissingReviews\n";
            for (const auto& mr : missing)
                out << mr.submissionId << ", " << mr.domain << ", " << mr.count << "\n";
        }
    }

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