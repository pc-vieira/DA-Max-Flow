#include "Parser.h"
#include <fstream>
#include <sstream>

std::string Parser::trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n\"");
    if (std::string::npos == first) return "";
    size_t last = str.find_last_not_of(" \t\r\n\"");
    return str.substr(first, (last - first + 1));
}

bool Parser::parseFile(const std::string& filename, 
                       std::vector<Submission>& submissions, 
                       std::vector<Reviewer>& reviewers, 
                       Parameters& params) {
    std::ifstream file(filename);
    if (!file.is_open()) return false;

    std::string line;
    std::string currentSection = "";

    while (std::getline(file, line)) {
        std::string trimmedLine = trim(line);
        if (trimmedLine.empty()) continue;

        if (trimmedLine.find("#Submissions") == 0) { currentSection = "Submissions"; continue; }
        if (trimmedLine.find("#Reviewers") == 0) { currentSection = "Reviewers"; continue; }
        if (trimmedLine.find("#Parameters") == 0) { currentSection = "Parameters"; continue; }
        if (trimmedLine.find("#Control") == 0) { currentSection = "Control"; continue; }

        size_t hashPos = line.find('#');
        if (hashPos != std::string::npos) {
            line = line.substr(0, hashPos);
        }

        line = trim(line);
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string token;
        std::vector<std::string> tokens;
        
        while (std::getline(ss, token, ',')) {
            tokens.push_back(trim(token));
        }

        if (currentSection == "Submissions" && tokens.size() >= 5) {
            Submission sub;
            sub.id = std::stoi(tokens[0]);
            sub.title = tokens[1];
            sub.authors = tokens[2];
            sub.email = tokens[3];
            sub.primaryDomain = std::stoi(tokens[4]);
            sub.secondaryDomain = (tokens.size() > 5 && !tokens[5].empty()) ? std::stoi(tokens[5]) : -1;
            submissions.push_back(sub);
        } 
        else if (currentSection == "Reviewers" && tokens.size() >= 4) {
            Reviewer rev;
            rev.id = std::stoi(tokens[0]);
            rev.name = tokens[1];
            rev.email = tokens[2];
            rev.primaryExpertise = std::stoi(tokens[3]);
            rev.secondaryExpertise = (tokens.size() > 4 && !tokens[4].empty()) ? std::stoi(tokens[4]) : -1;
            reviewers.push_back(rev);
        } 
        else if ((currentSection == "Parameters" || currentSection == "Control") && tokens.size() >= 2) {
            std::string key = tokens[0];
            std::string val = tokens[1];

            if (key == "MinReviewsPerSubmission") params.minReviewsPerSubmission = std::stoi(val);
            else if (key == "MaxReviewsPerReviewer") params.maxReviewsPerReviewer = std::stoi(val);
            else if (key == "PrimaryReviewerExpertise") params.primaryReviewerExpertise = std::stoi(val);
            else if (key == "SecondaryReviewerExpertise") params.secondaryReviewerExpertise = std::stoi(val);
            else if (key == "PrimarySubmissionDomain") params.primarySubmissionDomain = std::stoi(val);
            else if (key == "SecondarySubmissionDomain") params.secondarySubmissionDomain = std::stoi(val);
            else if (key == "GenerateAssignments") params.generateAssignments = std::stoi(val);
            else if (key == "RiskAnalysis") params.riskAnalysis = std::stoi(val);
            else if (key == "OutputFileName") params.outputFileName = val;
        }
    }

    file.close();
    return true;
}