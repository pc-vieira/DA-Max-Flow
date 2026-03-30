#include <iostream>
#include <string>
#include <cstring>
#include <vector>
#include <map>

#include "DataTypes.h"
#include "Parser.h"
#include "AssignmentSolver.h"

// ─────────────────────────────────────────────────────────────────────────────
//  Forward declarations
// ─────────────────────────────────────────────────────────────────────────────
void runInteractiveMenu();
void runBatchMode(const std::string& inputFile, const std::string& outputOverride);

static void printAssignmentsToTerminal(
    const std::vector<Submission>&  submissions,
    const std::vector<Assignment>&  assignments,
    const std::vector<MissingReview>& missing)
{
    // Index assignments by submissionId for fast lookup
    std::map<int, std::vector<const Assignment*>> bySubmission;
    for (const auto& a : assignments)
        bySubmission[a.submissionId].push_back(&a);

    // Build a title lookup from the submissions list
    std::map<int, std::string> titleOf;
    for (const auto& s : submissions)
        titleOf[s.id] = s.title;

    std::cout << "\n=== Final Review Assignments ===\n";

    int totalAssignments = 0;

    for (const auto& sub : submissions) {
        std::cout << "Submission " << sub.id
                  << " ('" << sub.title << "') assigned to:\n";

        auto it = bySubmission.find(sub.id);
        if (it == bySubmission.end() || it->second.empty()) {
            std::cout << "  -> [WARNING: No reviewers assigned!]\n";
        } else {
            for (const auto* a : it->second) {
                std::cout << "  -> Reviewer " << a->reviewerId
                          << "  (domain " << a->matchDomain << ")\n";
                totalAssignments++;
            }
        }
    }

    std::cout << "\nTotal reviews assigned across all papers: "
              << totalAssignments << "\n";

    // If the assignment was incomplete, also list what is still missing
    if (!missing.empty()) {
        std::cout << "\n[WARNING] Assignment INCOMPLETE — missing reviews:\n";
        for (const auto& mr : missing)
            std::cout << "  Submission " << mr.submissionId
                      << "  domain " << mr.domain
                      << "  still needs " << mr.count << " reviewer(s)\n";
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  printRiskToTerminal
// ─────────────────────────────────────────────────────────────────────────────
static void printRiskToTerminal(const std::vector<int>& risky, int k)
{
    std::cout << "\n=== Risk Analysis (k=" << k << ") ===\n";
    if (risky.empty()) {
        std::cout << "No risky reviewers found — the assignment tolerates any "
                  << k << " reviewer absence(s).\n";
    } else {
        std::cout << "The following reviewer(s) are critical "
                  << "(their absence makes a full assignment impossible):\n";
        for (int id : risky)
            std::cout << "  -> Reviewer " << id << "\n";
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Helper: run the full pipeline on already-loaded data
// ─────────────────────────────────────────────────────────────────────────────
static void runPipeline(
    const std::vector<Submission>& submissions,
    const std::vector<Reviewer>&   reviewers,
    const Parameters&              params,
    const std::string&             outputFile,
    bool                           verbose = true)
{
    if (submissions.empty() || reviewers.empty()) {
        std::cerr << "No data to process.\n";
        return;
    }

    // ── Step 1: generate assignments ──────────────────────────────────────
    std::vector<MissingReview> missing;
    std::vector<Assignment>    assignments =
        AssignmentSolver::generateAssignments(submissions, reviewers, params, missing);

    if (verbose)
        printAssignmentsToTerminal(submissions, assignments, missing);

    // ── Step 2: risk analysis ─────────────────────────────────────────────
    std::vector<int> risky;
    if (params.riskAnalysis == 1) {
        risky = AssignmentSolver::riskAnalysis(submissions, reviewers, params, 1);
        if (verbose)
            printRiskToTerminal(risky, 1);
    } else if (params.riskAnalysis > 1) {
        if (verbose)
            std::cout << "\nRisk analysis k=" << params.riskAnalysis
                      << " is outlined but not yet fully implemented.\n";
    }

    // ── Step 3: write output file ─────────────────────────────────────────
    if (params.generateAssignments > 0 || params.riskAnalysis > 0)
        AssignmentSolver::writeOutput(outputFile, assignments, missing, params, risky);
}

// ─────────────────────────────────────────────────────────────────────────────
//  main
// ─────────────────────────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
    if (argc >= 3 && std::strcmp(argv[1], "-b") == 0) {
        // Batch mode:  ./myProg -b input.csv [output.csv]
        std::string inputFile      = argv[2];
        std::string outputOverride = (argc >= 4) ? argv[3] : "";
        std::cout << "Starting in Batch Mode...\n";
        runBatchMode(inputFile, outputOverride);
    } else if (argc == 1) {
        std::cout << "Starting Interactive Mode...\n";
        runInteractiveMenu();
    } else {
        std::cerr << "Usage:\n"
                  << "  Interactive:  " << argv[0] << "\n"
                  << "  Batch:        " << argv[0] << " -b <input.csv> [output.csv]\n";
        return 1;
    }
    return 0;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Interactive menu
// ─────────────────────────────────────────────────────────────────────────────
void runInteractiveMenu() {
    std::vector<Submission> submissions;
    std::vector<Reviewer>   reviewers;
    Parameters              params;
    bool                    dataLoaded = false;

    while (true) {
        std::cout << "\n=== Scientific Conference Organization Tool ===\n"
                  << "1. Load dataset (CSV)\n"
                  << "2. View loaded data\n"
                  << "3. Run review assignment\n"
                  << "4. Run risk analysis\n"
                  << "5. Run full pipeline (assignment + risk)\n"
                  << "0. Exit\n"
                  << "Choice: ";

        int choice = -1;
        std::cin >> choice;
        if (std::cin.fail()) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cerr << "Invalid input.\n";
            continue;
        }

        switch (choice) {
        // ── Load ──────────────────────────────────────────────────────────
        case 1: {
            std::string filename;
            std::cout << "Enter path to CSV file: ";
            std::cin >> filename;

            submissions.clear();
            reviewers.clear();
            dataLoaded = false;

            if (Parser::parseFile(filename, submissions, reviewers, params)) {
                dataLoaded = true;
                std::cout << "Loaded " << submissions.size() << " submission(s) and "
                          << reviewers.size() << " reviewer(s).\n";
            } else {
                std::cerr << "ERROR: could not read '" << filename << "'.\n";
            }
            break;
        }

        // ── View ──────────────────────────────────────────────────────────
        case 2:
            if (!dataLoaded) { std::cout << "No data loaded yet.\n"; break; }

            std::cout << "\n[Parameters]\n"
                      << "  MinReviewsPerSubmission : " << params.minReviewsPerSubmission << "\n"
                      << "  MaxReviewsPerReviewer   : " << params.maxReviewsPerReviewer << "\n"
                      << "  GenerateAssignments     : " << params.generateAssignments << "\n"
                      << "  RiskAnalysis            : " << params.riskAnalysis << "\n"
                      << "  OutputFileName          : " << params.outputFileName << "\n";

            std::cout << "\n[Submissions (" << submissions.size() << ")]\n";
            for (const auto& s : submissions)
                std::cout << "  ID=" << s.id << "  primary=" << s.primaryDomain
                          << "  secondary=" << (s.secondaryDomain > 0 ? std::to_string(s.secondaryDomain) : "none")
                          << "  \"" << s.title << "\"\n";

            std::cout << "\n[Reviewers (" << reviewers.size() << ")]\n";
            for (const auto& r : reviewers)
                std::cout << "  ID=" << r.id << "  primary=" << r.primaryExpertise
                          << "  secondary=" << (r.secondaryExpertise > 0 ? std::to_string(r.secondaryExpertise) : "none")
                          << "  " << r.name << "\n";
            break;

        // ── Assignment only ───────────────────────────────────────────────
        case 3: {
            if (!dataLoaded) { std::cout << "No data loaded yet.\n"; break; }

            std::cout << "\n--- Running Review Assignment (Max-Flow) ---\n";
            std::cout << "Building network flow graph and running Edmonds-Karp...\n";

            std::vector<MissingReview> missing;
            auto assignments =
                AssignmentSolver::generateAssignments(submissions, reviewers, params, missing);

            printAssignmentsToTerminal(submissions, assignments, missing);
            break;
        }

        // ── Risk analysis only ────────────────────────────────────────────
        case 4: {
            if (!dataLoaded) { std::cout << "No data loaded yet.\n"; break; }
            if (params.riskAnalysis <= 0) {
                std::cout << "RiskAnalysis parameter is 0 in the loaded file.\n"; break;
            }
            auto risky = AssignmentSolver::riskAnalysis(
                submissions, reviewers, params, params.riskAnalysis);
            printRiskToTerminal(risky, params.riskAnalysis);
            break;
        }

        // ── Full pipeline ──────────────────────────────────────────────────
        case 5:
            if (!dataLoaded) { std::cout << "No data loaded yet.\n"; break; }
            runPipeline(submissions, reviewers, params, params.outputFileName, true);
            break;

        case 0:
            std::cout << "Goodbye!\n";
            return;

        default:
            std::cerr << "Invalid option.\n";
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Batch mode
// ─────────────────────────────────────────────────────────────────────────────
void runBatchMode(const std::string& inputFile, const std::string& outputOverride) {
    std::vector<Submission> submissions;
    std::vector<Reviewer>   reviewers;
    Parameters              params;

    if (!Parser::parseFile(inputFile, submissions, reviewers, params)) {
        std::cerr << "FATAL: could not read input file '" << inputFile << "'.\n";
        return;
    }

    std::cout << "Loaded " << submissions.size() << " submission(s), "
              << reviewers.size() << " reviewer(s).\n";

    // Command-line output filename overrides the one in the CSV
    std::string outFile = outputOverride.empty() ? params.outputFileName : outputOverride;

    runPipeline(submissions, reviewers, params, outFile, /*verbose=*/true);
}