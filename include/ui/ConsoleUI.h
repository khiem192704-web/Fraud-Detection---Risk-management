#pragma once
#include <string>
#include "bll/TransactionService.h"

class ConsoleUI {
public:
    static void printBanner();
    static void printMenu();
    static void runAutomatedScenarios(TransactionService& bll);
    static void runInteractiveMode(TransactionService& bll);
    static void printReviewQueue(TransactionService& bll);
    static void runAdminManagement(TransactionService& bll);

    // Hỗ trợ in màu ANSI
    static void printSuccess(const std::string& msg);
    static void printWarning(const std::string& msg);
    static void printDanger(const std::string& msg);
    static void printInfo(const std::string& msg);
};
