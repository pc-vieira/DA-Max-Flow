#include <iostream>
#include <string>
#include <cstring> /

void runInteractiveMenu();
void runBatchMode(const std::string& inputFile, const std::string& riskFile);

int main(int argc, char* argv[]) {
    if (argc >= 3 && std::strcmp(argv[1], "-b") == 0) {
        std::string inputFile = argv[2];
        std::string riskFile = "";

        if (argc >= 4) {
            riskFile = argv[3];
        }

        std::cout << "Starting in Batch Mode...\n";
        runBatchMode(inputFile, riskFile);
    }
    else if (argc == 1) {
        std::cout << "Starting Interactive Mode...\n";
        runInteractiveMenu();
    }
    else {
        std::cerr << "Error: Invalid command line arguments.\n";
        std::cerr << "Usage for batch mode: " << argv[0] << " -b <input.csv> [risk.csv]\n";
        std::cerr << "Usage for interactive mode: " << argv[0] << "\n";
        return 1;
    }

    return 0;
}

void runInteractiveMenu() {
    bool running = true;
    int choice;

    while (running) {
        std::cout << "\n=== Scientific Conference Organization Tool ===\n";
        std::cout << "1. Load Data (CSV)\n";
        std::cout << "2. View Data\n";
        std::cout << "3. Run Review Assignment\n";
        std::cout << "4. Run Risk Analysis\n";
        std::cout << "0. Exit\n";
        std::cout << "Enter your choice: ";

        std::cin >> choice;

        if (std::cin.fail()) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cerr << "Invalid input. Please enter a number.\n";
            continue;
        }

        switch (choice) {
            case 1:
                std::cout << "-> (Placeholder) Loading data...\n";
                break;
            case 2:
                std::cout << "-> (Placeholder) Viewing data...\n";
                break;
            case 3:
                std::cout << "-> (Placeholder) Running assignment...\n";
                break;
            case 4:
                std::cout << "-> (Placeholder) Running risk analysis...\n";
                break;
            case 0:
                std::cout << "Exiting program. Goodbye!\n";
                running = false;
                break;
            default:
                std::cerr << "Invalid option. Please try again.\n";
                break;
        }
    }
}

void runBatchMode(const std::string& inputFile, const std::string& riskFile) {
    std::cout << "-> (Placeholder) Reading input file: " << inputFile << "\n";
    if (!riskFile.empty()) {
        std::cout << "-> (Placeholder) Risk analysis output will go to: " << riskFile << "\n";
    }
}