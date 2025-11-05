/*
 * EECS 348 – Software Engineering I
 * Lab 10: More C++ Programming
 * File: string_calculator.cpp
 * Author: Cole Adams
 * 
 * Description:
 *  Reads a file where each line has two strings representing doubles.
 *  Validates doubles as (+|-)A(.B) with digits on both sides if '.' appears.
 *  Performs addition using manual string arithmetic (no builtin numeric conversions).
 *  Prints original doubles and a normalized sum (no leading/trailing zeros, no ".0", never "-0").
 */

#include <iostream>     // Input/output (std::cin, std::cout, std::endl).
#include <fstream>      // Reading from files (std::ifstream).
#include <sstream>      // Splitting strings into tokens (std::istringstream).
#include <string>       // Working with strings (std::string).
#include <vector>       // Working with resizable arrays (std::vector).
#include <algorithm>    // Padding lengths (std::max).
#include <cctype>       // Validating characters are digits (std::isdigit).

// Represents a parsed number split into sign, integer part, and fractional part.
// isPos    : true for positive or zero, false for negative.
// intPart  : digits before the decimal point (no sign; no leading '+/-').
// fracPart : digits after the decimal point (empty string if no fractional part).
typedef struct Number {
    bool isPos;
    std::string intPart;
    std::string fracPart;
} Number;

// Reads all lines from a given, formatted file into 'exprs'.
// Returns 0 if the file was successfully opened and read,
// or 1 if the file could not be opened.
static int receiveExpressions(const std::string& filename, std::vector<std::string>& exprs) {
    std::ifstream file (filename);  // Attempt to open the file.

    if (!file.is_open()) return 1;  // File not found or cannot be opened.

    std::string line;
    while (std::getline(file, line)) exprs.push_back(line); // Store each line from the file.
    
    file.close();
    return 0;   // Success.
}

// Validates and parses a string into a Number structure.
// Format must be (+|-)A(.B) — decimal point and fractional part is optional,
// but digits must be present on both sides if used.
// Returns 0 if valid, or 1 if invalid.
static int buildNumber(const std::string& s, Number& n) {
    if (s.empty()) return 1;    // String cannot be empty.

    (s[0] == '-') ? n.isPos = false : n.isPos = true;   // Determine the sign based on first character.

    // Initialize part strings and decimal point boolean.
    std::string intPart;
    std::string fracPart;
    bool decimal = false;

    // Skip leading '+' or '-' if present.
    size_t i;
    (s[0] == '+' || s[0] == '-') ? i = 1 : i = 0;

    // Read integer digits until decimal point or end.
    for (; i < s.size(); i++) {
        if (s[i] == '.') {  // Decimal point found; switch to parsing the fractional part.
            decimal = true;
            i++;            // Move past the '.' character.
            break;
        }
        else if (!isdigit(s[i])) return 1;  // Invalid character in integer part.
        else intPart.push_back(s[i]);
    }

    if (intPart.empty()) return 1;  // Must have at least one digit for the integer part.

    // Read fractional digits (if any).
    for (; i < s.size(); i++) {
        if (!isdigit(s[i])) return 1;   // Invalid character in fractional part.
        else fracPart.push_back(s[i]);
    }

    // If there was a decimal point, the fractional point cannot be empty (no "5.").
    if (decimal && fracPart.empty()) return 1;

    // Assign the parsed parts to the output Number.
    n.intPart = intPart;
    n.fracPart = fracPart;

    return 0;   // Valid number string.
}

// Splits an expression (line; string) into two tokens and validates them as numbers.
// If the line doesn't contain exactly two valid numbers, return 1 (invalid expression).
// If both are valid, they are stored to num1 and num2, and return 0.
static int findNumbers(const std::string& expr, Number& num1, Number& num2) {
    std::istringstream s (expr);    // Stream to extract tokens from the line.
    // Initializing number string and vector of numbers.
    std::vector<std::string> nums;
    std::string num;

    while (s >> num) nums.push_back(num);   // Extract all space-separated tokens from the line.

    if (nums.size() != 2) return 1; // Must have exactly two tokens (numbers).

    if (buildNumber(nums[0], num1)) return 1;   // Validate and convert first number (return 1 if invalid).

    if (buildNumber(nums[1], num2)) return 1;   // Validate and convert second number (return 1 if invalid).

    return 0;   // Both numbers are valid and converted.
}

