#include <iostream>
#include <string>
#include <cstring>
#include <vector>
#include <algorithm>

#include "../include/Graph.h"
#include "../include/DataTypes.h"
#include "../include/Parser.h"
#include "../include/AssignmentSolver.h"

// ─────────────────────────────────────────────────────────────────────────────
//  Forward declarations
// ─────────────────────────────────────────────────────────────────────────────
void runInteractiveMenu();
void runBatchMode(const std::string& inputFile, const std::string& outputOverride);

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
    std::vector<MissingReview>  missing;
    std::vector<Assignment>     assignments =
        AssignmentSolver::generateAssignments(submissions, reviewers, params, missing);

    if (verbose) {
        if (missing.empty()) {
            std::cout << "Assignment successful: " << assignments.size()
                      << " review(s) assigned.\n";
        } else {
            std::cout << "Assignment INCOMPLETE — "
                      << missing.size() << " submission(s) under-reviewed:\n";
            for (const auto& mr : missing)
                std::cout << "  SubmissionId=" << mr.submissionId
                          << "  domain=" << mr.domain
                          << "  missing=" << mr.count << "\n";
        }
    }

    // ── Step 2: risk analysis ─────────────────────────────────────────────
    std::vector<int> risky;
    if (params.riskAnalysis == 1) {
        risky = AssignmentSolver::riskAnalysis(submissions, reviewers, params, 1);
        if (verbose) {
            if (risky.empty())
                std::cout << "Risk analysis (k=1): no risky reviewers found.\n";
            else {
                std::cout << "Risk analysis (k=1): " << risky.size()
                          << " risky reviewer(s): ";
                for (size_t i = 0; i < risky.size(); i++) {
                    if (i) std::cout << ", ";
                    std::cout << risky[i];
                }
                std::cout << "\n";
            }
        }
    } else if (params.riskAnalysis > 1) {
        // k > 1: outline only — not fully implemented
        if (verbose)
            std::cout << "Risk analysis k=" << params.riskAnalysis
                      << " is outlined but not yet fully implemented.\n";
    }

    // ── Step 3: write output ──────────────────────────────────────────────
    if (params.generateAssignments > 0 || params.riskAnalysis > 0) {
        AssignmentSolver::writeOutput(outputFile, assignments, missing, params, risky);
    }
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

            std::vector<MissingReview> missing;
            auto assignments =
                AssignmentSolver::generateAssignments(submissions, reviewers, params, missing);

            if (missing.empty()) {
                std::cout << "Assignment successful (" << assignments.size() << " reviews).\n";
                for (const auto& a : assignments)
                    std::cout << "  Sub " << a.submissionId
                              << " → Rev " << a.reviewerId
                              << "  (domain " << a.matchDomain << ")\n";
            } else {
                std::cout << "Assignment INCOMPLETE:\n";
                for (const auto& mr : missing)
                    std::cout << "  Sub " << mr.submissionId
                              << " still needs " << mr.count
                              << " reviewer(s) with domain " << mr.domain << "\n";
            }
            break;
        }

        // ── Risk analysis only ────────────────────────────────────────────
        case 4: {
            if (!dataLoaded) { std::cout << "No data loaded yet.\n"; break; }
            if (params.riskAnalysis <= 0) {
                std::cout << "RiskAnalysis parameter is 0 — nothing to do.\n"; break;
            }
            auto risky = AssignmentSolver::riskAnalysis(
                submissions, reviewers, params, params.riskAnalysis);
            if (risky.empty())
                std::cout << "No risky reviewers found for k=" << params.riskAnalysis << ".\n";
            else {
                std::cout << "Risky reviewers (k=" << params.riskAnalysis << "): ";
                for (size_t i = 0; i < risky.size(); i++) {
                    if (i) std::cout << ", ";
                    std::cout << risky[i];
                }
                std::cout << "\n";
            }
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