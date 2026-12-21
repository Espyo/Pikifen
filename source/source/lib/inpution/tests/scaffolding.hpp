/*
 * Copyright (c) Andre 'Espyo' Silva 2025.
 *
 * === FILE DESCRIPTION ===
 * Unit test scaffolding.
 * Please read the included readme file.
 */

#pragma once

#include <string>

using std::string;


constexpr const char* COLOR_BOLD = "\033[1m";
constexpr const char* COLOR_GREEN = "\033[32m";
constexpr const char* COLOR_RED = "\033[31m";
constexpr const char* COLOR_RESET = "\033[0m";
constexpr const char* COLOR_YELLOW = "\033[33m";


//Number of tests executed so far.
size_t nTestsExecuted = 0;

//Description of the current test.
string testDescription = "";

//Number of checks executed this test so far.
size_t nChecksExecuted = 0;


/**
 * @brief Fails the current check.
 *
 * @param number Number that was being checked.
 * @param comparison Number it was being compared against.
 * @param extraInfo Extra information to display.
 */
void failCheck(int number, int comparison, const std::string& extraInfo) {
    printf(
        "%sTest #%u check #%u failed!%s\n",
        COLOR_RED, (unsigned int) nTestsExecuted + 1,
        (unsigned int) nChecksExecuted + 1, COLOR_RESET
    );
    printf(
        "  \"%s\"\n  Comparing %i against %i\n",
        testDescription.c_str(), number, comparison
    );
    if(!extraInfo.empty()) {
        printf("  %s\n", extraInfo.c_str());
    }
    abort();
}


/**
 * @brief Performs a generic check for whether a number is equal to another.
 * Aborts if it fails.
 *
 * @param receivedNr Received number.
 * @param compareNr Number to compare against.
 * @param extraInfo Extra information to display if the check fails.
 */
void checkNrEqual(
    int receivedNr, int compareNr,
    const std::string& extraInfo = ""
) {
    if(receivedNr != compareNr) {
        failCheck(receivedNr, compareNr, extraInfo);
    }
    nChecksExecuted++;
}


/**
 * @brief Performs a generic check for whether the number is greater than
 * another. Aborts if it fails.
 *
 * @param receivedNr Received number.
 * @param compareNr Number to compare against.
 * @param extraInfo Extra information to display if the check fails.
 */
void checkNrGreater(
    int receivedNr, int compareNr,
    const std::string& extraInfo = ""
) {
    if(receivedNr <= compareNr) {
        failCheck(receivedNr, compareNr, extraInfo);
    }
    nChecksExecuted++;
}


/**
 * @brief Performs a generic check for whether the number is lesser than
 * another. Aborts if it fails.
 *
 * @param receivedNr Received number.
 * @param compareNr Number to compare against.
 * @param extraInfo Extra information to display if the check fails.
 */
void checkNrLesser(
    int receivedNr, int compareNr,
    const std::string& extraInfo = ""
) {
    if(receivedNr >= compareNr) {
        failCheck(receivedNr, compareNr, extraInfo);
    }
    nChecksExecuted++;
}
