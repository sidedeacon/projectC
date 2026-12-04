#pragma once
#include <string>
#include <vector>

struct Reply {
    std::string text;
    int favor;
    int pricePercent;
    int cost;
    int qtyDelta;
    std::string reaction;
};

struct Inquiry {
    std::string question;
    std::vector<Reply> replies;
};

struct CustomerType {
    std::string name;
    std::string desc;
    int baseFavor;
    int decayPercent;
    int rounds;
    int minQty, maxQty;
    std::vector<std::string> greetings;
    std::vector<Inquiry> inquiries;
};

std::vector<CustomerType> createCustomerTypes();
std::vector<std::string> createNicknames();
std::string pickReview(int stars);
