#include <print>

#include "nu64.hpp"


int main() {

    nu64 n1 { 10 };
    nu64 n2 { 15 };
    nu64 sum = n1+n2;

    nu64 large { std::numeric_limits<uint64_t>::max() };

    std::println("sum = {}", sum);
    std::println("large number = {}", large);

    auto s1 = "10";
    std::println("{} + \"{}\" = {}", n1, s1, n1+s1);
    std::println("{} == \"{}\" = {}", n1, s1, n1==s1);

    auto s2 = "28";
    std::println("{} + \"{}\" = {}", s2, n2, s2+n2);
    std::println("{} == \"{}\" = {}", s2, n2, s2==n2);
}
