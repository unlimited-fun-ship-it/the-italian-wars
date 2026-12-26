#pragma once

#include <string>
#include <vector>

namespace italianwars {

// A member of a power's extended family. This is the first family-tree slice:
// the relationships are static period-flavoured data (some relatives are
// dramatised); character traits/ancillaries still live on the army that the
// member commands. Ages are shown at the current campaign year.
struct FamilyMember {
    int id = -1;
    int faction = -1;
    std::string name;
    int age_1508 = 0;
    int command = 0;
    bool can_command = false;
    int father = -1;
    int mother = -1;
    int spouse = -1;
    std::vector<int> children;
};

const std::vector<FamilyMember>& family_members();
const FamilyMember* find_family_member(const std::string& name);

} // namespace italianwars