// Converts a Number structure back into a string.
// Adds '-' only if the number is negative.
// Adds the fractional part only if it exists (no trailing decimal point).
// Assumes the number has already been normalized before calling this.
static std::string numberToString(const Number& num) {
    std::string s = num.isPos ? "" : "-";               // Add negative sign if negative.
    s += num.intPart;                                   // Add integer digits.
    if (!num.fracPart.empty()) s += "." + num.fracPart; // Add decimal point + fractional digits if they exist.
    return s;
}

// Cleans up a Number struture bey removing unnecessary zeros.
// Removes leading zeros in the integer part (but leaves a single "0").
// Removes trailing zeros in the fractional part.
// If the number becaomes exactly 0, force isPos = true and clear the fractional part (we'll consider 0 positive for our purposes).
// This is to be applied after arithmetic to make results look like real calculator output.
static void normalizeNumber(Number& n) {
    // Remove leading zeros from the integer part.
    size_t i = 0;
    while (i < n.intPart.size() && n.intPart[i] == '0') i++;
    
    if (i == n.intPart.size()) {
        n.intPart = "0";        // All digits were zero (e.g., "0000" -> "0").
    } else if (i > 0) {
        n.intPart.erase(0, i);  // Remove leading zeros only (e.g., "000123" -> "123").
    }

    // Remove trailing zeros from the fractional part.
    if (!n.fracPart.empty()) {
        size_t end = n.fracPart.size();
        while (end > 0 && n.fracPart[end - 1] == '0') end--;
        n.fracPart.erase(end);  // E.g., "3400" -> "34".
    }

    // If the number is exactly 0, ensure it is positive and clean.
    bool zeroInt = (n.intPart == "0");
    bool zeroFrac = (n.fracPart.empty());
    if (zeroInt && zeroFrac) {
        n.isPos = true;     // Avoid printing "-0".
        n.intPart = "0";
        n.fracPart.clear();
    }
}

// Pads two numbers so their integer and fractional parts are the same lengths.
// This allows for digit-by-digit addition or subtraction (like column arithmetic).
// Pads fractional part on the right with zeros.
// Pads integer part on the left with zeros.
// Original Numbers are not modified — padded versions are stored in the output string parameters.
static void alignForArithmetic(const Number& a, const Number& b, std::string& aInt, std::string& aFrac, std::string& bInt, std::string& bFrac) {
    // Copy the integer and fractional parts.
    aInt = a.intPart;
    aFrac = a.fracPart;
    bInt = b.intPart;
    bFrac = b.fracPart;

    // Match the length of the fractional digits (pad 0s on the right).
    // E.g., 2.71 and 3.1 -> "71" and "10".
    size_t fracLength = std::max(aFrac.size(), bFrac.size());
    aFrac.append(fracLength - aFrac.size(), '0');
    bFrac.append(fracLength - bFrac.size(), '0');

    // Match the length of the integer digits (pad 0s on the left).
    // E.g., 9 and 123 -> "009" and "123".
    size_t intLength = std::max(aInt.size(), bInt.size());
    aInt.insert(0, intLength - aInt.size(), '0');
    bInt.insert(0, intLength - bInt.size(), '0');
}

// Compares the magnitudes (absolute values) of two Numbers a and b.
// Returns:
//  1   if  |a| > |b|
//  -1  if  |a| < |b|
//  0   if  |a| == |b|
// Steps:
// 1. Compare integer parts after removing leading zeros.
// 2. If equal, compare fractional parts (first trim trailing zeros, then pad to equal lengths).
// 3. If both match, magnitudes are equal.
static int compareMagnitude(const Number& a, const Number& b) {
    // Initialize strings for the integer parts of a and b.
    std::string aInt = a.intPart;
    std::string bInt = b.intPart;

    // Remove leading zeros from the integer parts, but leave a single digit if all zeros.
    while (aInt.size() > 1 && aInt[0] == '0') aInt.erase(0, 1);
    while (bInt.size() > 1 && bInt[0] == '0') bInt.erase(0, 1);

    // The number with more integer digits is larger.
    if (aInt.size() > bInt.size()) return 1;
    if (aInt.size() < bInt.size()) return -1;

    // Same number of digits — compare lexicographically.
    if (aInt > bInt) return 1;
    if (aInt < bInt) return -1;

    // Initialize strings for the fractional parts of a and b.
    std::string aFrac = a.fracPart;
    std::string bFrac = b.fracPart;

    // Remove trailing zeros from the fractional parts.
    while (!aFrac.empty() && aFrac.back() == '0') aFrac.pop_back();
    while (!bFrac.empty() && bFrac.back() == '0') bFrac.pop_back();

    // After trimming, make both fractions the same length (necessary for lexicographic comparisons).
    size_t fracLength = std::max(aFrac.size(), bFrac.size());
    aFrac.append(fracLength - aFrac.size(), '0');
    bFrac.append(fracLength - bFrac.size(), '0');

    // Compare lexicographically.
    if (aFrac > bFrac) return 1;
    if (aFrac < bFrac) return -1;

    return 0;   // Magnitudes are entirely equal.
}

