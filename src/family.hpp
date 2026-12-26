#pragma once

#include <string>
#include <vector>

namespace italianwars {

// Initial period-flavoured family data. These are templates used to seed the
// permanent World characters at the start of a campaign; dynamic relationships,
// aging, births and deaths live on Character records in world.hpp.
struct FamilyMember {
    int id = -1;
    int faction = -1;
    std::string name;
    int age_1508 = 0;
    int command = 0;
    bool can_command = false;
    bool female = false;
    int father = -1;
    int mother = -1;
    int spouse = -1;
    std::vector<int> children;
};

const std::vector<FamilyMember>& family_members();
const FamilyMember* find_family_member(const std::string& name);

} // namespace italianwars
