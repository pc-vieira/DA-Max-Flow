#include "Parser.h"
#include <fstream>
#include <sstream>
#include <set>
#include <iostream>

/**
 * @brief Strips leading/trailing whitespace and quote characters from a string.
 *
 * Used to normalise tokens after splitting on commas, and to normalise
 * full lines before section-header detection.
 *
 * @param str  The raw string to trim.
 * @return     The trimmed string, or an empty string if str is all whitespace.
 */
std::string Parser::trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n\"");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n\"");
    return str.substr(first, last - first + 1);
}

/**
 * @brief Parses a structured CSV input file into submissions, reviewers, and parameters,
 *        then validates the result for consistency.
 *
 * The file is divided into four sections delimited by #-prefixed headers:
 * #Submissions, #Reviewers, #Parameters, and #Control. Within each section,
 * fields are comma-separated and anything after a # on a data line is treated
 * as a comment and ignored.
 *
 * Fields parsed per section:
 * - Submissions: id, title, authors, email, primaryDomain, [secondaryDomain]
 * - Reviewers:   id, name, email, primaryExpertise, [secondaryExpertise]
 * - Parameters / Control: MinReviewsPerSubmission, MaxReviewsPerReviewer,
 *   GenerateAssignments, RiskAnalysis, OutputFileName. Other keys are ignored.
 *
 * Validation checks (all errors are reported before returning):
 * - Duplicate submission IDs
 * - Duplicate reviewer IDs
 * - At least one submission and one reviewer must be present
 * - MinReviewsPerSubmission and MaxReviewsPerReviewer must be greater than 0
 *
 * @complexity O(L + N log N + M log M) where L is the number of lines in the file,
 *             N is the number of submissions, and M is the number of reviewers.
 *
 * @param filename     Path to the input CSV file.
 * @param submissions  Output vector populated with parsed Submission records.
 * @param reviewers    Output vector populated with parsed Reviewer records.
 * @param params       Output struct populated with parsed Parameters.
 * @return true if the file was parsed and validated successfully, false otherwise.
 */
bool Parser::parseFile(const std::string& filename,
                       std::vector<Submission>& submissions,
                       std::vector<Reviewer>&   reviewers,
                       Parameters&              params)
{
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "ERROR: Cannot open file '" << filename << "'.\n";
        return false;
    }

    std::string line;
    std::string section;

    while (std::getline(file, line)) {
        std::string t = trim(line);
        if (t.empty()) continue;

        if (t.find("#Submissions") == 0) { section = "Submissions"; continue; }
        if (t.find("#Reviewers")   == 0) { section = "Reviewers";   continue; }
        if (t.find("#Parameters")  == 0) { section = "Parameters";  continue; }
        if (t.find("#Control")     == 0) { section = "Control";     continue; }

        size_t hash = line.find('#');
        if (hash != std::string::npos)
            line = line.substr(0, hash);
        line = trim(line);
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string token;
        std::vector<std::string> tokens;
        while (std::getline(ss, token, ','))
            tokens.push_back(trim(token));

        if (section == "Submissions" && tokens.size() >= 5) {
            Submission sub;
            sub.id              = std::stoi(tokens[0]);
            sub.title           = tokens[1];
            sub.authors         = tokens[2];
            sub.email           = tokens[3];
            sub.primaryDomain   = std::stoi(tokens[4]);
            sub.secondaryDomain = (tokens.size() > 5 && !tokens[5].empty())
                                  ? std::stoi(tokens[5]) : -1;
            submissions.push_back(sub);

        } else if (section == "Reviewers" && tokens.size() >= 4) {
            Reviewer rev;
            rev.id                 = std::stoi(tokens[0]);
            rev.name               = tokens[1];
            rev.email              = tokens[2];
            rev.primaryExpertise   = std::stoi(tokens[3]);
            rev.secondaryExpertise = (tokens.size() > 4 && !tokens[4].empty())
                                     ? std::stoi(tokens[4]) : -1;
            reviewers.push_back(rev);

        } else if ((section == "Parameters" || section == "Control") && tokens.size() >= 2) {
            const std::string& key = tokens[0];
            const std::string& val = tokens[1];

            if      (key == "MinReviewsPerSubmission") params.minReviewsPerSubmission = std::stoi(val);
            else if (key == "MaxReviewsPerReviewer")   params.maxReviewsPerReviewer   = std::stoi(val);
            else if (key == "GenerateAssignments")     params.generateAssignments     = std::stoi(val);
            else if (key == "RiskAnalysis")            params.riskAnalysis            = std::stoi(val);
            else if (key == "OutputFileName")          params.outputFileName          = val;
        }
    }

    file.close();

    // ── Validation ────────────────────────────────────────────────────────
    std::vector<std::string> errors;

    if (submissions.empty())
        errors.push_back("No submissions found in input file.");

    if (reviewers.empty())
        errors.push_back("No reviewers found in input file.");

    std::set<int> subIds;
    for (const auto& s : submissions)
        if (!subIds.insert(s.id).second)
            errors.push_back("Duplicate submission ID: " + std::to_string(s.id) + ".");

    std::set<int> revIds;
    for (const auto& r : reviewers)
        if (!revIds.insert(r.id).second)
            errors.push_back("Duplicate reviewer ID: " + std::to_string(r.id) + ".");

    if (params.minReviewsPerSubmission <= 0)
        errors.push_back("MinReviewsPerSubmission must be greater than 0.");

    if (params.maxReviewsPerReviewer <= 0)
        errors.push_back("MaxReviewsPerReviewer must be greater than 0.");

    if (!errors.empty()) {
        std::cerr << "Input validation failed for '" << filename << "':\n";
        for (const auto& e : errors)
            std::cerr << "  - " << e << "\n";
        return false;
    }

    return true;
}