#ifndef DATATYPES_H
#define DATATYPES_H

#include <string>

struct Submission {
    int         id;
    std::string title;
    std::string authors;
    std::string email;
    int         primaryDomain;
    int         secondaryDomain;  ///< -1 if not specified
};

struct Reviewer {
    int         id;
    std::string name;
    std::string email;
    int         primaryExpertise;
    int         secondaryExpertise;  ///< -1 if not specified
};

struct Parameters {
    int         minReviewsPerSubmission = 0;
    int         maxReviewsPerReviewer   = 0;
    int         generateAssignments     = 0;  ///< 0=none, 1=primary only, 2=+secondary sub, 3=all
    int         riskAnalysis            = 0;  ///< 0=none, 1=single reviewer, k>1=k reviewers
    std::string outputFileName          = "output.csv";
};

#endif