// Add magnitudes (ignore signs). Result is non-negative; caller should set any final sign.
// Steps:
// 1. Pad parts so columns line up (alignForArithmetic).
// 2. Add fractional digits right-to-left with carry.
// 3. Add integer digits right-to-left with carry; prepend any final carry.
// 4. Normalize to remove padding artifacts (.0, leading/trailing zeros, never -0).
static Number addMagnitudes(const Number& a, const Number& b) {
    // Make padded copies so integer and fractional columns align.
    std::string aInt, aFrac, bInt, bFrac;
    alignForArithmetic(a, b, aInt, aFrac, bInt, bFrac);

    Number result;          // Initialize result Number.
    result.isPos = true;    // Magnitude addition can't be negative.

    int carry = 0;  // Initialize the carry value.

    // Fractional part — right-to-left with carry.
    std::string resFrac;
    if (!aFrac.empty()) {   // Only add fractional parts if they are present.
        resFrac.resize(aFrac.size());   // Pre-size so resFrac[i] is safe.
        for (int i = aFrac.size() - 1; i >= 0; i--) {
            // Determines the digit from the character without casting.
            int d1 = aFrac[i] - '0';
            int d2 = bFrac[i] - '0';
            // Determine sum from digits + carry.
            int sum = d1 + d2 + carry;

            // Find the new carry.
            carry = sum / 10;
            // Add sum (without the carry) to the result fractional part.
            resFrac[i] = char('0' + (sum % 10));
        }
    }

    // Integer part — right-to-left with carry.
    std::string resInt;
    resInt.resize(aInt.size()); // Pre-size so resInt[i] is safe.
    for (int i = aInt.size() - 1; i >= 0; i--) {
        // Determines the digit from the character without casting.
        int d1 = aInt[i] - '0';
        int d2 = bInt[i] - '0';
        // Determine sum from digits + carry.
        int sum = d1 + d2 + carry;

        // Find the new carry.
        carry = sum / 10;
        // Add sum (without the carry) to the result integer part.
        resInt[i] = char('0' + (sum % 10));
    }
    // If there is still a remaining carry, it becomes the most-significant digit.
    if (carry > 0) resInt.insert(resInt.begin(), char('0' + carry));

    // Combine results into the result Number structure and clean formatting.
    result.intPart = resInt;
    result.fracPart = resFrac;
    normalizeNumber(result);
    return result;
}

// Subtract magnitudes assuming |a| >= |b|. Result is non-negative; caller should set any final sign.
// Steps:
// 1. Align parts so columns line up.
// 2. Subtract fractional digits right-to-left with borrow.
// 3. Subtract integer digits right-to-left with continuing borrow.
// 4. Normalize to clean up padding artifacts.
static Number subMagnitudes(const Number& a, const Number& b) {
    // Make padded copies so integer and fractional columns align.
    std::string aInt, aFrac, bInt, bFrac;
    alignForArithmetic(a, b, aInt, aFrac, bInt, bFrac);

    Number result;          // Initialize result Number.
    result.isPos = true;    // Magnitude subtraction cannot be negative when |a| >= |b|.

    int borrow = 0; // Initialize the borrow value.

    // Fractional part — right-to-left with borrow.
    std::string resFrac;
    if (!aFrac.empty()) {   // Only subtract fractional parts if they are present.
        resFrac.resize(aFrac.size());   // Pre-size so resFrac[i] is safe.
        for (int i = aFrac.size() - 1; i >= 0; i--) {
            // Determines the digit from the character without casting.
            int d1 = (aFrac[i] - '0') - borrow; // Apply prior borrow.
            int d2 = (bFrac[i] - '0');

            // If needed, borrow from the next higher place (add 10 here and set borrow = 1).
            if (d1 < d2) {
                d1 += 10;
                borrow = 1; 
            } else {
                borrow = 0;
            }

            // Add the difference to the result fractional part.
            resFrac[i] = char('0' + (d1 - d2));
        }
    }

    // Integer part — right-to-left with borrow.
    std::string resInt;
    resInt.resize(aInt.size()); // Pre-size so resInt[i] is safe.
    for (int i = aInt.size() - 1; i >= 0; i--) {
        // Determines the digit from the character without casting.
        int d1 = (aInt[i] - '0') - borrow;  // Apply prior borrow.
        int d2 = (bInt[i] - '0');

        // If needed, borrow from the next higher place (add 10 here and set borrow = 1).
        if (d1 < d2) {
            d1 += 10;
            borrow = 1;
        } else {
            borrow = 0;
        }

        // Add the difference to the result integer part.
        resInt[i] = char('0' + (d1 - d2));
    }
    
    // Combine results into the result Number structure and clean formatting.
    result.intPart = resInt;
    result.fracPart = resFrac;
    normalizeNumber(result);
    return result;
}

