#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <vector>
#include "DataTypes.h"

class Parser {
public:
    static bool parseFile(const std::string& filename, 
                          std::vector<Submission>& submissions, 
                          std::vector<Reviewer>& reviewers, 
                          Parameters& params);

private:
    static std::string trim(const std::string& str);
};

#endif