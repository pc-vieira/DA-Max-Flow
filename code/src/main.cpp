#include <iostream>
#include <string>
#include <cstring>
#include <vector>
#include <map>

#include "DataTypes.h"
#include "Parser.h"
#include "AssignmentSolver.h"

void runInteractiveMenu();
void runBatchMode(const std::string& inputFile, const std::string& outputOverride);

/**
 * @brief Prints the review assignment results to standard output, grouped by submission.
 *
 * For each submission, lists every assigned reviewer and the matched domain.
 * If a submission received no reviewers, a warning line is printed instead.
 * If the assignment is incomplete, a deficit summary is appended at the end.
 *
 * @param submissions  The full list of submissions (used for ordering and titles).
 * @param assignments  The assignment pairs produced by AssignmentSolver.
 * @param missing      Submissions that did not receive the required number of reviewers.
 */
static void printAssignmentsToTerminal(
    const std::vector<Submission>&    submissions,
    const std::vector<Assignment>&    assignments,
    const std::vector<MissingReview>& missing)
{
    std::map<int, std::vector<const Assignment*>> bySubmission;
    for (const auto& a : assignments)
        bySubmission[a.submissionId].push_back(&a);

    std::cout << "\n=== Final Review Assignments ===\n";

    int total = 0;
    for (const auto& sub : submissions) {
        std::cout << "Submission " << sub.id << " ('" << sub.title << "') assigned to:\n";

        auto it = bySubmission.find(sub.id);
        if (it == bySubmission.end() || it->second.empty()) {
            std::cout << "  -> [WARNING: No reviewers assigned!]\n";
        } else {
            for (const auto* a : it->second) {
                std::cout << "  -> Reviewer " << a->reviewerId
                          << "  (domain " << a->matchDomain << ")\n";
                total++;
            }
        }
    }

    std::cout << "\nTotal reviews assigned across all papers: " << total << "\n";

    if (!missing.empty()) {
        std::cout << "\n[WARNING] Assignment INCOMPLETE — missing reviews:\n";
        for (const auto& mr : missing)
            std::cout << "  Submission " << mr.submissionId
                      << "  domain " << mr.domain
                      << "  still needs " << mr.count << " reviewer(s)\n";
    }
}

/**
 * @brief Prints the risk analysis results to standard output.
 *
 * Lists every reviewer whose removal makes a full assignment impossible.
 * If no risky reviewers exist, confirms that the assignment is resilient
 * to the absence of any k reviewers.
 *
 * @param risky  Sorted list of critical reviewer IDs.
 * @param k      The number of simultaneous absences that were tested.
 */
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

/**
 * @brief Executes the full assignment and risk-analysis pipeline.
 *
 * Calls AssignmentSolver::generateAssignments, then (if requested)
 * AssignmentSolver::riskAnalysis, then writes all results to the output file.
 *
 * @complexity O(M × V²E) with risk analysis (k=1), O(V²E) without.
 *             V = N + M + 2,  E = N + N×M + M.
 *
 * @param submissions  Parsed list of paper submissions.
 * @param reviewers    Parsed list of reviewers.
 * @param params       Problem parameters (mode, limits, flags).
 * @param outputFile   Path of the CSV file to write results to.
 * @param verbose      If true, also prints results to standard output.
 */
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

    std::vector<MissingReview> missing;

    // Pass the verbose flag down to trigger path printing
    std::vector<Assignment>    assignments =
        AssignmentSolver::generateAssignments(submissions, reviewers, params, missing, {}, verbose);

    if (verbose)
        printAssignmentsToTerminal(submissions, assignments, missing);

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

    if (params.generateAssignments > 0 || params.riskAnalysis > 0)
        AssignmentSolver::writeOutput(outputFile, assignments, missing, params, risky);
}

/**
 * @brief Program entry point. Routes to interactive or batch mode.
 *
 * Interactive mode: no arguments.
 * Batch mode:       -b <input.csv> [output.csv]
 *
 * @param argc  Argument count.
 * @param argv  Argument vector.
 * @return 0 on success, 1 on invalid arguments.
 */
int main(int argc, char* argv[]) {
    if (argc >= 3 && std::strcmp(argv[1], "-b") == 0) {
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

/**
 * @brief Runs the tool in interactive mode via a numbered menu.
 *
 * Keeps parsed data in memory across menu selections so the user can load
 * once and run multiple operations without reloading the file.
 */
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
                std::cout << "  ID=" << s.id
                          << "  primary=" << s.primaryDomain
                          << "  secondary=" << (s.secondaryDomain > 0
                                                ? std::to_string(s.secondaryDomain) : "none")
                          << "  \"" << s.title << "\"\n";

            std::cout << "\n[Reviewers (" << reviewers.size() << ")]\n";
            for (const auto& r : reviewers)
                std::cout << "  ID=" << r.id
                          << "  primary=" << r.primaryExpertise
                          << "  secondary=" << (r.secondaryExpertise > 0
                                                ? std::to_string(r.secondaryExpertise) : "none")
                          << "  " << r.name << "\n";
            break;

        case 3: {
            if (!dataLoaded) { std::cout << "No data loaded yet.\n"; break; }

            std::cout << "\n--- Running Review Assignment (Max-Flow) ---\n"
                      << "Building network flow graph and running Edmonds-Karp...\n";

            std::vector<MissingReview> missing;
            auto assignments =
                AssignmentSolver::generateAssignments(submissions, reviewers, params, missing);

            printAssignmentsToTerminal(submissions, assignments, missing);
            break;
        }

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

/**
 * @brief Runs the tool in batch mode: load, process, write output, exit.
 *
 * The output filename from the CSV's Control section is used unless
 * an override is supplied as a command-line argument.
 *
 * @complexity O(M × V²E) when risk analysis is enabled, O(V²E) otherwise.
 *
 * @param inputFile       Path to the input CSV file.
 * @param outputOverride  If non-empty, overrides the output filename from the CSV.
 */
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

    std::string outFile = outputOverride.empty() ? params.outputFileName : outputOverride;
    runPipeline(submissions, reviewers, params, outFile, true);
}