// Signed addition:
// If signs match, add magnitudes and keep that sign.
// If signs differ, subtract smaller magnitude from the larger; use the larger's sign.
// Always normalize before returning (no extra zeros, no ".0", never "-0").
static Number add(const Number& a, const Number& b) {
    Number res; // Initialize result Number.

    // Same sign; plain magnitude addition, keeping the shared sign.
    if (a.isPos == b.isPos) {
        res = addMagnitudes(a, b);
        res.isPos = a.isPos;
        normalizeNumber(res);
        return res;
    }

    // Different signs; decide direction by comparing magnitudes.
    int comparison = compareMagnitude(a, b);

    // In the rare case that magnitudes match and signs differ, result is just "0".
    if (comparison == 0) {
        res.isPos = true;
        res.intPart = "0";
        res.fracPart.clear();
        return res;
    }

    if (comparison > 0) {
        // |a| > |b|, thus compute |a| - |b| and use the sign of a.
        res = subMagnitudes(a, b);
        res.isPos = a.isPos;
    } else {
        // |b| > |a|, thus compute |b| - |a| and use the sign of b.
        res = subMagnitudes(b, a);
        res.isPos = b.isPos;
    }

    normalizeNumber(res);   // Fix formatting before returning.
    return res;
}

// For each input expression:
// If it doesn't contain exactly two valid numbers, print "Invalid expression" and echo the improper expression.
// Otherwise, echo the two original numbers, and print the normalized sum.
static void parseExpressions(const std::vector<std::string>& exprs) {
    for (std::string expr : exprs) {
        // Initialize Number structures to be written to and added.
        Number num1 = {true, "", ""};
        Number num2 = {true, "", ""};

        // Validate and parse exactly two numbers.
        int status = findNumbers(expr, num1, num2);
        if (status) {
            // Identify if the expression is completely empty (blank line).
            bool blank = (expr.find_first_not_of(" \t\r\n") == std::string::npos);
            std::cout << "Invalid expression: " << (blank ? "(empty line)" : expr) << std::endl;
            continue;
        }

        // Refind the original exprssions to be echoed in the output.
        std::string rawNum1, rawNum2;
        std::istringstream ss (expr);
        ss >> rawNum1 >> rawNum2;   // Safe because findNumbers() has succeed by this point, thus there are exactly two valid numbers.

        // Compute the sum and print the output for this input expression.
        Number sum = add(num1, num2);
        std::cout << "num1: " << rawNum1 << " | num2: " << rawNum2 << " | sum: " << numberToString(sum) << std::endl;
    }
}

// Program entry point.
// Receives a filename, searches for expressions from that file, and parses them.
int main(void) {
    // Initialize variables.
    std::vector<std::string> exprs;
    std::string filename;

    // Receive the filename from the user.
    std::cout << "Enter the filename (include .txt): ";
    std::cin >> filename;

    // Read the file to gather expressions. Exit early if the file cannot be opened.
    if (receiveExpressions(filename, exprs)) {
        std::cout << "Failed to locate file." << std::endl;
        return 1;
    }

    // Parse each expression (validate, echo, add, and print).
    parseExpressions(exprs);
    return 0;
}