#include "family.hpp"

#include <utility>

namespace italianwars {
namespace {

std::vector<FamilyMember> build_family() {
    std::vector<FamilyMember> members;
    auto add = [&](int faction, const char* name, int age, int command, bool can_command, int father = -1,
                   int mother = -1) {
        FamilyMember member;
        member.id = static_cast<int>(members.size());
        member.faction = faction;
        member.name = name;
        member.age_1508 = age;
        member.command = command;
        member.can_command = can_command;
        member.father = father;
        member.mother = mother;
        members.push_back(member);
        if (father >= 0 && father < static_cast<int>(members.size())) {
            members[static_cast<std::size_t>(father)].children.push_back(member.id);
        }
        return member.id;
    };
    auto marry = [&](int a, int b) {
        members[static_cast<std::size_t>(a)].spouse = b;
        members[static_cast<std::size_t>(b)].spouse = a;
    };
    auto set_mother = [&](int child, int mother) {
        members[static_cast<std::size_t>(child)].mother = mother;
    };

    // France
    const int france_charles = add(0, "Charles d'Amboise", 46, 4, true);
    const int france_louis_tremoille = add(0, "Louis de la Tremoille", 36, 4, true);
    const int france_gian = add(0, "Gian Giacomo Trivulzio", 66, 3, true);
    const int france_robert = add(0, "Robert de la Marck", 40, 3, true);
    const int france_jeanne = add(0, "Jeanne de Rohan", 42, 0, false);
    const int france_louis_amboise = add(0, "Louis d'Amboise", 21, 2, true);
    const int france_anne_amboise = add(0, "Anne d'Amboise", 17, 0, false);
    const int france_gabrielle = add(0, "Gabrielle de Bourbon", 32, 0, false);
    const int france_anne_tremoille = add(0, "Anne de la Tremoille", 8, 0, false);
    const int france_louis_tremoille_son = add(0, "Louis de la Tremoille II", 6, 0, false);
    const int france_beatrice = add(0, "Beatrice d'Avalos", 58, 0, false);
    const int france_alessandro = add(0, "Alessandro Trivulzio", 29, 2, true);
    const int france_guillemette = add(0, "Guillemette de Saarbrucken", 36, 0, false);
    const int france_robert_son = add(0, "Robert de la Marck II", 10, 0, false);
    marry(france_charles, france_jeanne);
    marry(france_louis_tremoille, france_gabrielle);
    marry(france_gian, france_beatrice);
    marry(france_robert, france_guillemette);
    members[static_cast<std::size_t>(france_louis_amboise)].father = france_charles;
    set_mother(france_louis_amboise, france_jeanne);
    members[static_cast<std::size_t>(france_anne_amboise)].father = france_charles;
    set_mother(france_anne_amboise, france_jeanne);
    members[static_cast<std::size_t>(france_anne_tremoille)].father = france_louis_tremoille;
    set_mother(france_anne_tremoille, france_gabrielle);
    members[static_cast<std::size_t>(france_louis_tremoille_son)].father = france_louis_tremoille;
    set_mother(france_louis_tremoille_son, france_gabrielle);
    members[static_cast<std::size_t>(france_alessandro)].father = france_gian;
    set_mother(france_alessandro, france_beatrice);
    members[static_cast<std::size_t>(france_robert_son)].father = france_robert;
    set_mother(france_robert_son, france_guillemette);
    members[static_cast<std::size_t>(france_charles)].children = {france_louis_amboise, france_anne_amboise};
    members[static_cast<std::size_t>(france_louis_tremoille)].children = {france_anne_tremoille, france_louis_tremoille_son};
    members[static_cast<std::size_t>(france_gian)].children = {france_alessandro};
    members[static_cast<std::size_t>(france_robert)].children = {france_robert_son};

    // Venice
    const int venice_bartolomeo = add(1, "Bartolomeo d'Alviano", 54, 5, true);
    const int venice_nicolo = add(1, "Nicolo di Pitigliano", 66, 3, true);
    const int venice_andrea = add(1, "Andrea Gritti", 54, 3, true);
    const int venice_francesco = add(1, "Francesco Maria della Rovere", 18, 3, true);
    const int venice_pantasilea = add(1, "Pantasilea Baglioni", 46, 0, false);
    const int venice_orazio = add(1, "Orazio d'Alviano", 20, 2, true);
    const int venice_isotta = add(1, "Isotta d'Alviano", 16, 0, false);
    const int venice_elena = add(1, "Elena Orsini", 60, 0, false);
    const int venice_ludovico = add(1, "Ludovico Orsini", 30, 2, true);
    const int venice_benedetta = add(1, "Benedetta Priuli", 50, 0, false);
    const int venice_pietro = add(1, "Pietro Gritti", 22, 1, true);
    const int venice_eleonora = add(1, "Eleonora Gonzaga", 16, 0, false);
    marry(venice_bartolomeo, venice_pantasilea);
    marry(venice_nicolo, venice_elena);
    marry(venice_andrea, venice_benedetta);
    marry(venice_francesco, venice_eleonora);
    members[static_cast<std::size_t>(venice_orazio)].father = venice_bartolomeo;
    set_mother(venice_orazio, venice_pantasilea);
    members[static_cast<std::size_t>(venice_isotta)].father = venice_bartolomeo;
    set_mother(venice_isotta, venice_pantasilea);
    members[static_cast<std::size_t>(venice_ludovico)].father = venice_nicolo;
    set_mother(venice_ludovico, venice_elena);
    members[static_cast<std::size_t>(venice_pietro)].father = venice_andrea;
    set_mother(venice_pietro, venice_benedetta);
    members[static_cast<std::size_t>(venice_bartolomeo)].children = {venice_orazio, venice_isotta};
    members[static_cast<std::size_t>(venice_nicolo)].children = {venice_ludovico};
    members[static_cast<std::size_t>(venice_andrea)].children = {venice_pietro};

    // Papal States
    const int papal_fabrizio = add(2, "Fabrizio Colonna", 58, 4, true);
    const int papal_giulio = add(2, "Giulio Vitelli", 40, 2, true);
    const int papal_giovanni = add(2, "Giovanni Vitelli", 42, 2, true);
    const int papal_baglioni = add(2, "Giovanni Paolo Baglioni", 32, 2, true);
    const int papal_agnese = add(2, "Agnese da Montefeltro", 54, 0, false);
    const int papal_vittoria = add(2, "Vittoria Colonna", 18, 0, false);
    const int papal_federico = add(2, "Federico Colonna", 22, 2, true);
    const int papal_paolo = add(2, "Paolo Vitelli", 18, 1, true);
    const int papal_giovanni_jr = add(2, "Giovanni Vitelli II", 10, 0, false);
    const int papal_orazio = add(2, "Orazio Baglioni", 10, 0, false);
    marry(papal_fabrizio, papal_agnese);
    members[static_cast<std::size_t>(papal_vittoria)].father = papal_fabrizio;
    set_mother(papal_vittoria, papal_agnese);
    members[static_cast<std::size_t>(papal_federico)].father = papal_fabrizio;
    set_mother(papal_federico, papal_agnese);
    members[static_cast<std::size_t>(papal_paolo)].father = papal_giulio;
    members[static_cast<std::size_t>(papal_giovanni_jr)].father = papal_giovanni;
    members[static_cast<std::size_t>(papal_orazio)].father = papal_baglioni;
    members[static_cast<std::size_t>(papal_fabrizio)].children = {papal_vittoria, papal_federico};
    members[static_cast<std::size_t>(papal_giulio)].children = {papal_paolo};
    members[static_cast<std::size_t>(papal_giovanni)].children = {papal_giovanni_jr};
    members[static_cast<std::size_t>(papal_baglioni)].children = {papal_orazio};

    // Spain
    const int spain_gonzalo = add(3, "Gonzalo Fernandez de Cordoba", 55, 5, true);
    const int spain_prospero = add(3, "Prospero Colonna", 56, 4, true);
    const int spain_pedro = add(3, "Pedro Navarro", 48, 4, true);
    add(3, "Fernando d'Avalos", 28, 3, true);
    const int spain_beatriz = add(3, "Beatriz de Herrera", 48, 0, false);
    const int spain_alonso = add(3, "Alonso de Cordoba", 22, 2, true);
    const int spain_elvira = add(3, "Elvira de Cordoba", 16, 0, false);
    const int spain_marcantonio = add(3, "Marcantonio Colonna", 10, 0, false);
    const int spain_pedro_jr = add(3, "Pedro Navarro II", 14, 0, false);
    marry(spain_gonzalo, spain_beatriz);
    members[static_cast<std::size_t>(spain_alonso)].father = spain_gonzalo;
    set_mother(spain_alonso, spain_beatriz);
    members[static_cast<std::size_t>(spain_elvira)].father = spain_gonzalo;
    set_mother(spain_elvira, spain_beatriz);
    members[static_cast<std::size_t>(spain_marcantonio)].father = spain_prospero;
    members[static_cast<std::size_t>(spain_pedro_jr)].father = spain_pedro;
    members[static_cast<std::size_t>(spain_gonzalo)].children = {spain_alonso, spain_elvira};
    members[static_cast<std::size_t>(spain_prospero)].children = {spain_marcantonio};
    members[static_cast<std::size_t>(spain_pedro)].children = {spain_pedro_jr};

    // Let gender follow the period names used in the initial data.
    static const char* female_names[] = {
        "Jeanne de Rohan", "Gabrielle de Bourbon", "Beatrice d'Avalos", "Guillemette de Saarbrucken",
        "Anne d'Amboise", "Anne de la Tremoille", "Pantasilea Baglioni", "Isotta d'Alviano",
        "Elena Orsini", "Benedetta Priuli", "Eleonora Gonzaga", "Agnese da Montefeltro",
        "Vittoria Colonna", "Beatriz de Herrera", "Elvira de Cordoba",
    };
    for (FamilyMember& member : members) {
        for (const char* name : female_names) {
            if (member.name == name) {
                member.female = true;
                break;
            }
        }
    }
    return members;
}

} // namespace

const std::vector<FamilyMember>& family_members() {
    static const std::vector<FamilyMember> members = build_family();
    return members;
}

const FamilyMember* find_family_member(const std::string& name) {
    for (const FamilyMember& member : family_members()) {
        if (member.name == name) {
            return &member;
        }
    }
    return nullptr;
}

} // namespace italianwars
