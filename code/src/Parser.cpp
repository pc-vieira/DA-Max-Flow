#include "Parser.h"
#include <fstream>
#include <sstream>

std::string Parser::trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n\"");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n\"");
    return str.substr(first, last - first + 1);
}

bool Parser::parseFile(const std::string& filename,
                       std::vector<Submission>& submissions,
                       std::vector<Reviewer>&   reviewers,
                       Parameters&              params)
{
    std::ifstream file(filename);
    if (!file.is_open()) return false;

    std::string line;
    std::string section;

    while (std::getline(file, line)) {
        std::string t = trim(line);
        if (t.empty()) continue;

        // Section headers
        if (t.find("#Submissions") == 0) { section = "Submissions"; continue; }
        if (t.find("#Reviewers")   == 0) { section = "Reviewers";   continue; }
        if (t.find("#Parameters")  == 0) { section = "Parameters";  continue; }
        if (t.find("#Control")     == 0) { section = "Control";     continue; }

        // Strip inline comments
        size_t hash = line.find('#');
        if (hash != std::string::npos)
            line = line.substr(0, hash);
        line = trim(line);
        if (line.empty()) continue;

        // Tokenise on comma
        std::stringstream ss(line);
        std::string token;
        std::vector<std::string> tokens;
        while (std::getline(ss, token, ','))
            tokens.push_back(trim(token));

        if (section == "Submissions" && tokens.size() >= 5) {
            Submission sub;
            sub.id            = std::stoi(tokens[0]);
            sub.title         = tokens[1];
            sub.authors       = tokens[2];
            sub.email         = tokens[3];
            sub.primaryDomain = std::stoi(tokens[4]);
            sub.secondaryDomain = (tokens.size() > 5 && !tokens[5].empty())
                                  ? std::stoi(tokens[5]) : -1;
            submissions.push_back(sub);

        } else if (section == "Reviewers" && tokens.size() >= 4) {
            Reviewer rev;
            rev.id               = std::stoi(tokens[0]);
            rev.name             = tokens[1];
            rev.email            = tokens[2];
            rev.primaryExpertise = std::stoi(tokens[3]);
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
            // PrimaryReviewerExpertise, SecondaryReviewerExpertise,
            // PrimarySubmissionDomain, SecondarySubmissionDomain are accepted
            // in the input format but not used by the algorithm; silently ignored.
        }
    }

    file.close();
    return true;
}